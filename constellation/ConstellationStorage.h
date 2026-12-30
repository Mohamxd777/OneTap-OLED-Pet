#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include "ConstellationTypes.h"

// ============================================================================
// constellation/ConstellationStorage.h
// Isolated, Versioned, Migration-Safe NVS Persistence for Constellation.
//
// Guarantees:
//   - Dedicated NVS namespace "cst_v1" (NEVER touches "evo_core", "prog_v1",
//     "leg_v1", "world_v1", "dim_v1", "time_v1", "form_v1", "cnt_v1", etc.!).
//   - Debounced writes (5000ms normal / 1500ms urgent) strictly outside render().
//   - Lossless ConstellationBlobV0 -> v1 migration & corruption recovery.
// ============================================================================

namespace ConstellationMod {

class ConstellationStorage {
public:
  static constexpr const char* NVS_NAMESPACE      = "cst_v1";
  static constexpr const char* NVS_KEY            = "cst_blob";
  static constexpr uint32_t    NORMAL_DEBOUNCE_MS = 5000UL;
  static constexpr uint32_t    URGENT_DEBOUNCE_MS = 1500UL;

  bool load(ConstellationBlob& out, bool* migratedOut = nullptr) {
    if (migratedOut) *migratedOut = false;
    out = ConstellationBlob{};
    out.checksum = computeConstellationChecksum(out);

    Preferences p;
    if (!p.begin(NVS_NAMESPACE, true)) {
      committed_ = out;
      pending_   = out;
      return false;
    }

    size_t len = p.getBytesLength(NVS_KEY);
    bool ok = false;
    if (len == sizeof(ConstellationBlob)) {
      ConstellationBlob raw{};
      if (p.getBytes(NVS_KEY, &raw, sizeof(ConstellationBlob)) == sizeof(ConstellationBlob)) {
        if (validateAndRecoverConstellationBlob(raw)) {
          out = raw;
          ok  = true;
        } else {
          Serial.println(F("[CONST-NVS] Corrupted v1 blob — recovered safely"));
        }
      }
    } else if (len == sizeof(ConstellationBlobV0)) {
      ConstellationBlobV0 v0{};
      if (p.getBytes(NVS_KEY, &v0, sizeof(ConstellationBlobV0)) == sizeof(ConstellationBlobV0)) {
        if (migrateConstellationV0ToV1(v0, out)) {
          ok = true;
          if (migratedOut) *migratedOut = true;
          Serial.printf("[CONST-NVS] Migrated v0 -> v1 (stars=%u/12)\n",
                        (unsigned)popcount16Cst(out.unlockedMask));
        }
      }
    }
    p.end();

    committed_ = out;
    pending_   = out;
    dirty_     = (migratedOut && *migratedOut);
    if (dirty_) dirtySinceMs_ = millis();
    return ok;
  }

  void markChanged(const ConstellationBlob& data, uint32_t nowMs, bool urgent = false) {
    ConstellationBlob copy = data;
    copy.magic    = CONST_MAGIC_V1;
    copy.version  = CONST_VERSION;
    copy.checksum = computeConstellationChecksum(copy);
    if (memcmp(&copy, &committed_, sizeof(ConstellationBlob)) == 0) {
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
      Serial.println(F("[CONST-NVS] Failed to open namespace 'cst_v1'"));
      return false;
    }
    pending_.checksum = computeConstellationChecksum(pending_);
    size_t w = p.putBytes(NVS_KEY, &pending_, sizeof(ConstellationBlob));
    p.end();
    if (w == sizeof(ConstellationBlob)) {
      committed_ = pending_;
      dirty_     = false;
      urgent_    = false;
      writeCount_++;
      return true;
    }
    return false;
  }

  ConstellationBlob committed_;
  ConstellationBlob pending_;
  bool              dirty_        = false;
  bool              urgent_       = false;
  uint32_t          dirtySinceMs_ = 0;
  uint32_t          writeCount_   = 0;
};

} // namespace ConstellationMod
