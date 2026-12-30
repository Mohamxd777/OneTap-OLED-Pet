#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include <string.h>
#include "LegacyTypes.h"

// ============================================================================
// legacy/LegacyStorage.h
// Isolated NVS persistence for DeskBuddy Living Legacy + Phase 8 Resonance.
//
// Safe v1 -> v2 Migration Guarantees:
//   - Dedicated isolated NVS namespace ("leg_v1"); NEVER modifies or clears
//     "prog_v1", "evo_core", "pers_cfg", "boss_v1", "world_v1", "arc_v1", etc.
//   - Losslessly migrates Phase 5 LegacyBlobV1 -> Phase 8 LegacyBlob (v2)
//     while preserving all Bond levels, points, 14 exhibits, dates & rewards!
//   - Versioned fixed-size atomic blob with FNV-1a checksum validation.
//   - Dirty flag + rate-limited debounce (5000 ms routine / 1500 ms urgent).
//   - Zero NVS writes inside 60 FPS render loops; skips unchanged writes.
// ============================================================================

namespace LegacyMod {

class LegacyStorage {
public:
  static constexpr const char* NVS_NAMESPACE       = "leg_v1";
  static constexpr uint8_t     SCHEMA_VERSION      = 2;
  static constexpr uint32_t    ROUTINE_DEBOUNCE_MS = 5000UL;
  static constexpr uint32_t    URGENT_DEBOUNCE_MS  = 1500UL;

  bool load(LegacyBlob& out) {
    memset(&out, 0, sizeof(out));
    out.version   = SCHEMA_VERSION;
    out.storyMask = 0x01; // Chapter 1 always accessible

    bool valid = false;
    bool migrated = false;
    Preferences p;
    if (p.begin(NVS_NAMESPACE, true)) {
      if (p.isKey("blob")) {
        size_t sz = p.getBytesLength("blob");
        if (sz == sizeof(LegacyBlob)) {
          LegacyBlob tmp;
          if (p.getBytes("blob", &tmp, sizeof(tmp)) == sizeof(tmp) &&
              tmp.version == SCHEMA_VERSION &&
              tmp.checksum == computeLegacyChecksum(tmp)) {
            out   = tmp;
            valid = true;
          }
        } else if (sz == sizeof(LegacyBlobV1)) {
          LegacyBlobV1 v1;
          if (p.getBytes("blob", &v1, sizeof(v1)) == sizeof(v1) &&
              v1.version == 1 &&
              v1.checksum == computeLegacyStructChecksum(v1)) {
            migrateLegacyV1ToV2(v1, out);
            valid    = true;
            migrated = true;
          }
        }
      }
      p.end();
    }

    lastCommitted_ = out;
    pending_       = out;
    dirty_         = (!valid) || migrated;
    urgent_        = migrated;
    if (dirty_) lastChangeMs_ = millis();
    if (migrated) {
      Serial.printf("[LEG-NVS] Lossless v1->v2 migration staged (bond=%s(%u) exh=%u)\n",
                    bondLevelName((BondLevel)out.bondLevel),
                    (unsigned)out.bondPoints,
                    (unsigned)popcount16(out.exhibitMask));
    }
    return valid;
  }

  void markChanged(const LegacyBlob& next, uint32_t nowMs, bool urgent = false) {
    pending_          = next;
    pending_.version  = SCHEMA_VERSION;
    pending_.checksum = computeLegacyChecksum(pending_);

    if (memcmp(&pending_, &lastCommitted_, sizeof(LegacyBlob)) == 0 && !dirty_) {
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
    if (memcmp(&pending_, &lastCommitted_, sizeof(LegacyBlob)) == 0 && !dirty_) {
      urgent_ = false;
      return false;
    }

    Preferences p;
    if (!p.begin(NVS_NAMESPACE, false)) {
      Serial.println(F("[LEG-NVS] Failed to open namespace 'leg_v1'"));
      return false;
    }
    size_t wrote = p.putBytes("blob", &pending_, sizeof(pending_));
    p.end();

    if (wrote != sizeof(pending_)) {
      Serial.println(F("[LEG-NVS] Write size mismatch"));
      return false;
    }

    lastCommitted_ = pending_;
    dirty_         = false;
    urgent_        = false;
    lastWriteMs_   = nowMs;
    writeCount_++;

    Serial.printf("[LEG-NVS] Committed bond=%s(%u) res=%s(%u/16) syn=%u/4 exh=%u/%u story=%u/%u (writes=%lu)\n",
                  bondLevelName((BondLevel)lastCommitted_.bondLevel),
                  (unsigned)lastCommitted_.bondPoints,
                  resonanceName((ResonanceRank)lastCommitted_.resonanceRank),
                  (unsigned)popcount16(lastCommitted_.resonanceSourceMask),
                  (unsigned)popcount16(lastCommitted_.synergyMask),
                  (unsigned)popcount16(lastCommitted_.exhibitMask), (unsigned)EXH_COUNT,
                  (unsigned)popcount16(lastCommitted_.storyMask), (unsigned)STORY_CHAPTER_COUNT,
                  (unsigned long)writeCount_);
    return true;
  }

  LegacyBlob lastCommitted_;
  LegacyBlob pending_;
  bool       dirty_        = false;
  bool       urgent_       = false;
  uint32_t   lastChangeMs_ = 0;
  uint32_t   lastWriteMs_  = 0;
  uint32_t   writeCount_   = 0;
};

} // namespace LegacyMod
