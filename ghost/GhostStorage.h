#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include <string.h>
#include "GhostTypes.h"

// ============================================================================
// ghost/GhostStorage.h
// Isolated NVS persistence for DeskBuddy Phase 6 Personal Ghost Rival.
//
// Guarantees:
//   - Dedicated isolated NVS namespace ("ghost_v1"); NEVER modifies or clears
//     normal high scores ("mini_agent"), modified records ("arc_v1"), or any
//     other subsystem namespace.
//   - Versioned fixed-size atomic blob with FNV-1a checksum validation.
//   - Dirty flag + rate-limited debounce (5000 ms routine / 1500 ms urgent).
//   - Zero NVS writes inside 60 FPS render loops; skips unchanged writes.
// ============================================================================

namespace GhostMod {

class GhostStorage {
public:
  static constexpr const char* NVS_NAMESPACE       = "ghost_v1";
  static constexpr uint8_t     SCHEMA_VERSION      = 1;
  static constexpr uint32_t    ROUTINE_DEBOUNCE_MS = 5000UL;
  static constexpr uint32_t    URGENT_DEBOUNCE_MS  = 1500UL;

  bool load(GhostBlob& out) {
    memset(&out, 0, sizeof(out));
    out.version  = SCHEMA_VERSION;
    out.lastSlot = 0xFF;

    bool valid = false;
    Preferences p;
    if (p.begin(NVS_NAMESPACE, true)) {
      if (p.isKey("blob") && p.getBytesLength("blob") == sizeof(GhostBlob)) {
        GhostBlob tmp;
        if (p.getBytes("blob", &tmp, sizeof(tmp)) == sizeof(tmp) &&
            tmp.version == SCHEMA_VERSION &&
            tmp.checksum == computeGhostChecksum(tmp)) {
          out   = tmp;
          valid = true;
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

  void markChanged(const GhostBlob& next, uint32_t nowMs, bool urgent = false) {
    pending_          = next;
    pending_.version  = SCHEMA_VERSION;
    pending_.checksum = computeGhostChecksum(pending_);

    if (memcmp(&pending_, &lastCommitted_, sizeof(GhostBlob)) == 0) {
      dirty_  = false;
      urgent_ = false;
      return;
    }
    dirty_ = true;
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
    if (memcmp(&pending_, &lastCommitted_, sizeof(GhostBlob)) == 0) {
      dirty_  = false;
      urgent_ = false;
      return false;
    }
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, false)) {
      Serial.println(F("[GHOST-NVS] Failed to open namespace 'ghost_v1'"));
      return false;
    }
    size_t wrote = p.putBytes("blob", &pending_, sizeof(pending_));
    p.end();
    if (wrote != sizeof(pending_)) {
      Serial.println(F("[GHOST-NVS] Write size mismatch"));
      return false;
    }
    lastCommitted_ = pending_;
    dirty_         = false;
    urgent_        = false;
    lastWriteMs_   = nowMs;
    writeCount_++;
    Serial.printf("[GHOST-NVS] Committed runs=%u wins=%u streak=%u (writes=%lu)\n",
                  (unsigned)lastCommitted_.totalGhostRuns,
                  (unsigned)lastCommitted_.totalGhostWins,
                  (unsigned)lastCommitted_.bestStreak,
                  (unsigned long)writeCount_);
    return true;
  }

  GhostBlob lastCommitted_;
  GhostBlob pending_;
  bool      dirty_        = false;
  bool      urgent_       = false;
  uint32_t  lastChangeMs_ = 0;
  uint32_t  lastWriteMs_  = 0;
  uint32_t  writeCount_   = 0;
};

} // namespace GhostMod
