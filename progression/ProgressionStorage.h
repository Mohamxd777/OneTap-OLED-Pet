#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include <string.h>
#include "ProgressionTypes.h"

// ============================================================================
// progression/ProgressionStorage.h
// Isolated NVS persistence for DeskBuddy Achievement Mastery (v5) & Missions.
//
// Design Guarantees:
//   - Dedicated isolated NVS namespace ("prog_v1"); NEVER touches or overwrites
//     "mini_agent", "wifi_cfg", "evo_core", "pers_cfg", "boss_v1", "world_v1", "arc_v1".
//   - Lossless migration chain: v1 / v2 / v3 / v4 -> v5 preserving ALL unlocked
//     achievements, unlock dates, counters, and daily missions with ZERO duplicate XP!
//   - Fixed-size atomic blob storage with FNV-1a checksum validation.
//   - Dirty flag + time-based write rate-limiting/debounce (5000 ms routine,
//     1500 ms for important tier-unlock/mission completions).
//   - Committed strictly from non-rendering service() / flushIfDirty().
// ============================================================================

namespace ProgressionMod {

class ProgressionStorage {
public:
  static constexpr const char* NVS_NAMESPACE       = "prog_v1";
  static constexpr uint8_t     SCHEMA_VERSION      = 5;
  static constexpr uint32_t    ROUTINE_DEBOUNCE_MS = 5000UL;
  static constexpr uint32_t    URGENT_DEBOUNCE_MS  = 1500UL;

  bool load(ProgressionBlob& out, bool* migratedOut = nullptr) {
    memset(&out, 0, sizeof(out));
    out.version         = SCHEMA_VERSION;
    out.highestEvoLevel = 1;

    bool valid    = false;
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
        } else if (sz == sizeof(ProgressionBlobV4)) {
          ProgressionBlobV4 oldB;
          if (p.getBytes("blob", &oldB, sizeof(oldB)) == sizeof(oldB) &&
              oldB.version == 4 && oldB.checksum == computeStructChecksum(oldB)) {
            migrateCommonToV5(out, oldB.unlockedMask, oldB.gamesCompleted, oldB.gamesWon,
                              oldB.focusCompleted, oldB.nightOwlDays, oldB.lastNightDayKey,
                              oldB.featuresMask, oldB.dailyToolsMask, oldB.explorerMask,
                              oldB.dailyGamesMask, oldB.missionDayKey, oldB.unlockDay,
                              ACH_COUNT, oldB.missions);
            valid = true; migrated = true;
          }
        } else if (sz == sizeof(ProgressionBlobV3)) {
          ProgressionBlobV3 oldB;
          if (p.getBytes("blob", &oldB, sizeof(oldB)) == sizeof(oldB) &&
              oldB.version == 3 && oldB.checksum == computeStructChecksum(oldB)) {
            migrateCommonToV5(out, oldB.unlockedMask, oldB.gamesCompleted, oldB.gamesWon,
                              oldB.focusCompleted, oldB.nightOwlDays, oldB.lastNightDayKey,
                              oldB.featuresMask, oldB.dailyToolsMask, oldB.explorerMask,
                              oldB.dailyGamesMask, oldB.missionDayKey, oldB.unlockDay,
                              12, oldB.missions);
            valid = true; migrated = true;
          }
        } else if (sz == sizeof(ProgressionBlobV2)) {
          ProgressionBlobV2 oldB;
          if (p.getBytes("blob", &oldB, sizeof(oldB)) == sizeof(oldB) &&
              oldB.version == 2 && oldB.checksum == computeStructChecksum(oldB)) {
            migrateCommonToV5(out, oldB.unlockedMask, oldB.gamesCompleted, oldB.gamesWon,
                              oldB.focusCompleted, oldB.nightOwlDays, oldB.lastNightDayKey,
                              oldB.featuresMask, oldB.dailyToolsMask, oldB.explorerMask,
                              oldB.dailyGamesMask, oldB.missionDayKey, oldB.unlockDay,
                              10, oldB.missions);
            valid = true; migrated = true;
          }
        } else if (sz == sizeof(ProgressionBlobV1)) {
          ProgressionBlobV1 oldB;
          if (p.getBytes("blob", &oldB, sizeof(oldB)) == sizeof(oldB) &&
              oldB.version == 1 && oldB.checksum == computeStructChecksum(oldB)) {
            migrateCommonToV5(out, (uint16_t)oldB.unlockedMask, oldB.gamesCompleted, oldB.gamesWon,
                              oldB.focusCompleted, oldB.nightOwlDays, oldB.lastNightDayKey,
                              oldB.featuresMask, oldB.dailyToolsMask, oldB.explorerMask,
                              oldB.dailyGamesMask, oldB.missionDayKey, oldB.unlockDay,
                              8, oldB.missions);
            valid = true; migrated = true;
          }
        }
      }
      p.end();
    }

    lastCommitted_ = out;
    pending_       = out;
    dirty_         = migrated;
    urgent_        = migrated;
    if (migrated) {
      lastChangeMs_ = millis();
      Serial.printf("[PROG-NVS] Lossless migration -> v5 complete (preserved ach=%u/%u)\n",
                    (unsigned)popcount32(out.unlockedMask), (unsigned)ACH_COUNT);
    }
    if (migratedOut) *migratedOut = migrated;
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

  bool service(uint32_t nowMs) {
    if (!dirty_) return false;
    uint32_t waitMs = urgent_ ? URGENT_DEBOUNCE_MS : ROUTINE_DEBOUNCE_MS;
    if (lastWriteMs_ != 0 && (uint32_t)(nowMs - lastWriteMs_) < waitMs) return false;
    if (lastWriteMs_ == 0 && (uint32_t)(nowMs - lastChangeMs_) < waitMs) return false;
    return commitInternal(nowMs);
  }

  bool flushIfDirty(uint32_t nowMs) {
    if (!dirty_) return false;
    return commitInternal(nowMs);
  }

  bool     isDirty()    const { return dirty_; }
  uint32_t writeCount() const { return writeCount_; }

private:
  static void migrateCommonToV5(ProgressionBlob& out, uint16_t unlockedMask,
                                uint16_t gamesCompleted, uint16_t gamesWon,
                                uint16_t focusCompleted, uint8_t nightOwlDays,
                                uint32_t lastNightDayKey, uint16_t featuresMask,
                                uint16_t dailyToolsMask, uint32_t explorerMask,
                                uint32_t dailyGamesMask, uint32_t missionDayKey,
                                const uint32_t* unlockDays, uint8_t unlockDayCount,
                                const ActiveMission* missions) {
    out.version         = SCHEMA_VERSION;
    out.unlockedMask    = unlockedMask;
    out.gamesCompleted  = gamesCompleted;
    out.gamesWon        = gamesWon;
    out.focusCompleted  = focusCompleted;
    out.nightOwlDays    = nightOwlDays;
    out.lastNightDayKey = lastNightDayKey;
    out.featuresMask    = featuresMask;
    out.dailyToolsMask  = dailyToolsMask;
    out.explorerMask    = explorerMask;
    out.dailyGamesMask  = dailyGamesMask;
    out.missionDayKey   = missionDayKey;
    out.highestEvoLevel = 1;
    for (uint8_t i = 0; i < unlockDayCount && i < ACH_COUNT; i++) out.unlockDay[i] = unlockDays[i];
    for (uint8_t i = 0; i < DAILY_MISSION_SLOTS; i++) out.missions[i] = missions[i];

    // Preserve every previously unlocked achievement as Bronze UNLOCKED + CLAIMED (0x11)
    // so migration NEVER loses progress and NEVER awards duplicate Bronze XP!
    for (uint8_t i = 0; i < ACH_COUNT; i++) {
      if ((unlockedMask & (1U << i)) != 0) {
        out.tierMask[i] = 0x11; // bit 0 = Bronze unlocked, bit 4 = Bronze reward already claimed
      }
    }

    // Seed conservative baseline counters for unlocked achievements that lacked v4 counters
    if (unlockedMask & (1U << ACH_PERFECT_REFLEX)) out.perfectReflexCount = 1;
    if (unlockedMask & (1U << ACH_WINTER_FRIEND))  out.winterVisits       = 1;
    if (unlockedMask & (1U << ACH_SECRET_SPOTTER)) out.secretsWitnessed   = 1;
    if (unlockedMask & (1U << ACH_BOSS_SLAYER))    out.bossWins           = 1;
    if (unlockedMask & (1U << ACH_DESK_LEGEND)) {
      out.bossUniqueMask = 0x07;
      if (out.bossWins < 3) out.bossWins = 3;
    }
    if (unlockedMask & (1U << ACH_CUP_CHAMPION))   out.cupsCompleted      = 1;
    if (unlockedMask & (1U << ACH_SECRET_FOUND))   out.vaultMilestones    = 1;
    if (unlockedMask & (1U << ACH_EVOLUTION))      out.highestEvoLevel    = 4;

    out.checksum = computeBlobChecksum(out);
  }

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

    Serial.printf("[PROG-NVS] Committed v5 ach=%u/%u tiers=%u/%u msn=%u/3 day=%lu (writes=%lu)\n",
                  (unsigned)popcount32(lastCommitted_.unlockedMask), (unsigned)ACH_COUNT,
                  (unsigned)countAllTiers(lastCommitted_), (unsigned)TOTAL_MASTERY_TIERS,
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

  static uint8_t countAllTiers(const ProgressionBlob& b) {
    uint8_t c = 0;
    for (uint8_t i = 0; i < ACH_COUNT; i++) {
      c += popcount32(b.tierMask[i] & 0x0FU);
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
