#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include "ContractTypes.h"

// ============================================================================
// contracts/ContractStorage.h
// Isolated, Versioned, Migration-Safe NVS Persistence for Arcade Contracts.
//
// Guarantees:
//   - Dedicated NVS namespace "cnt_v1" (NEVER touches "arc_v1", "boss_v1",
//     "prog_v1", "evo_core", "time_v1", "dim_v1", "form_v1", "cust_v1", etc.!).
//   - Debounced writes (5000ms normal / 1500ms urgent) strictly outside render().
//   - Lossless ContractBlobV0 -> ContractBlob v1 migration & corruption recovery.
// ============================================================================

namespace ContractMod {

class ContractStorage {
public:
  static constexpr const char* NVS_NAMESPACE      = "cnt_v1";
  static constexpr const char* NVS_KEY            = "cnt_blob";
  static constexpr uint32_t    NORMAL_DEBOUNCE_MS = 5000UL;
  static constexpr uint32_t    URGENT_DEBOUNCE_MS = 1500UL;

  bool load(ContractBlob& out, bool* migratedOut = nullptr) {
    if (migratedOut) *migratedOut = false;
    out = ContractBlob{};
    out.checksum = computeContractChecksum(out);

    Preferences p;
    if (!p.begin(NVS_NAMESPACE, true)) {
      committed_ = out;
      pending_   = out;
      return false;
    }

    size_t len = p.getBytesLength(NVS_KEY);
    bool ok = false;
    if (len == sizeof(ContractBlob)) {
      ContractBlob raw{};
      if (p.getBytes(NVS_KEY, &raw, sizeof(ContractBlob)) == sizeof(ContractBlob)) {
        if (validateAndRecoverContractBlob(raw)) {
          out = raw;
          ok  = true;
        } else {
          Serial.println(F("[CNT-NVS] Corrupted v1 blob — recovered safely"));
        }
      }
    } else if (len == sizeof(ContractBlobV0)) {
      ContractBlobV0 v0{};
      if (p.getBytes(NVS_KEY, &v0, sizeof(ContractBlobV0)) == sizeof(ContractBlobV0)) {
        if (migrateContractV0ToV1(v0, out)) {
          ok = true;
          if (migratedOut) *migratedOut = true;
          Serial.printf("[CNT-NVS] Migrated v0 -> v1 (total=%lu)\n", (unsigned long)out.totalCompleted);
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

  void markChanged(const ContractBlob& data, uint32_t nowMs, bool urgent = false) {
    ContractBlob copy = data;
    copy.magic    = CONTRACT_MAGIC_V1;
    copy.version  = CONTRACT_VERSION;
    copy.checksum = computeContractChecksum(copy);
    if (memcmp(&copy, &committed_, sizeof(ContractBlob)) == 0) {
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
      Serial.println(F("[CNT-NVS] Failed to open namespace 'cnt_v1'"));
      return false;
    }
    pending_.checksum = computeContractChecksum(pending_);
    size_t w = p.putBytes(NVS_KEY, &pending_, sizeof(ContractBlob));
    p.end();
    if (w == sizeof(ContractBlob)) {
      committed_ = pending_;
      dirty_     = false;
      urgent_    = false;
      writeCount_++;
      return true;
    }
    return false;
  }

  ContractBlob committed_;
  ContractBlob pending_;
  bool         dirty_        = false;
  bool         urgent_       = false;
  uint32_t     dirtySinceMs_ = 0;
  uint32_t     writeCount_   = 0;
};

} // namespace ContractMod
