#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include <string.h>
#include "CustomizationTypes.h"

// ============================================================================
// customization/CustomizationStorage.h
// Isolated NVS persistence for DeskBuddy Customization & Identity Studio (v2).
//
// Design Guarantees:
//   - Dedicated isolated NVS namespace ("cust_v1"); NEVER touches or
//     overwrites other modules' namespaces.
//   - Lossless v1 -> v2 migration preserves all Phase 4..10 customizations!
//   - Fixed-size checksummed blob with dirty flag + 5000 ms write debounce.
//   - Skips writes when unchanged (`memcmp` guard).
//   - NEVER called inside render() or 60 FPS drawing loops.
// ============================================================================

namespace CustomMod {

class CustomizationStorage {
public:
  static constexpr const char* NVS_NAMESPACE     = "cust_v1";
  static constexpr uint8_t     SCHEMA_VERSION    = 2;
  static constexpr uint32_t    WRITE_DEBOUNCE_MS = 5000UL;

  bool load(CustomizationBlob& out) {
    out = CustomizationBlob{};
    out.version = SCHEMA_VERSION;

    bool ok = false;
    bool migratedFromV1 = false;
    Preferences p;
    if (p.begin(NVS_NAMESPACE, true)) {
      if (p.isKey("blob")) {
        size_t len = p.getBytesLength("blob");
        if (len == sizeof(CustomizationBlob)) {
          CustomizationBlob tmp;
          if (p.getBytes("blob", &tmp, sizeof(tmp)) == sizeof(tmp) &&
              tmp.version == SCHEMA_VERSION &&
              tmp.checksum == computeCustomChecksum(tmp)) {
            out = tmp;
            ok  = true;
          }
        } else if (len == sizeof(CustomizationBlobV1)) {
          CustomizationBlobV1 v1{};
          if (p.getBytes("blob", &v1, sizeof(v1)) == sizeof(v1) &&
              v1.version == 1 &&
              v1.checksum == computeCustomStructChecksum(v1)) {
            migrateCustomV1ToV2(v1, out);
            ok = true;
            migratedFromV1 = true;
          }
        }
      }
      p.end();
    }

    // Clamp loaded enum fields strictly into valid ranges
    if (out.eyeStyle >= EYE_STYLE_COUNT)     out.eyeStyle = EYE_CLASSIC;
    if (out.accessory >= ACC_COUNT)          out.accessory = ACC_NONE;
    if (out.theme >= THEME_COUNT)            out.theme = THEME_CLASSIC;
    if (out.idleCategory >= IDLE_CAT_COUNT)  out.idleCategory = IDLE_ALL;
    if (out.animFreq >= FREQ_COUNT)          out.animFreq = FREQ_NORMAL;
    if (out.presetId > PRESET_CUSTOM)        out.presetId = PRESET_CUSTOM;
    if (out.preferredExpr >= EXPR_COUNT)     out.preferredExpr = EXPR_CURIOUS;
    if (out.greetingStyle >= GREET_COUNT)    out.greetingStyle = GREET_WARM;
    if (out.reactionIntensity >= REACT_COUNT) out.reactionIntensity = REACT_BALANCED;
    if (out.ambientEffect >= FX_COUNT)       out.ambientEffect = FX_NONE;
    if (out.favoriteIdle >= FAV_IDLE_COUNT)  out.favoriteIdle = FAV_IDLE_AUTO;
    out.animalsEnabled      = out.animalsEnabled ? 1 : 0;
    out.secretEventsEnabled = out.secretEventsEnabled ? 1 : 0;
    out.checksum            = computeCustomChecksum(out);

    lastCommitted_ = out;
    pending_       = out;
    dirty_         = false;

    if (migratedFromV1) {
      Serial.printf("[CUST-NVS] Migrated v1->v2 losslessly (thm=%s acc=%s eye=%s)\n",
                    themeName((ThemeId)out.theme), accessoryName((AccessoryId)out.accessory),
                    eyeStyleName((EyeStyle)out.eyeStyle));
      // Commit upgraded v2 blob safely outside render loop!
      lastCommitted_.checksum ^= 1UL;
      dirty_ = true;
      commitInternal(millis());
    }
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

    Serial.printf("[CUST-NVS] Committed v2 pre=%s expr=%s thm=%s acc=%s eye=%s fx=%s grt=%s (writes=%lu)\n",
                  identityPresetName(lastCommitted_.presetId),
                  expressionName((ExpressionId)lastCommitted_.preferredExpr),
                  themeName((ThemeId)lastCommitted_.theme),
                  accessoryName((AccessoryId)lastCommitted_.accessory),
                  eyeStyleName((EyeStyle)lastCommitted_.eyeStyle),
                  ambientEffectName((AmbientEffectId)lastCommitted_.ambientEffect),
                  greetingStyleName((GreetingStyle)lastCommitted_.greetingStyle),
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
