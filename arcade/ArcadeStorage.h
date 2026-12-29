#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include <string.h>
#include "ArcadeTypes.h"

// ============================================================================
// arcade/ArcadeStorage.h
// Isolated, debounced NVS persistence for Arcade Championship, Modified Records
// & Secret Developer Room ("arc_v1").
// NEVER touches normal game high scores ("mini_agent" hs0..hs10) or any prior
// namespace ("wifi_cfg", "evo_core", "pers_cfg", "prog_v1", "cust_v1", "boss_v1", "world_v1").
// ============================================================================

namespace ArcadeMod {

class ArcadeStorage {
public:
  static constexpr const char* NVS_NAMESPACE       = "arc_v1";
  static constexpr uint8_t     SCHEMA_VERSION      = 1;
  static constexpr uint32_t    ROUTINE_DEBOUNCE_MS = 4500UL;
  static constexpr uint32_t    URGENT_DEBOUNCE_MS  = 1500UL;

  bool load(ArcadeBlob& out) {
    memset(&out, 0, sizeof(out));
    out.version     = SCHEMA_VERSION;
    out.selectedMod = (uint8_t)MOD_NONE;
    out.checksum    = computeArcadeChecksum(out);

    bool valid = false;
    Preferences p;
    if (p.begin(NVS_NAMESPACE, true)) {
      if (p.isKey("blob") && p.getBytesLength("blob") == sizeof(ArcadeBlob)) {
        ArcadeBlob tmp;
        if (p.getBytes("blob", &tmp, sizeof(tmp)) == sizeof(tmp)) {
          if (tmp.version == SCHEMA_VERSION &&
              tmp.checksum == computeArcadeChecksum(tmp) &&
              isValidModifier(tmp.selectedMod)) {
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

  void markChanged(const ArcadeBlob& next, uint32_t nowMs, bool urgent = false) {
    pending_          = next;
    pending_.version  = SCHEMA_VERSION;
    pending_.checksum = computeArcadeChecksum(pending_);

    if (memcmp(&pending_, &lastCommitted_, sizeof(ArcadeBlob)) == 0) {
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
    if (memcmp(&pending_, &lastCommitted_, sizeof(ArcadeBlob)) == 0) {
      dirty_  = false;
      urgent_ = false;
      return false;
    }

    Preferences p;
    if (!p.begin(NVS_NAMESPACE, false)) {
      Serial.println(F("[ARC-NVS] Failed to open namespace 'arc_v1'"));
      return false;
    }
    size_t wrote = p.putBytes("blob", &pending_, sizeof(pending_));
    p.end();

    if (wrote != sizeof(pending_)) {
      Serial.println(F("[ARC-NVS] Write size mismatch"));
      return false;
    }

    lastCommitted_ = pending_;
    dirty_         = false;
    urgent_        = false;
    lastWriteMs_   = nowMs;
    writeCount_++;
    Serial.printf("[ARC-NVS] Committed 3R=%u 5R=%u cups=%u sec=%d (writes=%lu)\n",
                  (unsigned)lastCommitted_.bestScore3R,
                  (unsigned)lastCommitted_.bestScore5R,
                  (unsigned)lastCommitted_.cupsCompleted,
                  lastCommitted_.secretUnlocked ? 1 : 0,
                  (unsigned long)writeCount_);
    return true;
  }

  ArcadeBlob lastCommitted_;
  ArcadeBlob pending_;
  bool       dirty_        = false;
  bool       urgent_       = false;
  uint32_t   lastChangeMs_ = 0;
  uint32_t   lastWriteMs_  = 0;
  uint32_t   writeCount_   = 0;
};

} // namespace ArcadeMod
