#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include "EvolutionTypes.h"

// ============================================================================
// evolution/EvolutionStorage.h
// Isolated NVS persistence for DeskBuddy v1.0 Phase 1 Evolution Core.
//
// Design Guarantees:
//   - Dedicated isolated NVS namespace ("evo_core"); NEVER touches or
//     overwrites existing v0.9 namespaces ("mini_agent", "wifi_cfg").
//   - Dirty flag + time-based write rate-limiting/debounce (5000 ms).
//   - Skips NVS writes completely when data has not changed.
//   - Must ONLY be committed from non-rendering service() / flushIfDirty().
// ============================================================================

namespace EvolutionMod {

class EvolutionStorage {
public:
  static constexpr const char* NVS_NAMESPACE    = "evo_core";
  static constexpr uint8_t     SCHEMA_VERSION   = 1;
  static constexpr uint32_t    WRITE_DEBOUNCE_MS = 5000UL;

  struct PersistedData {
    uint32_t totalXp = 0;
    uint16_t level   = 1;
    uint8_t  stage   = (uint8_t)EVO_BABY;

    bool operator==(const PersistedData& o) const {
      return totalXp == o.totalXp && level == o.level && stage == o.stage;
    }
    bool operator!=(const PersistedData& o) const { return !(*this == o); }
  };

  bool load(PersistedData& out) {
    out = PersistedData{};
    Preferences p;
    if (p.begin(NVS_NAMESPACE, true)) {
      uint8_t ver = p.getUChar("ver", 0);
      if (ver == SCHEMA_VERSION) {
        out.totalXp = p.getUInt("xp", 0);
        out.level   = p.getUShort("lvl", 1);
        out.stage   = p.getUChar("stg", (uint8_t)EVO_BABY);
      }
      p.end();
    }
    lastCommitted_ = out;
    pending_       = out;
    dirty_         = false;
    hasLoaded_     = true;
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

  // Explicit flush (e.g., before critical battery shutdown or CLI save; skips if clean)
  bool flushIfDirty(uint32_t nowMs) {
    if (!dirty_) return false;
    return commitInternal(nowMs);
  }

  bool     isDirty()    const { return dirty_; }
  uint32_t writeCount() const { return writeCount_; }

private:
  bool commitInternal(uint32_t nowMs) {
    if (pending_ == lastCommitted_) {
      dirty_ = false;
      return false;
    }

    Preferences p;
    if (!p.begin(NVS_NAMESPACE, false)) {
      Serial.println(F("[EVO-NVS] Failed to open namespace 'evo_core'"));
      return false;
    }

    p.putUChar("ver", SCHEMA_VERSION);
    p.putUInt("xp",   pending_.totalXp);
    p.putUShort("lvl",pending_.level);
    p.putUChar("stg", pending_.stage);
    p.end();

    lastCommitted_ = pending_;
    dirty_         = false;
    lastWriteMs_   = nowMs;
    writeCount_++;

    Serial.printf("[EVO-NVS] Committed xp=%lu lvl=%u stage=%s (writes=%lu)\n",
                  (unsigned long)lastCommitted_.totalXp,
                  (unsigned)lastCommitted_.level,
                  stageName((EvolutionStage)lastCommitted_.stage),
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
