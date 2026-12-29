#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include <string.h>
#include "BossTypes.h"

// ============================================================================
// boss/BossStorage.h
// Isolated, debounced NVS persistence for DeskBuddy Phase 6 Boss Battles.
//
// Guarantees:
//   - Dedicated isolated namespace "boss_v1" (never touches existing v0.9 or
//     Phase 1-5 namespaces: mini_agent, wifi_cfg, evo_core, pers_cfg, prog_v1, cust_v1).
//   - Dirty flag + time-based write debounce (4000ms routine, 1200ms victory).
//   - NEVER writes inside 60 FPS render/battle loops; committed strictly from service().
// ============================================================================

namespace BossMod {

class BossStorage {
public:
  static constexpr const char* NVS_NAMESPACE       = "boss_v1";
  static constexpr uint8_t     SCHEMA_VERSION      = 1;
  static constexpr uint32_t    ROUTINE_DEBOUNCE_MS = 4000UL;
  static constexpr uint32_t    URGENT_DEBOUNCE_MS  = 1200UL;

  bool load(BossBlob& out) {
    memset(&out, 0, sizeof(out));
    out.version = SCHEMA_VERSION;

    bool valid = false;
    Preferences p;
    if (p.begin(NVS_NAMESPACE, true)) {
      if (p.isKey("blob") && p.getBytesLength("blob") == sizeof(BossBlob)) {
        BossBlob tmp;
        if (p.getBytes("blob", &tmp, sizeof(tmp)) == sizeof(tmp)) {
          if (tmp.version == SCHEMA_VERSION && tmp.checksum == computeBossChecksum(tmp)) {
            out   = tmp;
            valid = true;
          }
        }
      }
      p.end();
    }

    lastCommitted_ = out;
    pending_       = out;
    dirty_         = false;
    urgent_        = false;
    return valid;
  }

  void markChanged(const BossBlob& next, uint32_t nowMs, bool urgent = false) {
    pending_          = next;
    pending_.version  = SCHEMA_VERSION;
    pending_.checksum = computeBossChecksum(pending_);

    if (memcmp(&pending_, &lastCommitted_, sizeof(BossBlob)) == 0) {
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
  bool commitInternal(uint32_t nowMs) {
    if (memcmp(&pending_, &lastCommitted_, sizeof(BossBlob)) == 0) {
      dirty_  = false;
      urgent_ = false;
      return false;
    }

    Preferences p;
    if (!p.begin(NVS_NAMESPACE, false)) {
      Serial.println(F("[BOSS-NVS] Failed to open namespace 'boss_v1'"));
      return false;
    }
    size_t wrote = p.putBytes("blob", &pending_, sizeof(pending_));
    p.end();

    if (wrote != sizeof(pending_)) {
      Serial.println(F("[BOSS-NVS] Write size mismatch"));
      return false;
    }

    lastCommitted_ = pending_;
    dirty_         = false;
    urgent_        = false;
    lastWriteMs_   = nowMs;
    writeCount_++;
    Serial.printf("[BOSS-NVS] Committed cleared=%u/3 wins=%u attempts=%u combo=%u (writes=%lu)\n",
                  (unsigned)countClearedBits(lastCommitted_.defeatedMask),
                  (unsigned)lastCommitted_.totalWins,
                  (unsigned)lastCommitted_.totalAttempts,
                  (unsigned)lastCommitted_.bestCombo,
                  (unsigned long)writeCount_);
    return true;
  }

  BossBlob lastCommitted_;
  BossBlob pending_;
  bool     dirty_        = false;
  bool     urgent_       = false;
  uint32_t lastChangeMs_ = 0;
  uint32_t lastWriteMs_  = 0;
  uint32_t writeCount_   = 0;
};

} // namespace BossMod
