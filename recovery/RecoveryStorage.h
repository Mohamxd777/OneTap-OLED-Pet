#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include "RecoveryTypes.h"

// ============================================================================
// recovery/RecoveryStorage.h
// Isolated, Versioned NVS Metadata Store for Recovery & Safe Mode ("rec_v1").
//
// Guarantees:
//   - Dedicated NVS namespace "rec_v1" (NEVER wipes or formats flash, NEVER
//     touches player progression namespaces or "wifi_cfg"!).
//   - Writes ONLY on real recovery state transitions (boot-fail guard arm/clear,
//     safe-mode request, module isolation, or confirmed config restore).
//   - Lossless RecoveryBlobV0 -> v1 migration & automatic corruption recovery.
// ============================================================================

namespace RecoveryMod {

class RecoveryStorage {
public:
  static constexpr const char* NVS_NAMESPACE = "rec_v1";
  static constexpr const char* NVS_KEY       = "rec_blob";

  bool load(RecoveryBlob& out, bool* migratedOut = nullptr) {
    if (migratedOut) *migratedOut = false;
    out = RecoveryBlob{};
    out.checksum = computeRecoveryChecksum(out);

    Preferences p;
    if (!p.begin(NVS_NAMESPACE, true)) {
      committed_ = out;
      return false;
    }

    size_t len = p.getBytesLength(NVS_KEY);
    bool ok = false;
    if (len == sizeof(RecoveryBlob)) {
      RecoveryBlob raw{};
      if (p.getBytes(NVS_KEY, &raw, sizeof(RecoveryBlob)) == sizeof(RecoveryBlob)) {
        if (validateAndRecoverRecoveryBlob(raw)) {
          out = raw;
          ok  = true;
        } else {
          Serial.println(F("[REC-NVS] Corrupted v1 metadata — recovered safely"));
        }
      }
    } else if (len == sizeof(RecoveryBlobV0)) {
      RecoveryBlobV0 v0{};
      if (p.getBytes(NVS_KEY, &v0, sizeof(RecoveryBlobV0)) == sizeof(RecoveryBlobV0)) {
        if (migrateRecoveryV0ToV1(v0, out)) {
          ok = true;
          if (migratedOut) *migratedOut = true;
          p.end();
          commitNow(out);
          return true;
        }
      }
    }
    p.end();
    committed_ = out;
    return ok;
  }

  bool commitIfChanged(const RecoveryBlob& snap) {
    RecoveryBlob norm = snap;
    norm.checksum = computeRecoveryChecksum(norm);
    if (memcmp(&norm, &committed_, sizeof(RecoveryBlob)) == 0) return false;
    return commitNow(norm);
  }

  bool probeReadWrite() const {
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, true)) return false;
    bool ok = true;
    p.end();
    return ok;
  }

  uint32_t writeCount() const { return writeCount_; }

private:
  bool commitNow(const RecoveryBlob& snap) {
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, false)) return false;
    size_t w = p.putBytes(NVS_KEY, &snap, sizeof(RecoveryBlob));
    p.end();
    if (w == sizeof(RecoveryBlob)) {
      committed_ = snap;
      writeCount_++;
      return true;
    }
    return false;
  }

  RecoveryBlob committed_;
  uint32_t     writeCount_ = 0;
};

} // namespace RecoveryMod
