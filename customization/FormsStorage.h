#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include "FormsTypes.h"

// ============================================================================
// customization/FormsStorage.h
// Isolated, Versioned NVS Persistence for Alternate Forms ("form_v1").
//
// Guarantees:
//   - Dedicated NVS namespace "form_v1" (NEVER touches "cust_v1", "evo_core",
//     "pers_cfg", "prog_v1", "leg_v1", "world_v1", "dim_v1", "time_v1", etc.!).
//   - Debounced writes (5000 ms) strictly outside 60 FPS render paths.
//   - Lossless FormBlobV0 -> FormBlob v1 migration & corruption recovery.
// ============================================================================

namespace CustomMod {

class FormsStorage {
public:
  static constexpr const char* NVS_NAMESPACE     = "form_v1";
  static constexpr const char* NVS_KEY           = "frm_blob";
  static constexpr uint32_t    WRITE_DEBOUNCE_MS = 5000UL;

  bool load(FormBlob& out, bool* migratedOut = nullptr) {
    if (migratedOut) *migratedOut = false;
    out = FormBlob{};
    out.checksum = computeFormChecksum(out);

    Preferences p;
    if (!p.begin(NVS_NAMESPACE, true)) {
      committed_ = out;
      pending_   = out;
      return false;
    }

    size_t len = p.getBytesLength(NVS_KEY);
    bool ok = false;
    if (len == sizeof(FormBlob)) {
      FormBlob raw{};
      if (p.getBytes(NVS_KEY, &raw, sizeof(FormBlob)) == sizeof(FormBlob)) {
        if (validateAndRecoverFormBlob(raw)) {
          out = raw;
          ok  = true;
        } else {
          Serial.println(F("[FORM-NVS] Corrupted v1 blob — recovered to Classic Form"));
        }
      }
    } else if (len == sizeof(FormBlobV0)) {
      FormBlobV0 v0{};
      if (p.getBytes(NVS_KEY, &v0, sizeof(FormBlobV0)) == sizeof(FormBlobV0)) {
        if (migrateFormV0ToV1(v0, out)) {
          ok = true;
          if (migratedOut) *migratedOut = true;
          Serial.printf("[FORM-NVS] Migrated v0 -> v1 (active=%s)\n", formName((AlternateFormId)out.activeForm));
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

  void markChanged(const FormBlob& next, uint32_t nowMs) {
    FormBlob copy = next;
    copy.magic    = FORM_MAGIC_V1;
    copy.version  = FORM_VERSION;
    copy.checksum = computeFormChecksum(copy);
    if (memcmp(&copy, &committed_, sizeof(FormBlob)) == 0) {
      dirty_ = false;
      return;
    }
    pending_ = copy;
    if (!dirty_) {
      dirty_        = true;
      dirtySinceMs_ = nowMs;
    }
  }

  bool service(uint32_t nowMs) {
    if (!dirty_) return false;
    if ((uint32_t)(nowMs - dirtySinceMs_) < WRITE_DEBOUNCE_MS) return false;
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
      Serial.println(F("[FORM-NVS] Failed to open namespace 'form_v1'"));
      return false;
    }
    pending_.checksum = computeFormChecksum(pending_);
    size_t w = p.putBytes(NVS_KEY, &pending_, sizeof(FormBlob));
    p.end();
    if (w == sizeof(FormBlob)) {
      committed_ = pending_;
      dirty_     = false;
      writeCount_++;
      return true;
    }
    return false;
  }

  FormBlob committed_;
  FormBlob pending_;
  bool     dirty_        = false;
  uint32_t dirtySinceMs_ = 0;
  uint32_t writeCount_   = 0;
};

} // namespace CustomMod
