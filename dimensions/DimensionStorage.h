#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include "DimensionTypes.h"

// ============================================================================
// dimensions/DimensionStorage.h
// Isolated, Versioned, Migration-Safe NVS Persistence for Secret Dimensions.
//
// Guarantees:
//   - Dedicated NVS namespace "dim_v1" (NEVER touches "world_v1", "evo_core",
//     "pers_cfg", "prog_v1", "cust_v1", "boss_v1", "arc_v1", "leg_v1",
//     "ghost_v1", "time_v1", "wifi_cfg", "mini_agent", or "diag_v1"!).
//   - Debounced writes (5000ms normal / 1500ms urgent) strictly outside 60 FPS render.
//   - Lossless V0 -> V1 migration & safe recovery on invalid/corrupted blobs.
// ============================================================================

namespace DimensionMod {

class DimensionStorage {
public:
  static constexpr const char* NVS_NAMESPACE      = "dim_v1";
  static constexpr const char* NVS_KEY            = "dim_blob";
  static constexpr uint32_t    NORMAL_DEBOUNCE_MS = 5000UL;
  static constexpr uint32_t    URGENT_DEBOUNCE_MS = 1500UL;

  bool load(DimensionBlob& out, bool* migratedOut = nullptr) {
    if (migratedOut) *migratedOut = false;
    out = DimensionBlob{};
    out.checksum = computeDimensionChecksum(out);

    Preferences p;
    if (!p.begin(NVS_NAMESPACE, true)) {
      committed_ = out;
      pending_   = out;
      return false;
    }

    size_t len = p.getBytesLength(NVS_KEY);
    bool ok = false;

    if (len == sizeof(DimensionBlob)) {
      DimensionBlob raw{};
      if (p.getBytes(NVS_KEY, &raw, sizeof(DimensionBlob)) == sizeof(DimensionBlob)) {
        if (validateAndRecoverDimensionBlob(raw)) {
          out = raw;
          ok  = true;
        } else {
          Serial.println(F("[DIM-NVS] Corrupted v1 blob — recovered safely"));
        }
      }
    } else if (len == sizeof(DimensionBlobV0)) {
      DimensionBlobV0 oldV0{};
      if (p.getBytes(NVS_KEY, &oldV0, sizeof(DimensionBlobV0)) == sizeof(DimensionBlobV0)) {
        if (migrateDimensionV0ToV1(oldV0, out)) {
          ok = true;
          if (migratedOut) *migratedOut = true;
          Serial.printf("[DIM-NVS] Migrated v0 -> v1 (disc=0x%X comp=0x%X)\n",
                        (unsigned)out.discoveredMask, (unsigned)out.completedMask);
        } else {
          Serial.println(F("[DIM-NVS] Corrupted v0 blob — recovered to clean v1"));
        }
      }
    } else if (len > 0) {
      Serial.printf("[DIM-NVS] Unexpected blob size=%u — recovered safely\n", (unsigned)len);
    }

    p.end();
    committed_ = out;
    pending_   = out;
    dirty_     = (migratedOut && *migratedOut);
    if (dirty_) dirtySinceMs_ = millis();
    return ok;
  }

  void markChanged(const DimensionBlob& data, uint32_t nowMs, bool urgent = false) {
    DimensionBlob copy = data;
    copy.magic    = DIM_MAGIC_V1;
    copy.version  = DIM_VERSION;
    copy.checksum = computeDimensionChecksum(copy);
    if (memcmp(&copy, &committed_, sizeof(DimensionBlob)) == 0) {
      dirty_ = false;
      return;
    }
    pending_ = copy;
    if (!dirty_) {
      dirty_        = true;
      dirtySinceMs_ = nowMs;
    }
    if (urgent) urgent_ = true;
  }

  bool service(uint32_t nowMs) {
    if (!dirty_) return false;
    uint32_t waitMs = urgent_ ? URGENT_DEBOUNCE_MS : NORMAL_DEBOUNCE_MS;
    if ((uint32_t)(nowMs - dirtySinceMs_) < waitMs) return false;
    return flushNow();
  }

  bool flushIfDirty(uint32_t nowMs) {
    (void)nowMs;
    if (!dirty_) return false;
    return flushNow();
  }

  bool     isDirty() const    { return dirty_; }
  uint32_t writeCount() const { return writeCount_; }

private:
  bool flushNow() {
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, false)) {
      Serial.println(F("[DIM-NVS] Failed to open namespace 'dim_v1'"));
      return false;
    }
    pending_.checksum = computeDimensionChecksum(pending_);
    size_t w = p.putBytes(NVS_KEY, &pending_, sizeof(DimensionBlob));
    p.end();
    if (w == sizeof(DimensionBlob)) {
      committed_ = pending_;
      dirty_     = false;
      urgent_    = false;
      writeCount_++;
      return true;
    }
    Serial.println(F("[DIM-NVS] Write failed"));
    return false;
  }

  DimensionBlob committed_;
  DimensionBlob pending_;
  bool          dirty_        = false;
  bool          urgent_       = false;
  uint32_t      dirtySinceMs_ = 0;
  uint32_t      writeCount_   = 0;
};

} // namespace DimensionMod
