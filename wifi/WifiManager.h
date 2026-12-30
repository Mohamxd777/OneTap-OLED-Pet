#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <time.h>
#include "WifiTypes.h"
#include "WifiStorage.h"
#include "WifiPortal.h"

// ============================================================================
// wifi/WifiManager.h
// Non-blocking Wi-Fi State Machine for ESP32-C3 DeskBuddy (Phase 5 hardened!)
//
// Features:
//   - Async non-blocking 2.4 GHz scanning (zero UI/visualizer freeze!)
//   - Priority-ordered multi-network connection (visible saved SSIDs first)
//   - Safe ESP-IDF event flags (ARDUINO_EVENT_WIFI_STA_GOT_IP / DISCONNECTED)
//     serviced strictly in update() — zero heap/logging inside Wi-Fi event task!
//   - Non-blocking timeouts + capped exponential backoff (2s..30s)
//   - Automatic hotspot shutdown/restart recovery (even while AP portal is open
//     if no setup client is connected!)
//   - Zero-heap cached SSID/IP/RSSI in getInfo() for 60 FPS OLED & /api/status
//   - Preserves WiFi.setTxPower(WIFI_POWER_8_5dBm) for ESP32-C3 SuperMini RF
//   - Battery power hooks (LOW_WARNING throttles scans; CRITICAL disables radio)
//   - SECURITY: Never logs Wi-Fi passwords in plain text!
// ============================================================================

namespace WifiMod {

class WifiManager {
public:
  using StateCallback = void (*)(WifiState newState, const WifiStatusInfo& info);

  void begin(int32_t utcOffsetSec = DEFAULT_UTC_OFFSET_SEC) {
    utcOffsetSec_ = utcOffsetSec;
    storage_.begin();

    if (!eventRegistered_) {
      eventRegistered_ = true;
      // Keep IDF Wi-Fi event handler strictly lock-free & zero-heap!
      WiFi.onEvent([this](WiFiEvent_t event, WiFiEventInfo_t info) {
        if (event == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
          evDiscReason_   = info.wifi_sta_disconnected.reason;
          evDisconnected_ = true;
        } else if (event == ARDUINO_EVENT_WIFI_STA_GOT_IP) {
          evGotIp_ = true;
        }
      });
    }

    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(false); // Single owner: WifiManager state machine!
    WiFi.setSleep(true);          // Required for ESP32-C3 Wi-Fi + BLE coexistence
    WiFi.setTxPower(WIFI_POWER_8_5dBm); // ESP32-C3 SuperMini ceramic antenna optimum!

    clearBackoff();
    // Kick off async 2.4 GHz scan right away so we pick the highest-priority visible SSID
    startPriorityScanAndConnect();
  }

  void setStateCallback(StateCallback cb) { stateCb_ = cb; }
  void setUtcOffsetSec(int32_t sec) {
    utcOffsetSec_ = sec;
    if (isOnline()) configTime(utcOffsetSec_, 0, "pool.ntp.org", "time.google.com", "time.nist.gov");
  }

  // --- Battery Power Integration Hook ---
  void setPowerMode(WifiPowerMode mode) {
    if (powerMode_ == mode) return;
    powerMode_ = mode;
    if (mode == WIFI_PWR_CRITICAL_SHUTDOWN) {
      portal_.stopAP();
      WiFi.disconnect(true, false);
      WiFi.mode(WIFI_OFF);
      clearCachedLink();
      setState(WIFI_STATE_DISABLED_BATT);
      Serial.println(F("[WIFI] Radio OFF (battery CRITICAL_SHUTDOWN)"));
    } else if (mode == WIFI_PWR_LOW_WARNING) {
      WiFi.setSleep(true);
      Serial.println(F("[WIFI] Throttled modem-sleep (battery LOW_WARNING)"));
    } else {
      if (state_ == WIFI_STATE_DISABLED_BATT) {
        WiFi.mode(WIFI_STA);
        WiFi.setAutoReconnect(false);
        WiFi.setSleep(true);
        WiFi.setTxPower(WIFI_POWER_8_5dBm);
        clearBackoff();
        startPriorityScanAndConnect();
      }
    }
  }

  WifiPowerMode powerMode() const { return powerMode_; }

  // --- Public Clean Status API (ZERO heap allocations!) ---
  enum ProvState : uint8_t { PROV_IDLE = 0, PROV_TESTING = 1, PROV_SUCCESS = 2, PROV_FAILED = 3 };

  static const char* provStateName(ProvState s) {
    switch (s) {
      case PROV_TESTING: return "TESTING";
      case PROV_SUCCESS: return "SUCCESS";
      case PROV_FAILED:  return "FAILED";
      default:           return "IDLE";
    }
  }

  ProvState   provState() const      { return provState_; }
  const char* provSsid() const       { return provSsid_; }
  uint8_t     provFailReason() const { return provFailReason_; }
  bool        isOnline() const       { return state_ == WIFI_STATE_CONNECTED && WiFi.status() == WL_CONNECTED && cachedIp_[0] != '\0'; }
  WifiState  state() const        { return state_; }
  int8_t     rssi() const         { return isOnline() ? cachedRssi_ : 0; }
  uint8_t    signalBars() const   { return isOnline() ? rssiToBars(cachedRssi_) : 0; }
  bool       isPortalOpen() const { return portal_.isActive(); }
  uint16_t   reconnectCount() const { return reconnectCount_; }
  const char* cachedIp() const    { return cachedIp_; }
  const char* cachedSsid() const  { return cachedSsid_; }

  WifiStatusInfo getInfo() const {
    WifiStatusInfo info;
    memset(&info, 0, sizeof(info));
    info.state                = state_;
    info.powerMode            = powerMode_;
    info.rssi                 = rssi();
    info.signalBars           = signalBars();
    info.lastDisconnectReason = lastDiscReason_;
    info.savedCount           = storage_.count();
    info.scanCount            = scanCount_;
    info.reconnectCount       = reconnectCount_;

    if (isOnline()) {
      strncpy(info.activeSsid, cachedSsid_, SSID_MAX_LEN - 1);
      strncpy(info.ipStr, cachedIp_, sizeof(info.ipStr) - 1);
    } else if (portal_.isActive()) {
      strncpy(info.activeSsid, WifiPortal::AP_SSID, SSID_MAX_LEN - 1);
      strncpy(info.ipStr, "192.168.4.1", sizeof(info.ipStr) - 1);
    } else if ((state_ == WIFI_STATE_CONNECTING || state_ == WIFI_STATE_RECONNECTING) && connectingSsid_[0]) {
      strncpy(info.activeSsid, connectingSsid_, SSID_MAX_LEN - 1);
    }

    uint32_t now = millis();
    info.nextRetryInMs = (nextRetryMs_ > now) ? (nextRetryMs_ - now) : 0;
    return info;
  }

  // --- Accessors for UI & Portal ---
  uint8_t            savedCount() const      { return storage_.count(); }
  const WifiCredSlot* savedSlot(uint8_t i) const { return storage_.get(i); }
  uint8_t            scanCount() const       { return scanCount_; }
  const ScannedNet*  scanResult(uint8_t i) const { return (i < scanCount_) ? &scans_[i] : nullptr; }

  // --- User Actions (Non-Blocking!) ---
  void clearBackoff() {
    backoffMs_     = 2000;
    nextRetryMs_   = 0;
    failRounds_    = 0;
    lastDiscReason_= 0;
    portalProbeMs_ = 0;
  }

  // Async non-blocking 2.4 GHz scan (never freezes 60 FPS loop!)
  void startAsyncScan(bool connectAfter = false) {
    if (powerMode_ == WIFI_PWR_CRITICAL_SHUTDOWN) return;
    if (scanInFlight_) return;

    connectAfterScan_ = connectAfter;
    if (WiFi.getMode() == WIFI_OFF) {
      WiFi.mode(WIFI_STA);
      WiFi.setSleep(true);
      WiFi.setTxPower(WIFI_POWER_8_5dBm);
    }
    WiFi.scanDelete();
    int16_t res = WiFi.scanNetworks(true, false, false, 150); // async = true!
    if (res == WIFI_SCAN_RUNNING || res >= 0) {
      scanInFlight_ = true;
      scanStartMs_  = millis();
      if (!isOnline() && !portal_.isActive() && state_ != WIFI_STATE_RECONNECTING) {
        setState(WIFI_STATE_SCANNING);
      }
      Serial.println(F("[WIFI] Async 2.4GHz scan started..."));
    } else if (connectAfter) {
      // If scan couldn't start (e.g., busy state), fall back cleanly to saved list
      buildFallbackAllSaved();
      tryNextCandidate(millis());
    }
  }

  // Clear backoff & run full priority scan -> connect sequence
  void startPriorityScanAndConnect() {
    if (powerMode_ == WIFI_PWR_CRITICAL_SHUTDOWN) return;
    if (storage_.count() == 0) {
      setState(WIFI_STATE_FAILED);
      return;
    }
    clearBackoff();
    connectInFlight_    = false;
    pendingCandidateMs_ = 0;
    candidateCount_     = 0;
    candidateIdx_       = 0;
    // If fallback AP portal is idle with 0 clients, stop SoftAP first so STA gets full radio + heap!
    if (portal_.isActive() && !portalManual_ && WiFi.softAPgetStationNum() == 0) {
      portal_.stopAP();
    }
    startAsyncScan(true);
  }

  // Trigger a clean disconnect to verify non-blocking recovery & mDNS/WebUI resilience
  void forceDisconnectForTest() {
    if (powerMode_ == WIFI_PWR_CRITICAL_SHUTDOWN) return;
    Serial.println(F("[WIFI] Diagnostic disconnect requested -> testing auto-recovery"));
    WiFi.disconnect(false, false);
    clearCachedLink();
    hadConnectedOnce_ = true;
    backoffMs_        = 2500;
    setState(WIFI_STATE_RECONNECTING);
    scheduleBackoff(millis());
  }

  // Complete Offline Mode toggle (for Device-First Offline Independence testing; preserves NVS!)
  void setOfflineMode(bool offline) {
    if (offline) {
      offlineForced_ = true;
      portal_.stopAP();
      WiFi.disconnect(true, false);
      WiFi.mode(WIFI_OFF);
      clearCachedLink();
      nextRetryMs_ = 0;
      setState(WIFI_STATE_DISCONNECTED);
      Serial.println(F("[WIFI] OFFLINE MODE ON (radio OFF; device 100% standalone)"));
    } else {
      offlineForced_ = false;
      WiFi.mode(WIFI_STA);
      WiFi.setAutoReconnect(false);
      WiFi.setSleep(true);
      WiFi.setTxPower(WIFI_POWER_8_5dBm);
      Serial.println(F("[WIFI] OFFLINE MODE OFF -> reconnecting STA"));
      startPriorityScanAndConnect();
    }
  }
  bool isOfflineMode() const { return offlineForced_; }

  // Validate-Before-Commit Wi-Fi Provisioning:
  // Tests candidate credentials strictly in RAM without touching saved NVS networks.
  // Commits to NVS ONLY after WL_CONNECTED + valid IP is confirmed; wipes password
  // from RAM on completion or failure and preserves prior saved networks if failed!
  bool startProvisioningConnect(const char* ssid, const char* pass) {
    if (powerMode_ == WIFI_PWR_CRITICAL_SHUTDOWN || !ssid || !ssid[0]) return false;
    size_t slen = strlen(ssid);
    size_t plen = pass ? strlen(pass) : 0;
    if (slen == 0 || slen >= SSID_MAX_LEN || plen >= PASS_MAX_LEN) return false;

    memset(provSsid_, 0, sizeof(provSsid_));
    memset(provPass_, 0, sizeof(provPass_));
    strncpy(provSsid_, ssid, SSID_MAX_LEN - 1);
    if (pass && plen > 0) strncpy(provPass_, pass, PASS_MAX_LEN - 1);

    strncpy(connectingSsid_, provSsid_, SSID_MAX_LEN - 1);
    connectingSsid_[SSID_MAX_LEN - 1] = '\0';

    provState_      = PROV_TESTING;
    provFailReason_ = 0;
    provStartMs_    = millis();
    provApCloseMs_  = 0;
    connectInFlight_ = false;
    pendingCandidateMs_ = 0;

    WiFi.setAutoReconnect(false);
    if (WiFi.status() == WL_CONNECTED) {
      WiFi.disconnect(false, false);
      clearCachedLink();
    }
    if (portal_.isActive()) {
      WiFi.mode(WIFI_AP_STA);
    } else if (WiFi.getMode() != WIFI_STA) {
      WiFi.mode(WIFI_STA);
    }
    WiFi.setSleep(true);
    WiFi.setMinSecurity(WIFI_AUTH_WPA_WPA2_PSK);
    WiFi.begin(provSsid_, provPass_);
    WiFi.setTxPower(WIFI_POWER_8_5dBm);
    setState(WIFI_STATE_CONNECTING);
    Serial.printf("[WIFI-PROV] Validating '%s' in RAM (NVS untouched, TX=8.5dBm)...\n", provSsid_);
    return true;
  }

  // Save new/updated credentials at priority #0 & connect immediately
  void saveAndConnect(const char* ssid, const char* pass) {
    if (!ssid || !ssid[0]) return;
    storage_.upsert(ssid, pass, true);
    clearBackoff();
    candidateCount_ = 1;
    candidates_[0]  = 0;
    candidateIdx_   = 0;
    beginConnectSlot(0);
  }

  // Connect to an already-saved slot index directly
  void connectSavedIndex(uint8_t idx) {
    if (idx >= storage_.count()) return;
    clearBackoff();
    candidateCount_ = 1;
    candidates_[0]  = idx;
    candidateIdx_   = 0;
    beginConnectSlot(idx);
  }

  // Forget active or indexed network
  bool forgetActive() {
    if (isOnline() && cachedSsid_[0]) {
      char cur[SSID_MAX_LEN];
      strncpy(cur, cachedSsid_, SSID_MAX_LEN - 1);
      cur[SSID_MAX_LEN - 1] = '\0';
      WiFi.disconnect(false, false);
      clearCachedLink();
      setState(WIFI_STATE_DISCONNECTED);
      bool ok = storage_.forgetBySsid(cur);
      startPriorityScanAndConnect();
      return ok;
    }
    return false;
  }

  bool forgetByIndex(uint8_t idx) {
    const WifiCredSlot* sl = storage_.get(idx);
    bool wasActive = (sl && isOnline() && strcmp(cachedSsid_, sl->ssid) == 0);
    bool ok = storage_.forgetByIndex(idx);
    if (wasActive) {
      WiFi.disconnect(false, false);
      clearCachedLink();
      setState(WIFI_STATE_DISCONNECTED);
      startPriorityScanAndConnect();
    }
    return ok;
  }

  bool forgetBySsid(const char* ssid) {
    int8_t idx = storage_.findIndex(ssid);
    return (idx >= 0) ? forgetByIndex((uint8_t)idx) : false;
  }

  // Toggle Captive AP Setup Portal ("MiniAgent-Setup" @ 192.168.4.1)
  void startPortal(bool manual = true) {
    if (powerMode_ == WIFI_PWR_CRITICAL_SHUTDOWN) return;
    portalManual_  = manual;
    portal_.startAP();
    WiFi.setTxPower(WIFI_POWER_8_5dBm);
    portalProbeMs_ = millis() + 25000UL;
    setState(WIFI_STATE_AP_PORTAL);
    startAsyncScan(false); // Populate nearby 2.4GHz list for phone UI!
  }

  void stopPortal() {
    portalManual_ = false;
    portal_.stopAP();
    WiFi.setTxPower(WIFI_POWER_8_5dBm);
    if (WiFi.status() == WL_CONNECTED && cachedIp_[0]) {
      setState(WIFI_STATE_CONNECTED);
    } else {
      setState(hadConnectedOnce_ ? WIFI_STATE_RECONNECTING : WIFI_STATE_DISCONNECTED);
      startPriorityScanAndConnect();
    }
  }

  // Attach Wi-Fi portal & REST routes onto the shared WebServer (port 80) — idempotent!
  void registerWebRoutes(WebServer& server) {
    if (routesRegistered_) return;
    routesRegistered_ = true;

    server.on("/wifi", HTTP_GET, [&server]() {
      server.send_P(200, "text/html; charset=utf-8", WIFI_PORTAL_HTML);
    });
    // Captive portal auto-redirect endpoints for Android / iOS
    server.on("/generate_204", HTTP_GET, [&server]() {
      server.sendHeader("Location", "http://192.168.4.1/wifi", true);
      server.send(302, "text/plain", "");
    });
    server.on("/hotspot-detect.html", HTTP_GET, [&server]() {
      server.send_P(200, "text/html; charset=utf-8", WIFI_PORTAL_HTML);
    });

    server.on("/api/wifi/status", HTTP_GET, [this, &server]() {
      WifiStatusInfo info = getInfo();
      String j;
      j.reserve(384);
      j += "{\"state\":\""; j += stateName(info.state);
      j += "\",\"ssid\":\""; appendEscapedJson(j, info.activeSsid);
      j += "\",\"ip\":\"";   j += info.ipStr;
      j += "\",\"rssi\":";   j += info.rssi;
      j += ",\"bars\":";     j += info.signalBars;
      j += ",\"reason\":";   j += info.lastDisconnectReason;
      j += ",\"reconn\":";   j += info.reconnectCount;
      j += ",\"apActive\":"; j += (portal_.isActive() ? "true" : "false");
      j += ",\"apSsid\":\""; j += WifiPortal::AP_SSID;
      j += "\",\"apIp\":\"192.168.4.1\",\"provState\":\""; j += provStateName(provState_);
      j += "\",\"provSsid\":\""; appendEscapedJson(j, provSsid_);
      j += "\",\"provReason\":"; j += provFailReason_;
      j += ",\"saved\":[";
      for (uint8_t i = 0; i < storage_.count(); i++) {
        if (i) j += ',';
        j += '"'; appendEscapedJson(j, storage_.get(i)->ssid); j += '"';
      }
      j += "],\"scan\":[";
      for (uint8_t i = 0; i < scanCount_; i++) {
        if (i) j += ',';
        j += "{\"ssid\":\""; appendEscapedJson(j, scans_[i].ssid);
        j += "\",\"rssi\":"; j += scans_[i].rssi;
        j += ",\"ch\":";     j += scans_[i].channel;
        j += ",\"saved\":";  j += (scans_[i].isSaved ? "true" : "false");
        j += '}';
      }
      j += "]}";
      server.send(200, "application/json", j);
    });

    server.on("/api/wifi/scan", HTTP_POST, [this, &server]() {
      startAsyncScan(false);
      server.send(200, "text/plain", "Scan started");
    });

    server.on("/api/wifi/connect", HTTP_POST, [this, &server]() {
      String s = server.arg("ssid");
      String p = server.arg("pass");
      s.trim();
      if (s.length() == 0) { server.send(400, "text/plain", "Missing SSID"); return; }
      // Validate-Before-Commit: never overwrite saved NVS credentials before proving connection!
      bool ok = startProvisioningConnect(s.c_str(), p.c_str());
      server.send(ok ? 200 : 400, "text/plain",
                  ok ? ("Testing \"" + s + "\" before saving...") : "Invalid SSID or password length");
    });

    server.on("/api/wifi/provision", HTTP_POST, [this, &server]() {
      String s = server.arg("ssid");
      String p = server.arg("pass");
      s.trim();
      if (s.length() == 0) { server.send(400, "application/json", "{\"ok\":false,\"err\":\"missing_ssid\"}"); return; }
      bool ok = startProvisioningConnect(s.c_str(), p.c_str());
      server.send(ok ? 200 : 400, "application/json",
                  ok ? "{\"ok\":true,\"provState\":\"TESTING\"}" : "{\"ok\":false,\"err\":\"invalid_params\"}");
    });

    server.on("/api/wifi/portal", HTTP_POST, [this, &server]() {
      String op = server.arg("op");
      if (op == "start") {
        startPortal(true);
        server.send(200, "application/json", "{\"ok\":true,\"apActive\":true,\"apSsid\":\"MiniAgent-Setup\",\"apIp\":\"192.168.4.1\"}");
      } else if (op == "stop") {
        stopPortal();
        server.send(200, "application/json", "{\"ok\":true,\"apActive\":false}");
      } else {
        server.send(400, "application/json", "{\"ok\":false,\"err\":\"use_start_or_stop\"}");
      }
    });

    server.on("/api/wifi/forget", HTTP_POST, [this, &server]() {
      String s = server.arg("ssid");
      bool ok = forgetBySsid(s.c_str());
      server.send(200, "text/plain", ok ? "Forgotten" : "Not found");
    });
  }

  // --- Non-Blocking Main Loop Update (ZERO blocking delays!) ---
  void update(uint32_t nowMs) {
    if (powerMode_ == WIFI_PWR_CRITICAL_SHUTDOWN || offlineForced_) return;

    portal_.update();

    // 0. Service deferred ESP-IDF Wi-Fi events safely on the main loop task
    if (evGotIp_) {
      evGotIp_ = false;
      onLinkGotIp(nowMs);
    }
    if (evDisconnected_) {
      evDisconnected_ = false;
      lastDiscReason_ = evDiscReason_;
      if (state_ == WIFI_STATE_CONNECTED) {
        Serial.printf("[WIFI] Link lost (reason=%u) -> RECONNECTING\n", lastDiscReason_);
        clearCachedLink();
        hadConnectedOnce_ = true;
        setState(WIFI_STATE_RECONNECTING);
        scheduleBackoff(nowMs);
      }
    }

    // 0b. Deferred SoftAP auto-close after successful provisioning (gives phone 8s to read new IP)
    if (provApCloseMs_ != 0 && (int32_t)(nowMs - provApCloseMs_) >= 0) {
      provApCloseMs_ = 0;
      if (portal_.isActive()) {
        portalManual_ = false;
        portal_.stopAP();
        WiFi.setTxPower(WIFI_POWER_8_5dBm);
        Serial.println(F("[WIFI-PROV] Setup SoftAP exited cleanly after successful provisioning"));
      }
    }

    // 0c. Poll Validate-Before-Commit provisioning attempt (non-blocking, 12s timeout)
    if (provState_ == PROV_TESTING) {
      if (WiFi.status() == WL_CONNECTED && WiFi.localIP() != IPAddress(0, 0, 0, 0)) {
        onLinkGotIp(millis());
        return;
      }
      uint32_t elapsed = millis() - provStartMs_;
      bool authFail = (lastDiscReason_ == 2 || lastDiscReason_ == 15 ||
                       lastDiscReason_ == 202 || lastDiscReason_ == 203 ||
                       lastDiscReason_ == 204 || lastDiscReason_ == 205);
      if (elapsed >= 12000UL || (authFail && elapsed >= 3500UL)) {
        provFailReason_ = lastDiscReason_;
        provState_      = PROV_FAILED;
        memset(provPass_, 0, sizeof(provPass_)); // Immediately wipe unverified password from RAM!
        WiFi.disconnect(false, false);
        Serial.printf("[WIFI-PROV] Validation FAILED for '%s' (reason=%u) -> NVS preserved!\n",
                      provSsid_, (unsigned)provFailReason_);
        if (portal_.isActive()) {
          setState(WIFI_STATE_AP_PORTAL);
        } else if (storage_.count() > 0) {
          // Restore prior working saved network cleanly
          startPriorityScanAndConnect();
        } else {
          setState(WIFI_STATE_FAILED);
        }
      }
      return;
    }

    // Refresh cached RSSI gently every 2s while connected (zero-heap!)
    if (state_ == WIFI_STATE_CONNECTED) {
      if (WiFi.status() != WL_CONNECTED) {
        Serial.println(F("[WIFI] STA link dropped (poll) -> RECONNECTING"));
        clearCachedLink();
        hadConnectedOnce_ = true;
        setState(WIFI_STATE_RECONNECTING);
        scheduleBackoff(nowMs);
        return;
      }
      if (nowMs - lastRssiPollMs_ >= 2000UL) {
        lastRssiPollMs_ = nowMs;
        cachedRssi_     = (int8_t)WiFi.RSSI();
      }
    }

    // 1. Poll async 2.4 GHz scan completion
    if (scanInFlight_) {
      int16_t n = WiFi.scanComplete();
      if (n >= 0) {
        ingestScanResults((uint16_t)n);
        WiFi.scanDelete();
        scanInFlight_ = false;
        if (connectAfterScan_) {
          connectAfterScan_ = false;
          buildPriorityCandidates();
          if (candidateCount_ > 0) {
            // Brief non-blocking 350ms RF settle after scan before WiFi.begin() (prevents ESP32-C3 status=6 race!)
            pendingCandidateMs_ = nowMs + 350UL;
          } else {
            onAllCandidatesExhausted(nowMs);
          }
        } else if (!isOnline() && !portal_.isActive() && state_ == WIFI_STATE_SCANNING) {
          setState(hadConnectedOnce_ ? WIFI_STATE_RECONNECTING : WIFI_STATE_DISCONNECTED);
        }
      } else if (n == WIFI_SCAN_FAILED || ((int32_t)(millis() - scanStartMs_) > 7000)) {
        WiFi.scanDelete();
        scanInFlight_ = false;
        if (connectAfterScan_) {
          connectAfterScan_ = false;
          buildFallbackAllSaved();
          pendingCandidateMs_ = millis() + 350UL;
        } else if (!isOnline() && !portal_.isActive() && state_ == WIFI_STATE_SCANNING) {
          setState(hadConnectedOnce_ ? WIFI_STATE_RECONNECTING : WIFI_STATE_DISCONNECTED);
        }
      }
    }

    // 1b. Non-blocking deferred candidate start (allows disconnect/scan teardown to settle cleanly)
    if (pendingCandidateMs_ != 0 && !connectInFlight_ && (int32_t)(nowMs - pendingCandidateMs_) >= 0) {
      pendingCandidateMs_ = 0;
      tryNextCandidate(nowMs);
      return; // Never evaluate connect timeout on the same tick WiFi.begin() was invoked!
    }

    // 2. Poll active non-blocking connection attempt (connecting or reconnecting in flight)
    if (connectInFlight_) {
      if (WiFi.status() == WL_CONNECTED && WiFi.localIP() != IPAddress(0, 0, 0, 0)) {
        onLinkGotIp(millis());
        return;
      }

      // Timeout after 10s per candidate SSID (signed delta prevents uint32_t underflow!)
      uint32_t curMs = millis();
      if ((int32_t)(curMs - connectStartMs_) >= 10000) {
        Serial.printf("[WIFI] Timeout on '%s' (status=%d, reason=%u)\n",
                      connectingSsid_, (int)WiFi.status(), lastDiscReason_);
        connectInFlight_ = false;
        WiFi.disconnect(false, false);
        candidateIdx_++;
        if (candidateIdx_ < candidateCount_) {
          pendingCandidateMs_ = curMs + 450UL; // Clean non-blocking settle before next SSID
        } else {
          onAllCandidatesExhausted(curMs);
        }
      }
      return;
    }

    // 3. Exponential backoff reconnect when disconnected/reconnecting/failed
    if ((state_ == WIFI_STATE_DISCONNECTED || state_ == WIFI_STATE_RECONNECTING || state_ == WIFI_STATE_FAILED)
        && powerMode_ == WIFI_PWR_NORMAL && storage_.count() > 0) {
      if (nextRetryMs_ != 0 && (int32_t)(nowMs - nextRetryMs_) >= 0) {
        nextRetryMs_ = 0;
        startAsyncScan(true);
      }
    }

    // 4. Hotspot shutdown/restart auto-recovery while in fallback AP_PORTAL:
    //    If AP was opened automatically (and 0 phone clients attached),
    //    gently probe saved networks every 25s so returning hotspots reconnect automatically!
    if (state_ == WIFI_STATE_AP_PORTAL && powerMode_ == WIFI_PWR_NORMAL && storage_.count() > 0) {
      if (!portalManual_ && WiFi.softAPgetStationNum() == 0) {
        if (portalProbeMs_ == 0) portalProbeMs_ = nowMs + 25000UL;
        if ((int32_t)(nowMs - portalProbeMs_) >= 0 && !scanInFlight_ && !connectInFlight_) {
          portalProbeMs_ = nowMs + 25000UL;
          Serial.println(F("[WIFI] Background hotspot recovery probe..."));
          startAsyncScan(true);
        }
      }
    }
  }

private:
  void onLinkGotIp(uint32_t nowMs) {
    if (WiFi.status() != WL_CONNECTED) return;
    IPAddress ip = WiFi.localIP();
    if (ip == IPAddress(0, 0, 0, 0)) return;

    bool wasReconnect = hadConnectedOnce_;
    hadConnectedOnce_ = true;
    connectInFlight_  = false;
    clearBackoff();

    // If this connection came from Validate-Before-Commit provisioning, commit to NVS NOW!
    bool fromProv = (provState_ == PROV_TESTING);
    if (fromProv) {
      storage_.upsert(provSsid_, provPass_, true);
      memset(provPass_, 0, sizeof(provPass_)); // Never keep plaintext password in RAM!
      provState_      = PROV_SUCCESS;
      provFailReason_ = 0;
      Serial.printf("[WIFI-PROV] Validated & committed '%s' to NVS!\n", provSsid_);
      if (portal_.isActive()) {
        // Defer SoftAP teardown by 8s so the phone's captive portal receives SUCCESS + new IP!
        provApCloseMs_ = nowMs + 8000UL;
      }
    } else if (portal_.isActive()) {
      portalManual_ = false;
      portal_.stopAP();
    }
    WiFi.setAutoReconnect(false); // WifiManager remains single reconnect authority
    WiFi.setSleep(true);
    WiFi.setTxPower(WIFI_POWER_8_5dBm);

    // Populate zero-heap cached telemetry
    String ss = WiFi.SSID();
    strncpy(cachedSsid_, ss.c_str(), SSID_MAX_LEN - 1);
    cachedSsid_[SSID_MAX_LEN - 1] = '\0';
    snprintf(cachedIp_, sizeof(cachedIp_), "%u.%u.%u.%u", ip[0], ip[1], ip[2], ip[3]);
    cachedRssi_     = (int8_t)WiFi.RSSI();
    lastRssiPollMs_ = nowMs;

    if (wasReconnect && state_ != WIFI_STATE_CONNECTED) {
      reconnectCount_++;
    }
    setState(WIFI_STATE_CONNECTED);
    configTime(utcOffsetSec_, 0, "pool.ntp.org", "time.google.com", "time.nist.gov");
    Serial.printf("[WIFI] CONNECTED to '%s' IP=%s RSSI=%d dBm (reconn=%u)\n",
                  cachedSsid_, cachedIp_, (int)cachedRssi_, (unsigned)reconnectCount_);
  }

  void clearCachedLink() {
    cachedSsid_[0]      = '\0';
    cachedIp_[0]        = '\0';
    cachedRssi_         = 0;
    connectInFlight_    = false;
    pendingCandidateMs_ = 0;
  }

  void setState(WifiState s) {
    if (state_ == s) return;
    state_ = s;
    if (stateCb_) stateCb_(s, getInfo());
  }

  void ingestScanResults(uint16_t total) {
    scanCount_ = 0;
    for (uint16_t i = 0; i < total && scanCount_ < MAX_SCAN_RESULTS; i++) {
      String ssid = WiFi.SSID(i);
      if (ssid.length() == 0) continue;
      bool dup = false;
      for (uint8_t j = 0; j < scanCount_; j++) {
        if (strcmp(scans_[j].ssid, ssid.c_str()) == 0) {
          if (WiFi.RSSI(i) > scans_[j].rssi) scans_[j].rssi = (int8_t)WiFi.RSSI(i);
          dup = true; break;
        }
      }
      if (dup) continue;
      memset(&scans_[scanCount_], 0, sizeof(ScannedNet));
      strncpy(scans_[scanCount_].ssid, ssid.c_str(), SSID_MAX_LEN - 1);
      scans_[scanCount_].rssi     = (int8_t)WiFi.RSSI(i);
      scans_[scanCount_].authMode = (uint8_t)WiFi.encryptionType(i);
      scans_[scanCount_].channel  = (uint8_t)WiFi.channel(i);
      scans_[scanCount_].isSaved  = (storage_.findIndex(scans_[scanCount_].ssid) >= 0);
      scanCount_++;
    }
    Serial.printf("[WIFI] Scan found %u 2.4GHz networks:\n", scanCount_);
    for (uint8_t i = 0; i < scanCount_; i++) {
      Serial.printf("  - '%s' (%d dBm ch%u)%s\n", scans_[i].ssid, scans_[i].rssi,
                    scans_[i].channel, scans_[i].isSaved ? " [SAVED]" : "");
    }
  }

  // Build ordered candidate list: saved networks VISIBLE in 2.4 GHz scan first (strict priority order!)
  void buildPriorityCandidates() {
    candidateCount_ = 0;
    candidateIdx_   = 0;
    for (uint8_t s = 0; s < storage_.count(); s++) {
      const WifiCredSlot* slot = storage_.get(s);
      for (uint8_t k = 0; k < scanCount_; k++) {
        if (strcmp(slot->ssid, scans_[k].ssid) == 0) {
          candidates_[candidateCount_++] = s;
          break;
        }
      }
    }
    // If none appeared in scan (e.g., hidden SSID or temporarily off), only try slot 0
    // when not in portal probe mode so we don't spam unreachable routers!
    if (candidateCount_ == 0 && !portal_.isActive()) {
      buildFallbackAllSaved();
    }
  }

  void buildFallbackAllSaved() {
    candidateCount_ = 0;
    candidateIdx_   = 0;
    for (uint8_t s = 0; s < storage_.count(); s++) candidates_[candidateCount_++] = s;
  }

  void tryNextCandidate(uint32_t nowMs) {
    if (candidateIdx_ < candidateCount_) {
      beginConnectSlot(candidates_[candidateIdx_]);
    } else {
      onAllCandidatesExhausted(nowMs);
    }
  }

  void onAllCandidatesExhausted(uint32_t nowMs) {
    connectInFlight_ = false;
    failRounds_++;
    if (portal_.isActive()) {
      // Stay cleanly in AP_PORTAL and wait for next background probe
      portalProbeMs_ = nowMs + 25000UL;
      setState(WIFI_STATE_AP_PORTAL);
      return;
    }
    if (failRounds_ >= 3 && !hadConnectedOnce_) {
      // Initial boot with no reachable saved network -> open fallback AP portal
      // (auto-probe keeps checking every 25s when no client is attached!)
      portalManual_  = false;
      portal_.startAP();
      WiFi.setTxPower(WIFI_POWER_8_5dBm);
      portalProbeMs_ = nowMs + 25000UL;
      setState(WIFI_STATE_AP_PORTAL);
    } else if (failRounds_ >= 4 && hadConnectedOnce_) {
      // Hotspot stayed off for multiple rounds -> mark FAILED & keep gentle 30s backoff
      backoffMs_ = 30000UL;
      setState(WIFI_STATE_FAILED);
      scheduleBackoff(nowMs);
    } else {
      setState(hadConnectedOnce_ ? WIFI_STATE_RECONNECTING : WIFI_STATE_DISCONNECTED);
      scheduleBackoff(nowMs);
    }
  }

  void beginConnectSlot(uint8_t slotIdx) {
    const WifiCredSlot* slot = storage_.get(slotIdx);
    if (!slot) {
      connectInFlight_ = false;
      setState(WIFI_STATE_FAILED);
      return;
    }

    strncpy(connectingSsid_, slot->ssid, SSID_MAX_LEN - 1);
    connectingSsid_[SSID_MAX_LEN - 1] = '\0';

    // Stop idle fallback SoftAP before STA association so ESP32-C3's single 2.4 GHz radio
    // is never pinned to SoftAP ch1 while associating with a hotspot on another channel!
    if (portal_.isActive() && !portalManual_ && WiFi.softAPgetStationNum() == 0) {
      portal_.stopAP();
    }

    WiFi.setAutoReconnect(false);
    if (WiFi.status() == WL_CONNECTED) {
      WiFi.disconnect(false, false);
    }
    if (!portal_.isActive() && WiFi.getMode() != WIFI_STA) {
      WiFi.mode(WIFI_STA);
    }
    WiFi.setSleep(true);
    WiFi.setMinSecurity(WIFI_AUTH_WPA_WPA2_PSK);
    wl_status_t rc = WiFi.begin(slot->ssid, slot->pass);
    // ESP32-C3 SuperMini ceramic antenna optimum (8.5 dBm avoids RF distortion!)
    WiFi.setTxPower(WIFI_POWER_8_5dBm);

    connectInFlight_ = true;
    connectStartMs_  = millis();
    lastDiscReason_  = 0;
    setState(hadConnectedOnce_ ? WIFI_STATE_RECONNECTING : WIFI_STATE_CONNECTING);
    Serial.printf("[WIFI] %s slot #%u '%s' (mode=%d rc=%d TX=8.5dBm)...\n",
                  hadConnectedOnce_ ? "Reconnecting" : "Connecting",
                  slotIdx + 1, slot->ssid, (int)WiFi.getMode(), (int)rc);
  }

  void scheduleBackoff(uint32_t nowMs) {
    nextRetryMs_ = nowMs + backoffMs_;
    Serial.printf("[WIFI] Next retry in %lu ms (backoff)\n", (unsigned long)backoffMs_);
    backoffMs_ = min<uint32_t>(30000UL, backoffMs_ * 2UL);
  }

  static void appendEscapedJson(String& out, const char* s) {
    for (; s && *s; s++) {
      if (*s == '"' || *s == '\\') out += '\\';
      out += *s;
    }
  }

  WifiStorage   storage_;
  WifiPortal    portal_;
  StateCallback stateCb_          = nullptr;
  WifiState     state_            = WIFI_STATE_DISCONNECTED;
  WifiPowerMode powerMode_        = WIFI_PWR_NORMAL;
  int32_t       utcOffsetSec_     = DEFAULT_UTC_OFFSET_SEC;

  bool          eventRegistered_  = false;
  bool          routesRegistered_ = false;
  volatile bool evGotIp_          = false;
  volatile bool evDisconnected_   = false;
  volatile uint8_t evDiscReason_  = 0;

  char          cachedSsid_[SSID_MAX_LEN] = {};
  char          cachedIp_[20]             = {};
  int8_t        cachedRssi_               = 0;
  uint32_t      lastRssiPollMs_           = 0;

  ScannedNet    scans_[MAX_SCAN_RESULTS];
  uint8_t       scanCount_        = 0;
  bool          scanInFlight_     = false;
  bool          connectAfterScan_ = false;
  uint32_t      scanStartMs_      = 0;

  uint8_t       candidates_[MAX_SAVED_NETWORKS] = {};
  uint8_t       candidateCount_   = 0;
  uint8_t       candidateIdx_     = 0;
  char          connectingSsid_[SSID_MAX_LEN] = {};
  bool          connectInFlight_  = false;
  uint32_t      connectStartMs_   = 0;
  uint32_t      pendingCandidateMs_ = 0;
  uint8_t       lastDiscReason_   = 0;

  uint32_t      backoffMs_        = 2000;
  uint32_t      nextRetryMs_      = 0;
  uint8_t       failRounds_       = 0;
  bool          hadConnectedOnce_ = false;
  uint16_t      reconnectCount_   = 0;
  bool          portalManual_     = false;
  bool          offlineForced_    = false;
  uint32_t      portalProbeMs_    = 0;

  // Validate-Before-Commit provisioning state (RAM-only password wiped immediately!)
  ProvState     provState_        = PROV_IDLE;
  char          provSsid_[SSID_MAX_LEN] = {};
  char          provPass_[PASS_MAX_LEN] = {};
  uint32_t      provStartMs_      = 0;
  uint32_t      provApCloseMs_    = 0;
  uint8_t       provFailReason_   = 0;
};

} // namespace WifiMod
