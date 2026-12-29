#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include <string.h>
#include "PersonalityTypes.h"

// ============================================================================
// personality/PersonalityStorage.h
// Isolated NVS persistence with safe v1 -> v2 migration for Personality AI.
//
// Guarantees:
//   - Dedicated isolated NVS namespace ("pers_cfg"); NEVER touches or
//     overwrites "mini_agent", "wifi_cfg", "evo_core", "prog_v1", "cust_v1",
//     "boss_v1", or "world_v1".
//   - Lossless v1 -> v2 migration preserves saved PersonalityType.
//   - Checksum validation protects against corrupted/missing NVS data.
//   - Dirty flag + 5000 ms write debounce; NEVER writes inside 60 FPS render!
// ============================================================================

namespace PersonalityMod {

class PersonalityStorage {
public:
  static constexpr const char* NVS_NAMESPACE     = "pers_cfg";
  static constexpr uint8_t     SCHEMA_VERSION    = 2;
  static constexpr uint32_t    WRITE_DEBOUNCE_MS = 5000UL;

  bool load(PersonalityMemoryBlob& out) {
    initDefaults(out);
    bool valid    = false;
    bool migrated = false;

    Preferences p;
    if (p.begin(NVS_NAMESPACE, true)) {
      if (p.isKey("blob") && p.getBytesLength("blob") == sizeof(PersonalityMemoryBlob)) {
        PersonalityMemoryBlob tmp;
        if (p.getBytes("blob", &tmp, sizeof(tmp)) == sizeof(tmp)) {
          if (tmp.version == SCHEMA_VERSION &&
              tmp.checksum == computePersBlobChecksum(tmp) &&
              isValidPersonality(tmp.activeType)) {
            out   = tmp;
            valid = true;
          }
        }
      }
      if (!valid) {
        // Safe v1 -> v2 migration or corruption fallback: preserve active personality!
        uint8_t rawType = p.getUChar("type", (uint8_t)PERS_PLAYFUL);
        if (isValidPersonality(rawType)) {
          out.activeType = rawType;
          migrated       = (p.getUChar("ver", 0) >= 1);
        }
        out.checksum = computePersBlobChecksum(out);
      }
      p.end();
    }

    lastCommitted_ = out;
    pending_       = out;
    dirty_         = migrated;
    if (migrated) lastChangeMs_ = millis();
    return valid || migrated;
  }

  void markChanged(const PersonalityMemoryBlob& next, uint32_t nowMs) {
    pending_          = next;
    pending_.version  = SCHEMA_VERSION;
    pending_.checksum = computePersBlobChecksum(pending_);

    if (memcmp(&pending_, &lastCommitted_, sizeof(PersonalityMemoryBlob)) == 0) {
      dirty_ = false;
      return;
    }
    dirty_        = true;
    lastChangeMs_ = nowMs;
  }

  // Safe non-rendering rate-limited commit tick (call strictly outside 60 FPS render!)
  bool service(uint32_t nowMs) {
    if (!dirty_) return false;
    if (lastWriteMs_ != 0 && (uint32_t)(nowMs - lastWriteMs_) < WRITE_DEBOUNCE_MS) {
      return false;
    }
    if (lastWriteMs_ == 0 && (uint32_t)(nowMs - lastChangeMs_) < WRITE_DEBOUNCE_MS) {
      return false;
    }
    return commitInternal(nowMs);
  }

  bool flushIfDirty(uint32_t nowMs) {
    if (!dirty_) return false;
    return commitInternal(nowMs);
  }

  bool     isDirty()    const { return dirty_; }
  uint32_t writeCount() const { return writeCount_; }

private:
  static void initDefaults(PersonalityMemoryBlob& b) {
    memset(&b, 0, sizeof(b));
    b.version       = SCHEMA_VERSION;
    b.activeType    = (uint8_t)PERS_PLAYFUL;
    b.lastGameId    = 0xFF;
    b.lastBossId    = 0xFF;
    b.lastAchId     = 0xFF;
    b.pattern       = (uint8_t)PAT_BALANCED;
    b.checksum      = computePersBlobChecksum(b);
  }

  bool commitInternal(uint32_t nowMs) {
    if (memcmp(&pending_, &lastCommitted_, sizeof(PersonalityMemoryBlob)) == 0) {
      dirty_ = false;
      return false;
    }
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, false)) {
      Serial.println(F("[PERS-NVS] Failed to open namespace 'pers_cfg'"));
      return false;
    }
    p.putUChar("ver",  SCHEMA_VERSION);
    p.putUChar("type", pending_.activeType); // Backward-safe fallback key
    size_t wrote = p.putBytes("blob", &pending_, sizeof(pending_));
    p.end();

    if (wrote != sizeof(pending_)) {
      Serial.println(F("[PERS-NVS] Write size mismatch"));
      return false;
    }

    lastCommitted_ = pending_;
    dirty_         = false;
    lastWriteMs_   = nowMs;
    writeCount_++;

    Serial.printf("[PERS-NVS] Committed %s trait=%s game=%u boss=%u (writes=%lu)\n",
                  personalityName((PersonalityType)lastCommitted_.activeType),
                  patternName((BehaviorPattern)lastCommitted_.pattern),
                  (unsigned)lastCommitted_.lastGameId,
                  (unsigned)lastCommitted_.lastBossId,
                  (unsigned long)writeCount_);
    return true;
  }

  PersonalityMemoryBlob lastCommitted_;
  PersonalityMemoryBlob pending_;
  bool                  dirty_        = false;
  uint32_t              lastChangeMs_ = 0;
  uint32_t              lastWriteMs_  = 0;
  uint32_t              writeCount_   = 0;
};

} // namespace PersonalityMod
