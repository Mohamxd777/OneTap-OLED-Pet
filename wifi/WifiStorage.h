#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include <string.h>
#include "WifiTypes.h"
#include "../config.h"

// ============================================================================
// wifi/WifiStorage.h
// Persistent ESP32 NVS storage for multiple known Wi-Fi networks.
// SECURITY: Never prints any password in plain text to Serial or OLED!
// ============================================================================

namespace WifiMod {

class WifiStorage {
public:
  void begin() {
    prefs_.begin("wifi_cfg", false);
    loadAll();
    // Ensure locally configured priority networks from secrets.h exist in NVS
    // without wiping extra user-added slots or unrelated NVS namespaces.
    ensureDefaultsConfirmed();
  }

  uint8_t count() const { return count_; }

  const WifiCredSlot* get(uint8_t idx) const {
    return (idx < count_) ? &slots_[idx] : nullptr;
  }

  int8_t findIndex(const char* ssid) const {
    if (!ssid || !ssid[0]) return -1;
    for (uint8_t i = 0; i < count_; i++) {
      if (slots_[i].used && strcmp(slots_[i].ssid, ssid) == 0) return (int8_t)i;
    }
    return -1;
  }

  // Insert or update credentials; if prioritize==true, move to slot 0!
  bool upsert(const char* ssid, const char* pass, bool prioritize = true) {
    if (!ssid || !ssid[0]) return false;
    int8_t idx = findIndex(ssid);

    WifiCredSlot entry;
    memset(&entry, 0, sizeof(entry));
    strncpy(entry.ssid, ssid, SSID_MAX_LEN - 1);
    if (pass) strncpy(entry.pass, pass, PASS_MAX_LEN - 1);
    entry.used = true;

    if (idx >= 0) {
      // Avoid redundant NVS writes if SSID, password, and priority slot are already identical
      bool samePass = (strcmp(slots_[idx].pass, entry.pass) == 0);
      if (samePass && (!prioritize || idx == 0)) {
        return true;
      }
      if (prioritize && idx > 0) {
        for (int8_t i = idx; i > 0; i--) slots_[i] = slots_[i - 1];
        slots_[0] = entry;
      } else {
        slots_[idx] = entry;
      }
    } else {
      if (prioritize) {
        uint8_t newCnt = min<uint8_t>(count_ + 1, MAX_SAVED_NETWORKS);
        for (int8_t i = newCnt - 1; i > 0; i--) slots_[i] = slots_[i - 1];
        slots_[0] = entry;
        count_ = newCnt;
      } else if (count_ < MAX_SAVED_NETWORKS) {
        slots_[count_++] = entry;
      } else {
        slots_[MAX_SAVED_NETWORKS - 1] = entry;
      }
    }

    persistAll();
    Serial.printf("[WIFI-NVS] Saved SSID='%s' (total=%u, pass=***)\n", entry.ssid, count_);
    return true;
  }

  bool forgetByIndex(uint8_t idx) {
    if (idx >= count_) return false;
    char removed[SSID_MAX_LEN];
    strncpy(removed, slots_[idx].ssid, SSID_MAX_LEN - 1);
    removed[SSID_MAX_LEN - 1] = '\0';

    for (uint8_t i = idx; i + 1 < count_; i++) slots_[i] = slots_[i + 1];
    count_--;
    memset(&slots_[count_], 0, sizeof(WifiCredSlot));
    persistAll();
    Serial.printf("[WIFI-NVS] Forgot SSID='%s' (remaining=%u)\n", removed, count_);
    return true;
  }

  bool forgetBySsid(const char* ssid) {
    int8_t idx = findIndex(ssid);
    return (idx >= 0) ? forgetByIndex((uint8_t)idx) : false;
  }

private:
  void loadAll() {
    memset(slots_, 0, sizeof(slots_));
    count_ = 0;
    uint8_t n = prefs_.getUChar("cnt", 0);
    if (n > MAX_SAVED_NETWORKS) n = MAX_SAVED_NETWORKS;
    for (uint8_t i = 0; i < n; i++) {
      char ks[8], kp[8];
      snprintf(ks, sizeof(ks), "s%u", i);
      snprintf(kp, sizeof(kp), "p%u", i);
      String s = prefs_.getString(ks, "");
      String p = prefs_.getString(kp, "");
      if (s.length() > 0) {
        strncpy(slots_[count_].ssid, s.c_str(), SSID_MAX_LEN - 1);
        strncpy(slots_[count_].pass, p.c_str(), PASS_MAX_LEN - 1);
        slots_[count_].used = true;
        count_++;
      }
    }
  }

  void ensureDefaultsConfirmed() {
    // Version gate syncs locally configured network(s) from secrets.h into "wifi_cfg" ONLY
    // (never touches unrelated NVS namespaces like evo_core, pers_cfg, prog_v1, cust_v1, mini_agent).
    uint8_t ver = prefs_.getUChar("seed_v", 0);
    if (count_ == 0 || ver < 4) {
      bool hasReal = false;
      for (uint8_t i = 0; i < DEFAULT_WIFI_COUNT; i++) {
        const char* ssid = DEFAULT_WIFI_LIST[i].ssid;
        if (ssid && ssid[0] && strncmp(ssid, "YOUR_", 5) != 0) { hasReal = true; break; }
      }
      if (hasReal) {
        // Replace ONLY the Wi-Fi credential list with the exact configured network(s)
        memset(slots_, 0, sizeof(slots_));
        count_ = 0;
        for (uint8_t i = 0; i < DEFAULT_WIFI_COUNT && count_ < MAX_SAVED_NETWORKS; i++) {
          const char* ssid = DEFAULT_WIFI_LIST[i].ssid;
          const char* pass = DEFAULT_WIFI_LIST[i].pass;
          if (!ssid || !ssid[0] || strncmp(ssid, "YOUR_", 5) == 0) continue;
          strncpy(slots_[count_].ssid, ssid, SSID_MAX_LEN - 1);
          if (pass) strncpy(slots_[count_].pass, pass, PASS_MAX_LEN - 1);
          slots_[count_].used = true;
          count_++;
        }
        persistAll();
        prefs_.putUChar("seed_v", 4);
        Serial.printf("[WIFI-NVS] Configured network list synced (%u network)\n", count_);
      }
    }
  }

  void persistAll() {
    prefs_.putUChar("cnt", count_);
    for (uint8_t i = 0; i < MAX_SAVED_NETWORKS; i++) {
      char ks[8], kp[8];
      snprintf(ks, sizeof(ks), "s%u", i);
      snprintf(kp, sizeof(kp), "p%u", i);
      if (i < count_ && slots_[i].used) {
        prefs_.putString(ks, slots_[i].ssid);
        prefs_.putString(kp, slots_[i].pass);
      } else {
        prefs_.remove(ks);
        prefs_.remove(kp);
      }
    }
  }

  Preferences  prefs_;
  WifiCredSlot slots_[MAX_SAVED_NETWORKS];
  uint8_t      count_ = 0;
};

} // namespace WifiMod
