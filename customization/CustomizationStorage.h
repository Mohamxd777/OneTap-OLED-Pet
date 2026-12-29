#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include <string.h>
#include "CustomizationTypes.h"

// ============================================================================
// customization/CustomizationStorage.h
// Isolated NVS persistence for DeskBuddy v1.0 Phase 4 Customization.
//
// Design Guarantees:
//   - Dedicated isolated NVS namespace ("cust_v1"); NEVER touches or
//     overwrites "mini_agent", "wifi_cfg", "evo_core", "pers_cfg", or "prog_v1".
//   - Fixed-size checksummed blob with dirty flag + 5000 ms write debounce.
//   - Skips writes when unchanged (`memcmp` guard).
//   - NEVER called inside render() or 60 FPS drawing loops.
// ============================================================================

namespace CustomMod {

class CustomizationStorage {
public:
  static constexpr const char* NVS_NAMESPACE     = "cust_v1";
  static constexpr uint8_t     SCHEMA_VERSION    = 1;
  static constexpr uint32_t    WRITE_DEBOUNCE_MS = 5000UL;

  bool load(CustomizationBlob& out) {
    out = CustomizationBlob{};
    out.version = SCHEMA_VERSION;

    bool ok = false;
    Preferences p;
    if (p.begin(NVS_NAMESPACE, true)) {
      if (p.isKey("blob") && p.getBytesLength("blob") == sizeof(CustomizationBlob)) {
        CustomizationBlob tmp;
        if (p.getBytes("blob", &tmp, sizeof(tmp)) == sizeof(tmp)) {
          if (tmp.version == SCHEMA_VERSION && tmp.checksum == computeCustomChecksum(tmp)) {
            out = tmp;
            ok  = true;
          }
        }
      }
      p.end();
    }

    // Clamp loaded enum fields strictly into valid ranges
    if (out.eyeStyle >= EYE_STYLE_COUNT) out.eyeStyle = EYE_CLASSIC;
    if (out.accessory >= ACC_COUNT)      out.accessory = ACC_NONE;
    if (out.theme >= THEME_COUNT)        out.theme = THEME_CLASSIC;
    if (out.idleCategory >= IDLE_CAT_COUNT) out.idleCategory = IDLE_ALL;
    if (out.animFreq >= FREQ_COUNT)      out.animFreq = FREQ_NORMAL;
    out.animalsEnabled      = out.animalsEnabled ? 1 : 0;
    out.secretEventsEnabled = out.secretEventsEnabled ? 1 : 0;
    out.checksum            = computeCustomChecksum(out);

    lastCommitted_ = out;
    pending_       = out;
    dirty_         = false;
    return ok;
  }

  void markChanged(const CustomizationBlob& next, uint32_t nowMs) {
    pending_          = next;
    pending_.version  = SCHEMA_VERSION;
    pending_.checksum = computeCustomChecksum(pending_);

    if (memcmp(&pending_, &lastCommitted_, sizeof(CustomizationBlob)) == 0) {
      dirty_ = false;
      return;
    }
    dirty_        = true;
    lastChangeMs_ = nowMs;
  }

  // Safe non-rendering rate-limited commit tick (call strictly outside 60 FPS render!)
  bool service(uint32_t nowMs) {
    if (!dirty_) return false;
    if (lastWriteMs_ != 0 && (uint32_t)(nowMs - lastWriteMs_) < WRITE_DEBOUNCE_MS) {
      return false;
    }
    if (lastWriteMs_ == 0 && (uint32_t)(nowMs - lastChangeMs_) < WRITE_DEBOUNCE_MS) {
      return false;
    }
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
    if (memcmp(&pending_, &lastCommitted_, sizeof(CustomizationBlob)) == 0) {
      dirty_ = false;
      return false;
    }

    Preferences p;
    if (!p.begin(NVS_NAMESPACE, false)) {
      Serial.println(F("[CUST-NVS] Failed to open namespace 'cust_v1'"));
      return false;
    }
    size_t wrote = p.putBytes("blob", &pending_, sizeof(pending_));
    p.end();
    if (wrote != sizeof(pending_)) return false;

    lastCommitted_ = pending_;
    dirty_         = false;
    lastWriteMs_   = nowMs;
    writeCount_++;

    Serial.printf("[CUST-NVS] Committed thm=%s acc=%s eye=%s ani=%u sec=%u frq=%s (writes=%lu)\n",
                  themeName((ThemeId)lastCommitted_.theme),
                  accessoryName((AccessoryId)lastCommitted_.accessory),
                  eyeStyleName((EyeStyle)lastCommitted_.eyeStyle),
                  (unsigned)lastCommitted_.animalsEnabled,
                  (unsigned)lastCommitted_.secretEventsEnabled,
                  animFreqName((AnimFreq)lastCommitted_.animFreq),
                  (unsigned long)writeCount_);
    return true;
  }

  CustomizationBlob lastCommitted_;
  CustomizationBlob pending_;
  bool              dirty_        = false;
  uint32_t          lastChangeMs_ = 0;
  uint32_t          lastWriteMs_  = 0;
  uint32_t          writeCount_   = 0;
};

} // namespace CustomMod
