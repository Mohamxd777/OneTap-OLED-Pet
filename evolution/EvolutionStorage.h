#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include <string.h>
#include "EvolutionTypes.h"

// ============================================================================
// evolution/EvolutionStorage.h
// Isolated NVS persistence for DeskBuddy Evolution Core + Phase 8 Ascension.
//
// Safe v1 -> v2 Migration Guarantees:
//   - Dedicated isolated NVS namespace ("evo_core"); NEVER touches unrelated
//     namespaces ("mini_agent", "wifi_cfg", "prog_v1", "leg_v1", etc.).
//   - Version 1 keys ("xp", "lvl", "stg") are preserved 100% losslessly when
//     migrating to Version 2 (adding "asc", "path", "amask", "arwd", "pseen",
//     "asw", "aday0..4").
//   - Dirty flag + time-based write rate-limiting/debounce (5000 ms).
//   - Skips NVS writes completely when data has not changed.
//   - Must ONLY be committed from non-rendering service() / flushIfDirty().
// ============================================================================

namespace EvolutionMod {

class EvolutionStorage {
public:
  static constexpr const char* NVS_NAMESPACE     = "evo_core";
  static constexpr uint8_t     SCHEMA_VERSION    = 2;
  static constexpr uint32_t    WRITE_DEBOUNCE_MS = 5000UL;

  struct PersistedData {
    uint32_t totalXp          = 0;
    uint16_t level            = 1;
    uint8_t  stage            = (uint8_t)EVO_BABY;
    uint8_t  ascension        = (uint8_t)ASC_NONE;
    uint8_t  path             = (uint8_t)PATH_NONE;
    uint8_t  ascRewardMask    = 0; // Bit (1..5) = Ascension rank XP claimed exact-once
    uint8_t  pathsVisitedMask = 0; // Bit (1..4) = Evolution paths tried
    uint16_t ascMilestoneMask = 0; // Bits 0..9  = 10 Ascension milestones completed
    uint16_t pathSwitches     = 0; // Clamped switch history counter
    uint32_t ascDay[5]        = {0, 0, 0, 0, 0}; // Real YYYYMMDD unlock dates (0 if offline)

    bool operator==(const PersistedData& o) const {
      return totalXp == o.totalXp && level == o.level && stage == o.stage &&
             ascension == o.ascension && path == o.path &&
             ascRewardMask == o.ascRewardMask &&
             pathsVisitedMask == o.pathsVisitedMask &&
             ascMilestoneMask == o.ascMilestoneMask &&
             pathSwitches == o.pathSwitches &&
             memcmp(ascDay, o.ascDay, sizeof(ascDay)) == 0;
    }
    bool operator!=(const PersistedData& o) const { return !(*this == o); }
  };

  bool load(PersistedData& out) {
    out = PersistedData{};
    bool migratedFromV1 = false;
    Preferences p;
    if (p.begin(NVS_NAMESPACE, true)) {
      uint8_t ver = p.getUChar("ver", 0);
      if (ver == 1 || ver == SCHEMA_VERSION) {
        out.totalXp = p.getUInt("xp", 0);
        out.level   = p.getUShort("lvl", 1);
        out.stage   = p.getUChar("stg", (uint8_t)EVO_BABY);
      }
      if (ver == 1) {
        migratedFromV1 = true;
      } else if (ver == SCHEMA_VERSION) {
        out.ascension        = min<uint8_t>(p.getUChar("asc", 0), (uint8_t)ASC_ETERNAL);
        out.path             = min<uint8_t>(p.getUChar("path", 0), (uint8_t)(PATH_COUNT - 1));
        out.ascRewardMask    = p.getUChar("arwd", 0);
        out.pathsVisitedMask = p.getUChar("pseen", 0);
        out.ascMilestoneMask = p.getUShort("amask", 0);
        out.pathSwitches     = p.getUShort("asw", 0);
        for (uint8_t i = 0; i < 5; i++) {
          char k[8]; snprintf(k, sizeof(k), "aday%u", (unsigned)i);
          out.ascDay[i] = p.getUInt(k, 0);
        }
      }
      p.end();
    }
    lastCommitted_ = out;
    pending_       = out;
    dirty_         = migratedFromV1;
    if (migratedFromV1) {
      lastChangeMs_ = millis();
      Serial.printf("[EVO-NVS] Lossless v1->v2 migration staged (xp=%lu lvl=%u)\n",
                    (unsigned long)out.totalXp, (unsigned)out.level);
    }
    hasLoaded_ = true;
    return true;
  }

  // Marks pending state dirty ONLY if values genuinely differ from committed NVS
  void markChanged(const PersistedData& d, uint32_t nowMs) {
    pending_ = d;
    if (pending_ == lastCommitted_) {
      dirty_ = false;
      return;
    }
    dirty_        = true;
    lastChangeMs_ = nowMs;
  }

  // Rate-limited background service commit (call strictly outside 60 FPS render!)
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

  // Explicit flush (e.g., before critical battery shutdown, backup, or CLI save)
  bool flushIfDirty(uint32_t nowMs) {
    if (!dirty_) return false;
    return commitInternal(nowMs);
  }

  bool     isDirty()    const { return dirty_; }
  uint32_t writeCount() const { return writeCount_; }

private:
  bool commitInternal(uint32_t nowMs) {
    if (pending_ == lastCommitted_ && !dirty_) {
      return false;
    }

    Preferences p;
    if (!p.begin(NVS_NAMESPACE, false)) {
      Serial.println(F("[EVO-NVS] Failed to open namespace 'evo_core'"));
      return false;
    }

    p.putUChar("ver",    SCHEMA_VERSION);
    p.putUInt("xp",      pending_.totalXp);
    p.putUShort("lvl",   pending_.level);
    p.putUChar("stg",    pending_.stage);
    p.putUChar("asc",    pending_.ascension);
    p.putUChar("path",   pending_.path);
    p.putUChar("arwd",   pending_.ascRewardMask);
    p.putUChar("pseen",  pending_.pathsVisitedMask);
    p.putUShort("amask", pending_.ascMilestoneMask);
    p.putUShort("asw",   pending_.pathSwitches);
    for (uint8_t i = 0; i < 5; i++) {
      char k[8]; snprintf(k, sizeof(k), "aday%u", (unsigned)i);
      p.putUInt(k, pending_.ascDay[i]);
    }
    p.end();

    lastCommitted_ = pending_;
    dirty_         = false;
    lastWriteMs_   = nowMs;
    writeCount_++;

    Serial.printf("[EVO-NVS] Committed xp=%lu lvl=%u stage=%s asc=%s path=%s (writes=%lu)\n",
                  (unsigned long)lastCommitted_.totalXp,
                  (unsigned)lastCommitted_.level,
                  stageName((EvolutionStage)lastCommitted_.stage),
                  ascensionName((AscensionRank)lastCommitted_.ascension),
                  pathName((EvolutionPath)lastCommitted_.path),
                  (unsigned long)writeCount_);
    return true;
  }

  PersistedData lastCommitted_;
  PersistedData pending_;
  bool          hasLoaded_    = false;
  bool          dirty_        = false;
  uint32_t      lastChangeMs_ = 0;
  uint32_t      lastWriteMs_  = 0;
  uint32_t      writeCount_   = 0;
};

} // namespace EvolutionMod
