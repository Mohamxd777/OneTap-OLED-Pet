#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include <string.h>
#include "ProgressionTypes.h"

// ============================================================================
// progression/ProgressionStorage.h
// Isolated NVS persistence for DeskBuddy v1.0 Phase 3 (Achievements & Missions).
//
// Design Guarantees:
//   - Dedicated isolated NVS namespace ("prog_v1"); NEVER touches or overwrites
//     "mini_agent", "wifi_cfg", "evo_core", or "pers_cfg".
//   - Fixed-size atomic blob storage with FNV-1a checksum validation.
//   - Dirty flag + time-based write rate-limiting/debounce (5000 ms routine,
//     1500 ms for important unlock/completion events).
//   - Skips NVS writes completely when blob contents are unchanged.
//   - Committed strictly from non-rendering service() / flushIfDirty().
// ============================================================================

namespace ProgressionMod {

class ProgressionStorage {
public:
  static constexpr const char* NVS_NAMESPACE       = "prog_v1";
  static constexpr uint8_t     SCHEMA_VERSION      = 4;
  static constexpr uint32_t    ROUTINE_DEBOUNCE_MS = 5000UL;
  static constexpr uint32_t    URGENT_DEBOUNCE_MS  = 1500UL;

  bool load(ProgressionBlob& out) {
    memset(&out, 0, sizeof(out));
    out.version = SCHEMA_VERSION;

    bool valid = false;
    bool migrated = false;
    Preferences p;
    if (p.begin(NVS_NAMESPACE, true)) {
      if (p.isKey("blob")) {
        size_t sz = p.getBytesLength("blob");
        if (sz == sizeof(ProgressionBlob)) {
          ProgressionBlob tmp;
          if (p.getBytes("blob", &tmp, sizeof(tmp)) == sizeof(tmp)) {
            if (tmp.version == SCHEMA_VERSION && tmp.checksum == computeBlobChecksum(tmp)) {
              out   = tmp;
              valid = true;
            }
          }
        } else if (sz == sizeof(ProgressionBlobV3)) {
          // Lossless v3 -> v4 migration preserving all 12 prior achievements & daily missions!
          ProgressionBlobV3 oldB;
          if (p.getBytes("blob", &oldB, sizeof(oldB)) == sizeof(oldB)) {
            if (oldB.version == 3 && oldB.checksum == computeStructChecksum(oldB)) {
              out.version         = SCHEMA_VERSION;
              out.unlockedMask    = oldB.unlockedMask;
              out.gamesCompleted  = oldB.gamesCompleted;
              out.gamesWon        = oldB.gamesWon;
              out.focusCompleted  = oldB.focusCompleted;
              out.nightOwlDays    = oldB.nightOwlDays;
              out.lastNightDayKey = oldB.lastNightDayKey;
              out.featuresMask    = oldB.featuresMask;
              out.dailyToolsMask  = oldB.dailyToolsMask;
              out.explorerMask    = oldB.explorerMask;
              out.dailyGamesMask  = oldB.dailyGamesMask;
              out.missionDayKey   = oldB.missionDayKey;
              for (uint8_t i = 0; i < 12; i++) out.unlockDay[i] = oldB.unlockDay[i];
              for (uint8_t i = 0; i < DAILY_MISSION_SLOTS; i++) out.missions[i] = oldB.missions[i];
              out.checksum = computeBlobChecksum(out);
              valid        = true;
              migrated     = true;
            }
          }
        } else if (sz == sizeof(ProgressionBlobV2)) {
          // Lossless v2 -> v3 migration preserving all 10 Phase 3+4 achievements & daily missions!
          ProgressionBlobV2 oldB;
          if (p.getBytes("blob", &oldB, sizeof(oldB)) == sizeof(oldB)) {
            if (oldB.version == 2 && oldB.checksum == computeStructChecksum(oldB)) {
              out.version         = SCHEMA_VERSION;
              out.unlockedMask    = oldB.unlockedMask;
              out.gamesCompleted  = oldB.gamesCompleted;
              out.gamesWon        = oldB.gamesWon;
              out.focusCompleted  = oldB.focusCompleted;
              out.nightOwlDays    = oldB.nightOwlDays;
              out.lastNightDayKey = oldB.lastNightDayKey;
              out.featuresMask    = oldB.featuresMask;
              out.dailyToolsMask  = oldB.dailyToolsMask;
              out.explorerMask    = oldB.explorerMask;
              out.dailyGamesMask  = oldB.dailyGamesMask;
              out.missionDayKey   = oldB.missionDayKey;
              for (uint8_t i = 0; i < 10; i++) out.unlockDay[i] = oldB.unlockDay[i];
              for (uint8_t i = 0; i < DAILY_MISSION_SLOTS; i++) out.missions[i] = oldB.missions[i];
              out.checksum = computeBlobChecksum(out);
              valid        = true;
              migrated     = true;
            }
          }
        } else if (sz == sizeof(ProgressionBlobV1)) {
          // Lossless v1 -> v2 migration preserving all Phase 3 achievements & missions!
          ProgressionBlobV1 oldB;
          if (p.getBytes("blob", &oldB, sizeof(oldB)) == sizeof(oldB)) {
            if (oldB.version == 1 && oldB.checksum == computeStructChecksum(oldB)) {
              out.version         = SCHEMA_VERSION;
              out.unlockedMask    = (uint16_t)oldB.unlockedMask;
              out.gamesCompleted  = oldB.gamesCompleted;
              out.gamesWon        = oldB.gamesWon;
              out.focusCompleted  = oldB.focusCompleted;
              out.nightOwlDays    = oldB.nightOwlDays;
              out.lastNightDayKey = oldB.lastNightDayKey;
              out.featuresMask    = oldB.featuresMask;
              out.dailyToolsMask  = oldB.dailyToolsMask;
              out.explorerMask    = oldB.explorerMask;
              out.dailyGamesMask  = oldB.dailyGamesMask;
              out.missionDayKey   = oldB.missionDayKey;
              for (uint8_t i = 0; i < 8; i++) out.unlockDay[i] = oldB.unlockDay[i];
              for (uint8_t i = 0; i < DAILY_MISSION_SLOTS; i++) out.missions[i] = oldB.missions[i];
              out.checksum = computeBlobChecksum(out);
              valid        = true;
              migrated     = true;
            }
          }
        }
      }
      p.end();
    }

    lastCommitted_ = out;
    pending_       = out;
    dirty_         = migrated;
    urgent_        = false;
    if (migrated) lastChangeMs_ = millis();
    return valid;
  }

  void markChanged(const ProgressionBlob& next, uint32_t nowMs, bool urgent = false) {
    pending_          = next;
    pending_.version  = SCHEMA_VERSION;
    pending_.checksum = computeBlobChecksum(pending_);

    if (memcmp(&pending_, &lastCommitted_, sizeof(ProgressionBlob)) == 0) {
      dirty_  = false;
      urgent_ = false;
      return;
    }
    dirty_        = true;
    if (urgent) urgent_ = true;
    lastChangeMs_ = nowMs;
  }

  // Safe non-rendering rate-limited commit tick (call strictly outside 60 FPS render!)
  bool service(uint32_t nowMs) {
    if (!dirty_) return false;
    uint32_t waitMs = urgent_ ? URGENT_DEBOUNCE_MS : ROUTINE_DEBOUNCE_MS;
    if (lastWriteMs_ != 0 && (uint32_t)(nowMs - lastWriteMs_) < waitMs) {
      return false;
    }
    if (lastWriteMs_ == 0 && (uint32_t)(nowMs - lastChangeMs_) < waitMs) {
      return false;
    }
    return commitInternal(nowMs);
  }

  // Safe explicit flush (before critical battery shutdown or CLI save; skips if clean)
  bool flushIfDirty(uint32_t nowMs) {
    if (!dirty_) return false;
    return commitInternal(nowMs);
  }

  bool     isDirty()    const { return dirty_; }
  uint32_t writeCount() const { return writeCount_; }

private:
  bool commitInternal(uint32_t nowMs) {
    if (memcmp(&pending_, &lastCommitted_, sizeof(ProgressionBlob)) == 0) {
      dirty_  = false;
      urgent_ = false;
      return false;
    }

    Preferences p;
    if (!p.begin(NVS_NAMESPACE, false)) {
      Serial.println(F("[PROG-NVS] Failed to open namespace 'prog_v1'"));
      return false;
    }
    size_t wrote = p.putBytes("blob", &pending_, sizeof(pending_));
    p.end();

    if (wrote != sizeof(pending_)) {
      Serial.println(F("[PROG-NVS] Write size mismatch"));
      return false;
    }

    lastCommitted_ = pending_;
    dirty_         = false;
    urgent_        = false;
    lastWriteMs_   = nowMs;
    writeCount_++;

    Serial.printf("[PROG-NVS] Committed ach=%u/%u msn=%u/3 day=%lu (writes=%lu)\n",
                  (unsigned)popcount32(lastCommitted_.unlockedMask), (unsigned)ACH_COUNT,
                  (unsigned)countDone(lastCommitted_),
                  (unsigned long)lastCommitted_.missionDayKey,
                  (unsigned long)writeCount_);
    return true;
  }

  static uint8_t countDone(const ProgressionBlob& b) {
    uint8_t c = 0;
    for (uint8_t i = 0; i < DAILY_MISSION_SLOTS; i++) {
      if (b.missions[i].completed) c++;
    }
    return c;
  }

  ProgressionBlob lastCommitted_;
  ProgressionBlob pending_;
  bool            dirty_        = false;
  bool            urgent_       = false;
  uint32_t        lastChangeMs_ = 0;
  uint32_t        lastWriteMs_  = 0;
  uint32_t        writeCount_   = 0;
};

} // namespace ProgressionMod
