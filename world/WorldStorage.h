#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include <string.h>
#include "WorldTypes.h"

// ============================================================================
// world/WorldStorage.h
// Isolated, debounced NVS persistence for DeskBuddy's Living World ("world_v1").
//
// Safe v1 -> v2 Migration Guarantees:
//   - Isolated namespace "world_v1" (never touches unrelated NVS namespaces!).
//   - Losslessly migrates Phase 1 WorldBlobV1 -> Phase 10 WorldBlob (v2),
//     preserving currentArea, visitedMask, discoveryMask, visits & interactions!
//   - Temporary active world events are NEVER persisted so expired events
//     cannot corrupt permanent progression or be farmed on reboot.
//   - NEVER writes inside 60 FPS render loops; committed strictly via service().
// ============================================================================

namespace WorldMod {

class WorldStorage {
public:
  static constexpr const char* NVS_NAMESPACE       = "world_v1";
  static constexpr uint8_t     SCHEMA_VERSION      = 2;
  static constexpr uint32_t    ROUTINE_DEBOUNCE_MS = 5000UL;
  static constexpr uint32_t    URGENT_DEBOUNCE_MS  = 1500UL;

  bool load(WorldBlob& out) {
    memset(&out, 0, sizeof(out));
    out.version     = SCHEMA_VERSION;
    out.currentArea = (uint8_t)AREA_COZY_MEADOW;
    out.visitedMask = 0;
    out.checksum    = computeWorldChecksum(out);

    bool valid = false;
    bool migrated = false;
    Preferences p;
    if (p.begin(NVS_NAMESPACE, true)) {
      if (p.isKey("blob")) {
        size_t sz = p.getBytesLength("blob");
        if (sz == sizeof(WorldBlob)) {
          WorldBlob tmp;
          if (p.getBytes("blob", &tmp, sizeof(tmp)) == sizeof(tmp) &&
              tmp.version == SCHEMA_VERSION &&
              tmp.checksum == computeWorldChecksum(tmp) &&
              isValidAreaId(tmp.currentArea)) {
            out   = tmp;
            valid = true;
          }
        } else if (sz == sizeof(WorldBlobV1)) {
          WorldBlobV1 v1;
          if (p.getBytes("blob", &v1, sizeof(v1)) == sizeof(v1) &&
              v1.version == 1 &&
              v1.checksum == computeWorldStructChecksum(v1)) {
            migrateWorldV1ToV2(v1, out);
            valid    = true;
            migrated = true;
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
      Serial.printf("[WORLD-NVS] Lossless v1->v2 migration staged (visited=%u/5 secrets=%u/5)\n",
                    (unsigned)countAreaBits(out.visitedMask),
                    (unsigned)countAreaBits(out.discoveryMask));
    }
    return valid;
  }

  void markChanged(const WorldBlob& next, uint32_t nowMs, bool urgent = false) {
    pending_          = next;
    pending_.version  = SCHEMA_VERSION;
    pending_.checksum = computeWorldChecksum(pending_);

    if (memcmp(&pending_, &lastCommitted_, sizeof(WorldBlob)) == 0 && !dirty_) {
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
    if (memcmp(&pending_, &lastCommitted_, sizeof(WorldBlob)) == 0 && !dirty_) {
      urgent_ = false;
      return false;
    }

    Preferences p;
    if (!p.begin(NVS_NAMESPACE, false)) {
      Serial.println(F("[WORLD-NVS] Failed to open namespace 'world_v1'"));
      return false;
    }
    size_t wrote = p.putBytes("blob", &pending_, sizeof(pending_));
    p.end();

    if (wrote != sizeof(pending_)) {
      Serial.println(F("[WORLD-NVS] Write size mismatch"));
      return false;
    }

    lastCommitted_ = pending_;
    dirty_         = false;
    urgent_        = false;
    lastWriteMs_   = nowMs;
    writeCount_++;
    Serial.printf("[WORLD-NVS] Committed area=%u visited=%u/5 secrets=%u/5 evts=%u/%u (writes=%lu)\n",
                  (unsigned)lastCommitted_.currentArea,
                  (unsigned)countAreaBits(lastCommitted_.visitedMask),
                  (unsigned)countAreaBits(lastCommitted_.discoveryMask),
                  (unsigned)popcount16W(lastCommitted_.eventDiscoveredMask), (unsigned)WEVT_COUNT,
                  (unsigned long)writeCount_);
    return true;
  }

  WorldBlob lastCommitted_;
  WorldBlob pending_;
  bool      dirty_        = false;
  bool      urgent_       = false;
  uint32_t  lastChangeMs_ = 0;
  uint32_t  lastWriteMs_  = 0;
  uint32_t  writeCount_   = 0;
};

} // namespace WorldMod
