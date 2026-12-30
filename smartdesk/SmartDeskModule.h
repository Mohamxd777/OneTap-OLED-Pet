#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include <string.h>
#include "SmartDeskTypes.h"
#include "../music.h"
#include "../wifi/WifiManager.h"
#include "../life/LifeModule.h"
#include "../personality/PersonalityModule.h"
#include "../sound.h"

// ============================================================================
// smartdesk/SmartDeskModule.h
// DeskBuddy Phase 13 — Device-First Smart Desk Controller.
//
// Reuses ALL existing systems (ZERO duplicate clocks, timers, BLE, Wi-Fi,
// or storage namespaces — persists compact checksummed blob inside existing
// "mini_agent" Preferences under key "desk_v1" with 5s write debounce!).
// ============================================================================

namespace SmartDeskMod {

class SmartDeskModule {
public:
  static constexpr const char* PREFS_KEY         = "desk_v1";
  static constexpr uint32_t    WRITE_DEBOUNCE_MS = 5000UL;

  struct Refs {
    Preferences*                       prefs = nullptr; // Existing "mini_agent" Preferences!
    MusicControllerApp*                music = nullptr;
    WifiMod::WifiManager*              wifi  = nullptr;
    LifeMod::LifeModule*               life  = nullptr;
    PersonalityMod::PersonalityModule* pers  = nullptr;
    SoundEngine*                       sound = nullptr;
  };

  void begin(const Refs& refs) {
    refs_ = refs;
    loadFromExistingPrefs();
    Serial.printf("[DESK] Smart Desk ready: profile=%s ble=%s\n",
                  deskProfileName(activeProfile()),
                  (refs_.music && refs_.music->isConnected()) ? "CONNECTED" : "ADV");
  }

  DeskProfileId activeProfile() const { return (DeskProfileId)(blob_.profileId % DESK_PROFILE_COUNT); }
  const DeskProfileConfig& activeConfig() const { return DESK_PROFILES[(uint8_t)activeProfile()]; }
  bool isDirty() const { return dirty_; }
  uint32_t writeCount() const { return writeCount_; }
  const char* lastMediaText() const { return lastMediaText_; }
  bool lastMediaDelivered() const { return lastMediaDelivered_; }
  uint32_t lastMediaMs() const { return lastMediaMs_; }

  // Apply profile without touching Evolution, Bond, Achievements, or Customization!
  bool applyProfileStrict(int32_t id, uint32_t nowMs, bool& dimOut, bool& autoMoodOut) {
    if (!isValidDeskProfile(id)) return false;

    blob_.profileId = (uint8_t)id;
    const DeskProfileConfig& cfg = DESK_PROFILES[id];

    dimOut      = cfg.dimScreen;
    autoMoodOut = cfg.autoMood;

    if (refs_.life) {
      refs_.life->setModeStrict((int32_t)cfg.lifeMode, nowMs);
      refs_.life->setQuietAudio(cfg.quietLifeAudio);
    }
    if (refs_.pers) {
      refs_.pers->setCaption(cfg.caption, nowMs, 2600UL);
    }
    markDirty(nowMs);

    Serial.printf("[DESK] Profile -> %s (autoMood=%d dim=%d quietLife=%d life=%u quick=%s)\n",
                  cfg.name, cfg.autoMood ? 1 : 0, cfg.dimScreen ? 1 : 0,
                  cfg.quietLifeAudio ? 1 : 0, (unsigned)cfg.lifeMode, cfg.quickToolName);
    return true;
  }

  bool cycleProfile(uint32_t nowMs, bool& dimOut, bool& autoMoodOut) {
    int32_t nxt = (int32_t)((blob_.profileId + 1U) % DESK_PROFILE_COUNT);
    return applyProfileStrict(nxt, nowMs, dimOut, autoMoodOut);
  }

  // Send valid BLE Consumer Control HID report via existing MusicControllerApp!
  bool sendMediaAction(DeskMediaAction act, uint32_t nowMs) {
    uint8_t mask = deskMediaBitmask(act);
    const char* lbl = deskMediaLabel(act);
    if (mask == 0 || !refs_.music) return false;

    bool sent = refs_.music->sendMediaKey(mask, lbl);
    lastMediaDelivered_ = sent;
    lastMediaMs_        = nowMs;
    snprintf(lastMediaText_, sizeof(lastMediaText_), "%s %s", lbl, sent ? "[BT OK]" : "[NO BT]");
    if (refs_.sound) refs_.sound->play(sent ? SFX_MENU_SELECT : SFX_ANNOYED);
    return sent;
  }

  bool isBleConnected() const { return refs_.music && refs_.music->isConnected(); }
  uint16_t bleSentCount() const { return refs_.music ? refs_.music->commandsSent() : 0; }

  bool isWifiOnline() const { return refs_.wifi && refs_.wifi->isOnline(); }
  int8_t wifiRssi() const { return refs_.wifi ? refs_.wifi->getInfo().rssi : 0; }

  void service(uint32_t nowMs, bool allowNvsWrite) {
    if (!allowNvsWrite || !dirty_) return;
    if ((lastWriteMs_ == 0 && (uint32_t)(nowMs - lastDirtyMs_) >= WRITE_DEBOUNCE_MS) ||
        (lastWriteMs_ != 0 && (uint32_t)(nowMs - lastWriteMs_) >= WRITE_DEBOUNCE_MS)) {
      commitToExistingPrefs(nowMs);
    }
  }

  bool flushIfDirty(uint32_t nowMs) {
    if (!dirty_) return false;
    return commitToExistingPrefs(nowMs);
  }

  // Fixed-buffer JSON serializer for GET /api/desk (zero heap!)
  int formatSmartDeskJson(char* buf, size_t cap, bool dimNow, bool autoMoodNow) const {
    const DeskProfileConfig& c = activeConfig();
    const char* lMode = refs_.life ? LifeMod::lifeModeName(refs_.life->mode()) : "Calm";
    bool qLife = refs_.life ? refs_.life->quietAudio() : c.quietLifeAudio;
    return snprintf(buf, cap,
      "{\"id\":%u,\"name\":\"%s\",\"cap\":\"%s\",\"quick\":\"%s\","
      "\"dim\":%s,\"auto\":%s,\"life\":\"%s\",\"quiet\":%s,"
      "\"ble\":%s,\"sent\":%u,\"wifi\":%s,\"rssi\":%d,"
      "\"last\":\"%s\",\"ok\":%s}",
      (unsigned)activeProfile(), c.name, c.caption, c.quickToolName,
      dimNow ? "true" : "false", autoMoodNow ? "true" : "false",
      lMode, qLife ? "true" : "false",
      isBleConnected() ? "true" : "false", (unsigned)bleSentCount(),
      isWifiOnline() ? "true" : "false", (int)wifiRssi(),
      lastMediaText_[0] ? lastMediaText_ : "None",
      lastMediaDelivered_ ? "true" : "false");
  }

private:
  void loadFromExistingPrefs() {
    blob_ = DeskProfileBlob{};
    bool recovered = false;
    if (refs_.prefs && refs_.prefs->isKey(PREFS_KEY) &&
        refs_.prefs->getBytesLength(PREFS_KEY) == sizeof(DeskProfileBlob)) {
      DeskProfileBlob tmp{};
      if (refs_.prefs->getBytes(PREFS_KEY, &tmp, sizeof(tmp)) == sizeof(tmp)) {
        recovered = !validateAndRecoverDeskBlob(tmp);
        blob_ = tmp;
      } else {
        blob_.checksum = computeDeskChecksum(blob_);
        recovered = true;
      }
    } else {
      blob_.checksum = computeDeskChecksum(blob_);
    }
    lastCommitted_ = blob_;
    dirty_ = false;
    if (recovered) {
      Serial.println(F("[DESK-NVS] Recovered invalid desk profile blob -> Work"));
      markDirty(millis());
    }
  }

  void markDirty(uint32_t nowMs) {
    blob_.version  = DESK_SCHEMA_VERSION;
    blob_.checksum = computeDeskChecksum(blob_);
    if (memcmp(&blob_, &lastCommitted_, sizeof(DeskProfileBlob)) == 0) {
      dirty_ = false;
      return;
    }
    dirty_       = true;
    lastDirtyMs_ = nowMs;
  }

  bool commitToExistingPrefs(uint32_t nowMs) {
    if (!refs_.prefs) return false;
    blob_.checksum = computeDeskChecksum(blob_);
    if (memcmp(&blob_, &lastCommitted_, sizeof(DeskProfileBlob)) == 0) {
      dirty_ = false;
      return false;
    }
    size_t wrote = refs_.prefs->putBytes(PREFS_KEY, &blob_, sizeof(blob_));
    if (wrote != sizeof(blob_)) return false;

    lastCommitted_ = blob_;
    dirty_         = false;
    lastWriteMs_   = nowMs;
    writeCount_++;
    Serial.printf("[DESK-NVS] Saved profile=%s in 'mini_agent' (writes=%lu)\n",
                  deskProfileName(activeProfile()), (unsigned long)writeCount_);
    return true;
  }

  Refs            refs_;
  DeskProfileBlob blob_;
  DeskProfileBlob lastCommitted_;
  bool            dirty_              = false;
  uint32_t        lastDirtyMs_        = 0;
  uint32_t        lastWriteMs_        = 0;
  uint32_t        writeCount_         = 0;
  char            lastMediaText_[22]  = "";
  bool            lastMediaDelivered_ = false;
  uint32_t        lastMediaMs_        = 0;
};

} // namespace SmartDeskMod
