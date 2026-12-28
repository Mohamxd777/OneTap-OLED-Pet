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
// Non-blocking Wi-Fi State Machine for ESP32-C3 DeskBuddy!
//
// Features:
//   - Async non-blocking 2.4 GHz scanning (zero UI/visualizer freeze!)
//   - Priority-ordered multi-network connection (matches scan results first so
//     an out-of-range 5 GHz SSID never stalls connecting to #2 Mohelsheikh222!)
//   - Non-blocking timeouts + exponential backoff (2s -> 4s -> 8s -> 16s -> 30s)
//   - Captive AP fallback portal ("MiniAgent-Setup" @ 192.168.4.1)
//   - Battery power hooks (LOW_WARNING throttles scans; CRITICAL disables radio)
//   - Never logs Wi-Fi passwords in plain text!
// ============================================================================

namespace WifiMod {

class WifiManager {
public:
  using StateCallback = void (*)(WifiState newState, const WifiStatusInfo& info);

  void begin(int32_t utcOffsetSec = DEFAULT_UTC_OFFSET_SEC) {
    utcOffsetSec_ = utcOffsetSec;
    storage_.begin();

    // Register non-blocking ESP-IDF disconnect reason event listener (no password ever logged!)
    WiFi.onEvent([this](WiFiEvent_t event, WiFiEventInfo_t info) {
      if (event == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
        lastDiscReason_ = info.wifi_sta_disconnected.reason;
        if (state_ == WIFI_STATE_CONNECTED) {
          Serial.printf("[WIFI] Disconnected (reason=%u)\n", lastDiscReason_);
          setState(WIFI_STATE_DISCONNECTED);
          scheduleBackoff(millis());
        }
      }
    });

    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(false);
    WiFi.setSleep(true);
    WiFi.setTxPower(WIFI_POWER_8_5dBm); // ESP32-C3 SuperMini ceramic antenna optimum!

    clearBackoff();
    // Kick off async 2.4 GHz scan right away so we pick the highest-priority visible SSID immediately!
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
      setState(WIFI_STATE_DISABLED_BATT);
      Serial.println(F("[WIFI] Radio OFF (battery CRITICAL_SHUTDOWN)"));
    } else if (mode == WIFI_PWR_LOW_WARNING) {
      WiFi.setSleep(true);
      Serial.println(F("[WIFI] Throttled modem-sleep (battery LOW_WARNING)"));
    } else {
      if (state_ == WIFI_STATE_DISABLED_BATT) {
        WiFi.mode(WIFI_STA);
        clearBackoff();
        startPriorityScanAndConnect();
      }
    }
  }

  WifiPowerMode powerMode() const { return powerMode_; }

  // --- Public Clean Status API (for lyrics/, battery/, DeskClock, WebUI) ---
  bool       isOnline() const     { return state_ == WIFI_STATE_CONNECTED && WiFi.status() == WL_CONNECTED; }
  WifiState  state() const        { return state_; }
  int8_t     rssi() const         { return isOnline() ? (int8_t)WiFi.RSSI() : 0; }
  uint8_t    signalBars() const   { return isOnline() ? rssiToBars((int8_t)WiFi.RSSI()) : 0; }
  bool       isPortalOpen() const { return portal_.isActive(); }

  WifiStatusInfo getInfo() const {
    WifiStatusInfo info;
    memset(&info, 0, sizeof(info));
    info.state     = state_;
    info.powerMode = powerMode_;
    info.rssi      = rssi();
    info.signalBars = signalBars();
    info.lastDisconnectReason = lastDiscReason_;
    info.savedCount = storage_.count();
    info.scanCount  = scanCount_;

    if (isOnline()) {
      strncpy(info.activeSsid, WiFi.SSID().c_str(), SSID_MAX_LEN - 1);
      strncpy(info.ipStr, WiFi.localIP().toString().c_str(), sizeof(info.ipStr) - 1);
    } else if (portal_.isActive()) {
      strncpy(info.activeSsid, WifiPortal::AP_SSID, SSID_MAX_LEN - 1);
      strncpy(info.ipStr, portal_.apIP().toString().c_str(), sizeof(info.ipStr) - 1);
    } else if (state_ == WIFI_STATE_CONNECTING && connectingSsid_[0]) {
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
  }

  // Async non-blocking 2.4 GHz scan (never freezes 60 FPS loop!)
  void startAsyncScan(bool connectAfter = false) {
    if (powerMode_ == WIFI_PWR_CRITICAL_SHUTDOWN) return;
    if (scanInFlight_) return;

    connectAfterScan_ = connectAfter;
    if (WiFi.getMode() == WIFI_OFF) WiFi.mode(WIFI_STA);
    WiFi.scanDelete();
    int16_t res = WiFi.scanNetworks(true, false, false, 160); // async = true!
    if (res == WIFI_SCAN_RUNNING || res >= 0) {
      scanInFlight_ = true;
      scanStartMs_  = millis();
      if (!isOnline() && !portal_.isActive()) setState(WIFI_STATE_SCANNING);
      Serial.println(F("[WIFI] Async 2.4GHz scan started..."));
    }
  }

  // Clear backoff & run full priority scan -> connect sequence (Mohelsheikh -> Mohelsheikh222 -> S26 Ultra)
  void startPriorityScanAndConnect() {
    if (powerMode_ == WIFI_PWR_CRITICAL_SHUTDOWN) return;
    clearBackoff();
    candidateCount_ = 0;
    candidateIdx_   = 0;
    startAsyncScan(true);
  }

  // Save new/updated credentials at priority #0 & connect immediately
  void saveAndConnect(const char* ssid, const char* pass) {
    if (!ssid || !ssid[0]) return;
    storage_.upsert(ssid, pass, true);
    clearBackoff();
    beginConnectSlot(0);
  }

  // Connect to an already-saved slot index directly
  void connectSavedIndex(uint8_t idx) {
    if (idx >= storage_.count()) return;
    clearBackoff();
    beginConnectSlot(idx);
  }

  // Forget active or indexed network
  bool forgetActive() {
    if (isOnline()) {
      String cur = WiFi.SSID();
      WiFi.disconnect(false, false);
      setState(WIFI_STATE_DISCONNECTED);
      bool ok = storage_.forgetBySsid(cur.c_str());
      startPriorityScanAndConnect();
      return ok;
    }
    return false;
  }

  bool forgetByIndex(uint8_t idx) {
    const WifiCredSlot* sl = storage_.get(idx);
    bool wasActive = (sl && isOnline() && strcmp(WiFi.SSID().c_str(), sl->ssid) == 0);
    bool ok = storage_.forgetByIndex(idx);
    if (wasActive) {
      WiFi.disconnect(false, false);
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
  void startPortal() {
    if (powerMode_ == WIFI_PWR_CRITICAL_SHUTDOWN) return;
    portal_.startAP();
    setState(WIFI_STATE_AP_PORTAL);
    startAsyncScan(false); // Populate nearby 2.4GHz list for phone UI!
  }

  void stopPortal() {
    portal_.stopAP();
    if (WiFi.status() == WL_CONNECTED) setState(WIFI_STATE_CONNECTED);
    else { setState(WIFI_STATE_DISCONNECTED); startPriorityScanAndConnect(); }
  }

  // Attach Wi-Fi portal & REST routes onto the shared WebServer (port 80)
  void registerWebRoutes(WebServer& server) {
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
      String j = "{";
      j += "\"state\":\"" + String(stateName(info.state)) + "\",";
      j += "\"ssid\":\"" + escapeJson(info.activeSsid) + "\",";
      j += "\"ip\":\"" + String(info.ipStr) + "\",";
      j += "\"rssi\":" + String(info.rssi) + ",";
      j += "\"bars\":" + String(info.signalBars) + ",";
      j += "\"reason\":" + String(info.lastDisconnectReason) + ",";
      j += "\"saved\":[";
      for (uint8_t i = 0; i < storage_.count(); i++) {
        if (i) j += ",";
        j += "\"" + escapeJson(storage_.get(i)->ssid) + "\"";
      }
      j += "],\"scan\":[";
      for (uint8_t i = 0; i < scanCount_; i++) {
        if (i) j += ",";
        j += "{\"ssid\":\"" + escapeJson(scans_[i].ssid) + "\",\"rssi\":" + String(scans_[i].rssi)
          + ",\"ch\":" + String(scans_[i].channel) + ",\"saved\":" + (scans_[i].isSaved ? "true" : "false") + "}";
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
      saveAndConnect(s.c_str(), p.c_str());
      server.send(200, "text/plain", "Connecting to " + s + "...");
    });

    server.on("/api/wifi/forget", HTTP_POST, [this, &server]() {
      String s = server.arg("ssid");
      bool ok = forgetBySsid(s.c_str());
      server.send(200, "text/plain", ok ? "Forgotten" : "Not found");
    });
  }

  // --- Non-Blocking Main Loop Update (ZERO blocking delays!) ---
  void update(uint32_t nowMs) {
    if (powerMode_ == WIFI_PWR_CRITICAL_SHUTDOWN) return;

    portal_.update();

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
          tryNextCandidate(nowMs);
        } else if (!isOnline() && !portal_.isActive()) {
          setState(WIFI_STATE_DISCONNECTED);
        }
      } else if (n == WIFI_SCAN_FAILED || (nowMs - scanStartMs_ > 7000UL)) {
        WiFi.scanDelete();
        scanInFlight_ = false;
        if (connectAfterScan_) {
          connectAfterScan_ = false;
          buildFallbackAllSaved();
          tryNextCandidate(nowMs);
        }
      }
    }

    // 2. Poll active non-blocking connection attempt
    if (state_ == WIFI_STATE_CONNECTING) {
      if (WiFi.status() == WL_CONNECTED) {
        clearBackoff();
        if (portal_.isActive()) portal_.stopAP();
        WiFi.setAutoReconnect(true);
        setState(WIFI_STATE_CONNECTED);
        configTime(utcOffsetSec_, 0, "pool.ntp.org", "time.google.com", "time.nist.gov");
        Serial.printf("[WIFI] CONNECTED to '%s' IP=%s RSSI=%d dBm\n",
                      WiFi.SSID().c_str(), WiFi.localIP().toString().c_str(), WiFi.RSSI());
        return;
      }

      // Timeout after 9s per candidate SSID (non-blocking!)
      if (nowMs - connectStartMs_ >= 9000UL) {
        Serial.printf("[WIFI] Timeout on '%s' (status=%d, reason=%u)\n",
                      connectingSsid_, (int)WiFi.status(), lastDiscReason_);
        WiFi.disconnect(false, false);
        candidateIdx_++;
        tryNextCandidate(nowMs);
      }
      return;
    }

    // 3. Exponential backoff reconnect when disconnected (skipped if LOW_WARNING throttled)
    if (state_ == WIFI_STATE_DISCONNECTED && powerMode_ == WIFI_PWR_NORMAL) {
      if (nextRetryMs_ != 0 && nowMs >= nextRetryMs_) {
        nextRetryMs_ = 0;
        startAsyncScan(true);
      }
    }
  }

private:
  void setState(WifiState s) {
    if (state_ == s) return;
    state_ = s;
    if (stateCb_) stateCb_(s, getInfo());
  }

  void ingestScanResults(uint16_t total) {
    scanCount_ = 0;
    // Sort strongest RSSI first while deduplicating SSIDs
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
    // If none appeared in scan (e.g., hidden SSID), try all saved slots in order
    if (candidateCount_ == 0) buildFallbackAllSaved();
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
      failRounds_++;
      if (failRounds_ >= 2 && !portal_.isActive()) {
        // Fallback: open AP setup portal so user can easily configure Wi-Fi from phone!
        portal_.startAP();
        setState(WIFI_STATE_AP_PORTAL);
      } else {
        setState(WIFI_STATE_DISCONNECTED);
        scheduleBackoff(nowMs);
      }
    }
  }

  void beginConnectSlot(uint8_t slotIdx) {
    const WifiCredSlot* slot = storage_.get(slotIdx);
    if (!slot) return;

    strncpy(connectingSsid_, slot->ssid, SSID_MAX_LEN - 1);
    connectingSsid_[SSID_MAX_LEN - 1] = '\0';

    WiFi.setAutoReconnect(false);
    WiFi.disconnect(false, false);
    if (!portal_.isActive()) WiFi.mode(WIFI_STA);
    WiFi.setSleep(true);
    WiFi.setMinSecurity(WIFI_AUTH_WPA_WPA2_PSK);
    WiFi.begin(slot->ssid, slot->pass);
    // ESP32-C3 SuperMini ceramic antenna fix (8.5 dBm avoids RF distortion on clones!)
    WiFi.setTxPower(WIFI_POWER_8_5dBm);

    connectStartMs_ = millis();
    lastDiscReason_ = 0;
    setState(WIFI_STATE_CONNECTING);
    Serial.printf("[WIFI] Connecting to priority slot #%u '%s' (TX=8.5dBm)...\n",
                  slotIdx + 1, slot->ssid);
  }

  void scheduleBackoff(uint32_t nowMs) {
    nextRetryMs_ = nowMs + backoffMs_;
    Serial.printf("[WIFI] Next retry in %lu ms (backoff)\n", (unsigned long)backoffMs_);
    backoffMs_ = min<uint32_t>(30000UL, backoffMs_ * 2UL);
  }

  static String escapeJson(const char* s) {
    String out;
    for (; s && *s; s++) {
      if (*s == '"' || *s == '\\') out += '\\';
      out += *s;
    }
    return out;
  }

  WifiStorage   storage_;
  WifiPortal    portal_;
  StateCallback stateCb_        = nullptr;
  WifiState     state_          = WIFI_STATE_DISCONNECTED;
  WifiPowerMode powerMode_      = WIFI_PWR_NORMAL;
  int32_t       utcOffsetSec_   = DEFAULT_UTC_OFFSET_SEC;

  ScannedNet    scans_[MAX_SCAN_RESULTS];
  uint8_t       scanCount_      = 0;
  bool          scanInFlight_   = false;
  bool          connectAfterScan_ = false;
  uint32_t      scanStartMs_    = 0;

  uint8_t       candidates_[MAX_SAVED_NETWORKS] = {};
  uint8_t       candidateCount_ = 0;
  uint8_t       candidateIdx_   = 0;
  char          connectingSsid_[SSID_MAX_LEN] = {};
  uint32_t      connectStartMs_ = 0;
  uint8_t       lastDiscReason_ = 0;

  uint32_t      backoffMs_      = 2000;
  uint32_t      nextRetryMs_    = 0;
  uint8_t       failRounds_     = 0;
};

} // namespace WifiMod
