#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>
#include "CustomizationTypes.h"
#include "CustomizationStorage.h"
#include "SecretEvents.h"
#include "../animals/PenguinWinterScene.h"
#include "../evolution/EvolutionModule.h"
#include "../personality/PersonalityModule.h"

// ============================================================================
// customization/CustomizationModule.h
// DeskBuddy v1.0 Phase 4 — Customization Preferences, Evolution Unlock Gating,
// Home Overlays (Themes + Winter Scarf/Accessories + Eye Effects) & Secrets.
// ============================================================================

namespace CustomMod {

class CustomizationModule {
public:
  void begin(EvolutionMod::EvolutionModule* evo, PersonalityMod::PersonalityModule* pers) {
    evo_  = evo;
    pers_ = pers;
    storage_.load(data_);

    // Ensure currently selected items are unlocked at current Evolution stage
    enforceUnlockConstraints();

    uint32_t seed = (uint32_t)ESP.getEfuseMac() ^ micros() ^ 0xA51C3E11UL;
    secrets_.begin(seed);

    Serial.printf("[CUST] Loaded: thm=%s acc=%s eye=%s ani=%u sec=%u cat=%s frq=%s\n",
                  themeName((ThemeId)data_.theme),
                  accessoryName((AccessoryId)data_.accessory),
                  eyeStyleName((EyeStyle)data_.eyeStyle),
                  (unsigned)data_.animalsEnabled,
                  (unsigned)data_.secretEventsEnabled,
                  idleCategoryName((IdleCategory)data_.idleCategory),
                  animFreqName((AnimFreq)data_.animFreq));
  }

  void setSecretTriggerCallback(SecretEventEngine::TriggerCb cb) {
    secrets_.setTriggerCallback(cb);
  }

  // Safe non-rendering periodic service (NVS debounce strictly outside 60 FPS render!)
  void service(uint32_t nowMs) {
    storage_.service(nowMs);
  }

  bool flushIfDirty(uint32_t nowMs) { return storage_.flushIfDirty(nowMs); }

  void updateSecrets(uint32_t nowMs, bool safeOnHome) {
    PersonalityMod::PersonalityType pt = pers_ ? pers_->active() : PersonalityMod::PERS_PLAYFUL;
    secrets_.update(nowMs, safeOnHome, data_.secretEventsEnabled != 0,
                    data_.animalsEnabled != 0, (AnimFreq)data_.animFreq, pt);
  }

  void dismissSecret(uint32_t nowMs) { secrets_.dismiss(nowMs); }
  bool isSecretActive() const { return secrets_.isActive(); }
  SecretEventId activeSecret() const { return secrets_.activeEvent(); }
  uint32_t secretCooldownRemainingMs(uint32_t nowMs) const { return secrets_.cooldownRemainingMs(nowMs); }

  bool triggerSecretTest(SecretEventId id, uint32_t nowMs, bool safeOnHome, bool bypassCooldown = false) {
    PersonalityMod::PersonalityType pt = pers_ ? pers_->active() : PersonalityMod::PERS_PLAYFUL;
    return secrets_.triggerSpecific(id, nowMs, safeOnHome, (AnimFreq)data_.animFreq, pt, bypassCooldown);
  }

  // --- Evolution Stage Unlock Checks (Read-Only; NEVER alters XP/Evolution!) ---
  EvolutionMod::EvolutionStage currentEvoStage() const {
    return evo_ ? evo_->stage() : EvolutionMod::EVO_BABY;
  }

  bool isEyeUnlocked(EyeStyle e) const {
    return (uint8_t)currentEvoStage() >= (uint8_t)requiredStageForEye(e);
  }
  bool isAccessoryUnlocked(AccessoryId a) const {
    return (uint8_t)currentEvoStage() >= (uint8_t)requiredStageForAccessory(a);
  }
  bool isThemeUnlocked(ThemeId t) const {
    return (uint8_t)currentEvoStage() >= (uint8_t)requiredStageForTheme(t);
  }

  // --- Validated Mutators (Reject out-of-range or locked items safely!) ---
  bool setEyeStyleStrict(int32_t idx, uint32_t nowMs) {
    if (idx < 0 || idx >= (int32_t)EYE_STYLE_COUNT) return false;
    if (!isEyeUnlocked((EyeStyle)idx)) return false;
    data_.eyeStyle = (uint8_t)idx;
    storage_.markChanged(data_, nowMs);
    return true;
  }

  bool setAccessoryStrict(int32_t idx, uint32_t nowMs) {
    if (idx < 0 || idx >= (int32_t)ACC_COUNT) return false;
    if (!isAccessoryUnlocked((AccessoryId)idx)) return false;
    data_.accessory = (uint8_t)idx;
    storage_.markChanged(data_, nowMs);
    return true;
  }

  bool setThemeStrict(int32_t idx, uint32_t nowMs) {
    if (idx < 0 || idx >= (int32_t)THEME_COUNT) return false;
    if (!isThemeUnlocked((ThemeId)idx)) return false;
    data_.theme = (uint8_t)idx;
    storage_.markChanged(data_, nowMs);
    return true;
  }

  bool setAnimalsEnabled(bool on, uint32_t nowMs) {
    data_.animalsEnabled = on ? 1 : 0;
    storage_.markChanged(data_, nowMs);
    return true;
  }

  bool setSecretEventsEnabled(bool on, uint32_t nowMs) {
    data_.secretEventsEnabled = on ? 1 : 0;
    if (!on) secrets_.dismiss(nowMs);
    storage_.markChanged(data_, nowMs);
    return true;
  }

  bool setIdleCategoryStrict(int32_t idx, uint32_t nowMs) {
    if (idx < 0 || idx >= (int32_t)IDLE_CAT_COUNT) return false;
    data_.idleCategory = (uint8_t)idx;
    storage_.markChanged(data_, nowMs);
    return true;
  }

  bool setAnimFreqStrict(int32_t idx, uint32_t nowMs) {
    if (idx < 0 || idx >= (int32_t)FREQ_COUNT) return false;
    data_.animFreq = (uint8_t)idx;
    storage_.markChanged(data_, nowMs);
    return true;
  }

  // Cycle helpers for OLED Customize menu (skips locked Evolution items cleanly!)
  void cycleTheme(uint32_t nowMs) {
    for (uint8_t step = 1; step <= THEME_COUNT; step++) {
      uint8_t cand = (data_.theme + step) % THEME_COUNT;
      if (isThemeUnlocked((ThemeId)cand)) { setThemeStrict(cand, nowMs); return; }
    }
  }
  void cycleAccessory(uint32_t nowMs) {
    for (uint8_t step = 1; step <= ACC_COUNT; step++) {
      uint8_t cand = (data_.accessory + step) % ACC_COUNT;
      if (isAccessoryUnlocked((AccessoryId)cand)) { setAccessoryStrict(cand, nowMs); return; }
    }
  }
  void cycleEyeStyle(uint32_t nowMs) {
    for (uint8_t step = 1; step <= EYE_STYLE_COUNT; step++) {
      uint8_t cand = (data_.eyeStyle + step) % EYE_STYLE_COUNT;
      if (isEyeUnlocked((EyeStyle)cand)) { setEyeStyleStrict(cand, nowMs); return; }
    }
  }
  void cycleIdleCategory(uint32_t nowMs) {
    setIdleCategoryStrict((data_.idleCategory + 1) % IDLE_CAT_COUNT, nowMs);
  }
  void cycleAnimFreq(uint32_t nowMs) {
    setAnimFreqStrict((data_.animFreq + 1) % FREQ_COUNT, nowMs);
  }

  // --- Read-Only Accessors ---
  EyeStyle      eyeStyle() const            { return (EyeStyle)data_.eyeStyle; }
  AccessoryId   accessory() const           { return (AccessoryId)data_.accessory; }
  ThemeId       theme() const               { return (ThemeId)data_.theme; }
  bool          animalsEnabled() const      { return data_.animalsEnabled != 0; }
  bool          secretEventsEnabled() const { return data_.secretEventsEnabled != 0; }
  IdleCategory  idleCategory() const        { return (IdleCategory)data_.idleCategory; }
  AnimFreq      animFreq() const            { return (AnimFreq)data_.animFreq; }

  CustomizationSnapshot snapshot() const {
    CustomizationSnapshot s;
    s.eyeStyle            = eyeStyle();
    s.accessory           = accessory();
    s.theme               = theme();
    s.animalsEnabled      = animalsEnabled();
    s.secretEventsEnabled = secretEventsEnabled();
    s.idleCategory        = idleCategory();
    s.animFreq            = animFreq();
    s.activeSecret        = secrets_.activeEvent();
    s.dirty               = storage_.isDirty();
    s.nvsWriteCount       = storage_.writeCount();
    return s;
  }

  // Should an idle Home cycle show an animal animation based on preferences + Personality?
  bool shouldPickAnimalIdle(uint8_t tickCounter, PersonalityMod::PersonalityType pers) const {
    if (!animalsEnabled()) return false;
    if (idleCategory() == IDLE_CLASSIC) return false;
    if (idleCategory() == IDLE_ANIMALS || idleCategory() == IDLE_WINTER) return true;

    // IDLE_ALL: frequency + personality determine how often animal scenes appear
    uint8_t mod = (animFreq() == FREQ_HIGH) ? 2 : ((animFreq() == FREQ_LOW) ? 6 : 4);
    if (pers == PersonalityMod::PERS_PLAYFUL && mod > 2) mod--;
    else if (pers == PersonalityMod::PERS_FOCUSED)       mod += 2;
    return (tickCounter % mod) == 0;
  }

  // Choose an animal scene suited to current preferences & Personality!
  AnimalMod::AnimalSceneId chooseIdleAnimalScene(uint8_t tickCounter,
                                                 PersonalityMod::PersonalityType pers) const {
    if (idleCategory() == IDLE_WINTER) {
      return ((tickCounter & 1) == 0) ? AnimalMod::ANIMAL_PENGUIN_WINTER : AnimalMod::ANIMAL_PENGUIN_NAP;
    }
    if (pers == PersonalityMod::PERS_SLEEPY) {
      return ((tickCounter & 1) == 0) ? AnimalMod::ANIMAL_PENGUIN_NAP : AnimalMod::ANIMAL_PENGUIN_WINTER;
    }
    if (pers == PersonalityMod::PERS_PLAYFUL) {
      static const AnimalMod::AnimalSceneId PLAY_ANI[] = {
        AnimalMod::ANIMAL_PENGUIN_WINTER, AnimalMod::ANIMAL_PENGUIN_DANCE,
        AnimalMod::ANIMAL_CURIOUS_CAT,    AnimalMod::ANIMAL_HAPPY_PUPPY,
        AnimalMod::ANIMAL_PENGUIN_PARADE, AnimalMod::ANIMAL_BUNNY_MEADOW
      };
      return PLAY_ANI[tickCounter % (sizeof(PLAY_ANI) / sizeof(PLAY_ANI[0]))];
    }
    if (pers == PersonalityMod::PERS_FOCUSED) {
      return ((tickCounter & 1) == 0) ? AnimalMod::ANIMAL_PENGUIN_WINTER : AnimalMod::ANIMAL_FOREST_FRIENDS;
    }
    return (AnimalMod::AnimalSceneId)(tickCounter % AnimalMod::ANIMAL_SCENE_COUNT);
  }

  // --- 60 FPS Zero-Heap Home Screen Overlays (Theme + Eye Effect + Accessory + Secrets!) ---
  void renderHomeOverlays(Adafruit_SSD1306& oled, bool isEmotionMode, uint32_t nowMs) const {
    // 1. Active Theme ambient frame (lightweight corner/sky decorations)
    drawThemeOverlay(oled, theme(), nowMs);

    // 2. Eye Style & Accessories (only on clean Emotion face so Cute Scenes stay crisp!)
    if (isEmotionMode) {
      drawEyeStyleOverlay(oled, eyeStyle(), nowMs);
      drawAccessoryOverlay(oled, accessory(), nowMs);
    }

    // 3. Active Secret Surprise Event overlay (if triggered on Home)
    secrets_.renderOverlay(oled, nowMs);
  }

  // Fixed-buffer JSON serializer for GET /api/custom (zero heap churn!)
  int formatCustomizationJson(char* buf, size_t cap) const {
    uint8_t eyeMask = 0, accMask = 0, thmMask = 0;
    for (uint8_t i = 0; i < EYE_STYLE_COUNT; i++) if (isEyeUnlocked((EyeStyle)i))       eyeMask |= (1U << i);
    for (uint8_t i = 0; i < ACC_COUNT;       i++) if (isAccessoryUnlocked((AccessoryId)i)) accMask |= (1U << i);
    for (uint8_t i = 0; i < THEME_COUNT;     i++) if (isThemeUnlocked((ThemeId)i))       thmMask |= (1U << i);

    return snprintf(buf, cap,
      "{\"eye\":%u,\"eyeName\":\"%s\",\"acc\":%u,\"accName\":\"%s\","
      "\"thm\":%u,\"thmName\":\"%s\",\"ani\":%s,\"sec\":%s,"
      "\"cat\":%u,\"catName\":\"%s\",\"frq\":%u,\"frqName\":\"%s\","
      "\"eyeMask\":%u,\"accMask\":%u,\"thmMask\":%u,"
      "\"activeSec\":\"%s\",\"evoStage\":\"%s\"}",
      (unsigned)data_.eyeStyle, eyeStyleName(eyeStyle()),
      (unsigned)data_.accessory, accessoryName(accessory()),
      (unsigned)data_.theme, themeName(theme()),
      animalsEnabled() ? "true" : "false",
      secretEventsEnabled() ? "true" : "false",
      (unsigned)data_.idleCategory, idleCategoryName(idleCategory()),
      (unsigned)data_.animFreq, animFreqName(animFreq()),
      (unsigned)eyeMask, (unsigned)accMask, (unsigned)thmMask,
      secretEventName(secrets_.activeEvent()),
      EvolutionMod::stageName(currentEvoStage())
    );
  }

private:
  void enforceUnlockConstraints() {
    if (!isEyeUnlocked((EyeStyle)data_.eyeStyle))           data_.eyeStyle = EYE_CLASSIC;
    if (!isAccessoryUnlocked((AccessoryId)data_.accessory)) data_.accessory = ACC_NONE;
    if (!isThemeUnlocked((ThemeId)data_.theme))             data_.theme = THEME_CLASSIC;
  }

  static void drawThemeOverlay(Adafruit_SSD1306& oled, ThemeId t, uint32_t nowMs) {
    if (t == THEME_WINTER_ICE) {
      // Subtle falling snowflakes & tiny top-corner icicles
      oled.drawFastVLine(2, 9, 4, SSD1306_WHITE);
      oled.drawFastVLine(5, 9, 6, SSD1306_WHITE);
      oled.drawFastVLine(125, 9, 5, SSD1306_WHITE);
      oled.drawFastVLine(122, 9, 3, SSD1306_WHITE);
      for (uint8_t i = 0; i < 8; i++) {
        int16_t sx = (int16_t)((127 - ((nowMs / (35 + i * 5) + i * 19) % 128)));
        int16_t sy = (int16_t)(10 + ((nowMs / (45 + i * 6) + i * 11) % 52));
        oled.drawPixel(sx, sy, SSD1306_WHITE);
      }
    } else if (t == THEME_FOREST) {
      // Tiny pine silhouettes in bottom corners + gentle fireflies
      oled.drawTriangle(7, 52, 2, 62, 12, 62, SSD1306_WHITE);
      oled.drawTriangle(120, 52, 115, 62, 125, 62, SSD1306_WHITE);
      if ((nowMs / 350) & 1) {
        oled.fillCircle(14 + (int16_t)(sinf(nowMs * 0.002f) * 3), 46, 1, SSD1306_WHITE);
        oled.fillCircle(112, 44 + (int16_t)(cosf(nowMs * 0.0025f) * 3), 1, SSD1306_WHITE);
      }
    } else if (t == THEME_SPACE) {
      // Twinkling corner stars + tiny orbiting crescent
      if ((nowMs / 400) & 1) {
        oled.drawPixel(6, 14, SSD1306_WHITE);
        oled.drawPixel(121, 52, SSD1306_WHITE);
      }
      oled.drawPixel(10, 55, SSD1306_WHITE);
      oled.drawPixel(118, 16, SSD1306_WHITE);
      int16_t mx = 10 + (int16_t)(cosf(nowMs * 0.0018f) * 4.0f);
      int16_t my = 20 + (int16_t)(sinf(nowMs * 0.0018f) * 4.0f);
      oled.drawCircle(mx, my, 2, SSD1306_WHITE);
    } else if (t == THEME_RETRO) {
      // Crisp arcade corner brackets
      oled.drawFastHLine(1, 10, 6, SSD1306_WHITE); oled.drawFastVLine(1, 10, 6, SSD1306_WHITE);
      oled.drawFastHLine(121, 10, 6, SSD1306_WHITE); oled.drawFastVLine(126, 10, 6, SSD1306_WHITE);
      oled.drawFastHLine(1, 62, 6, SSD1306_WHITE); oled.drawFastVLine(1, 57, 6, SSD1306_WHITE);
      oled.drawFastHLine(121, 62, 6, SSD1306_WHITE); oled.drawFastVLine(126, 57, 6, SSD1306_WHITE);
    }
  }

  static void drawEyeStyleOverlay(Adafruit_SSD1306& oled, EyeStyle e, uint32_t nowMs) {
    if (e == EYE_SPARKLE) {
      if ((nowMs / 280) & 1) {
        oled.drawFastHLine(21, 12, 5, SSD1306_WHITE); oled.drawFastVLine(23, 10, 5, SSD1306_WHITE);
        oled.drawFastHLine(102, 12, 5, SSD1306_WHITE); oled.drawFastVLine(104, 10, 5, SSD1306_WHITE);
      }
    } else if (e == EYE_COZY) {
      // Soft cozy top-lid curve hints
      oled.fillRect(16, 8, 40, 4, SSD1306_BLACK);
      oled.fillRect(72, 8, 40, 4, SSD1306_BLACK);
      oled.drawFastHLine(20, 12, 32, SSD1306_WHITE);
      oled.drawFastHLine(76, 12, 32, SSD1306_WHITE);
    } else if (e == EYE_CYBER) {
      int16_t scanY = 16 + (int16_t)((nowMs / 45) % 20);
      oled.drawFastHLine(22, scanY, 28, SSD1306_BLACK);
      oled.drawFastHLine(78, scanY, 28, SSD1306_BLACK);
    } else if (e == EYE_ROYAL) {
      int16_t sp = ((nowMs / 300) & 1) ? 3 : 2;
      oled.drawFastHLine(64 - sp, 12, sp * 2 + 1, SSD1306_WHITE);
      oled.drawFastVLine(64, 12 - sp, sp * 2 + 1, SSD1306_WHITE);
    }
  }

  static void drawAccessoryOverlay(Adafruit_SSD1306& oled, AccessoryId a, uint32_t nowMs) {
    if (a == ACC_WINTER_SCARF) {
      // Cozy winter scarf wrapped over DeskBuddy's lower face/cheeks on Home!
      AnimalMod::drawCozyWinterScarf(oled, 64, 41, 46, 22, nowMs, false);
    } else if (a == ACC_BEANIE) {
      // Warm knitted beanie rim + pom-pom at top center!
      oled.fillRect(28, 0, 72, 10, SSD1306_BLACK);
      oled.drawFastHLine(30, 9, 68, SSD1306_WHITE);
      oled.drawFastHLine(32, 7, 64, SSD1306_WHITE);
      for (int16_t x = 34; x < 94; x += 6) oled.drawFastVLine(x, 7, 3, SSD1306_WHITE);
      oled.drawLine(32, 7, 46, 2, SSD1306_WHITE);
      oled.drawLine(96, 7, 82, 2, SSD1306_WHITE);
      oled.drawFastHLine(46, 2, 36, SSD1306_WHITE);
      oled.fillCircle(64, 2, 3, SSD1306_WHITE);
    } else if (a == ACC_SHADES) {
      // Sleek sunglasses overlay across both eyes
      oled.fillRoundRect(16, 17, 40, 15, 3, SSD1306_BLACK);
      oled.drawRoundRect(16, 17, 40, 15, 3, SSD1306_WHITE);
      oled.fillRoundRect(72, 17, 40, 15, 3, SSD1306_BLACK);
      oled.drawRoundRect(72, 17, 40, 15, 3, SSD1306_WHITE);
      oled.drawFastHLine(56, 22, 16, SSD1306_WHITE);
      oled.drawLine(21, 28, 28, 20, SSD1306_WHITE);
      oled.drawLine(77, 28, 84, 20, SSD1306_WHITE);
    } else if (a == ACC_HEADPHONES) {
      // Cozy DJ headphones around DeskBuddy's sides + top band!
      oled.drawFastHLine(20, 2, 88, SSD1306_WHITE);
      oled.drawLine(20, 2, 10, 14, SSD1306_WHITE);
      oled.drawLine(108, 2, 118, 14, SSD1306_WHITE);
      oled.fillRoundRect(4, 15, 8, 26, 3, SSD1306_WHITE);
      oled.fillRoundRect(116, 15, 8, 26, 3, SSD1306_WHITE);
    } else if (a == ACC_CROWN) {
      // Gleaming Elite pixel crown floating gently above center!
      int16_t bob = (int16_t)roundf(sinf(nowMs * 0.004f) * 1.0f);
      oled.fillRect(48, 1 + bob, 32, 11, SSD1306_BLACK);
      oled.fillTriangle(50, 10 + bob, 54, 2 + bob, 59, 10 + bob, SSD1306_WHITE);
      oled.fillTriangle(58, 10 + bob, 64, 1 + bob, 70, 10 + bob, SSD1306_WHITE);
      oled.fillTriangle(69, 10 + bob, 74, 2 + bob, 78, 10 + bob, SSD1306_WHITE);
      oled.fillRect(50, 9 + bob, 29, 3, SSD1306_WHITE);
    }
  }

  EvolutionMod::EvolutionModule*     evo_  = nullptr;
  PersonalityMod::PersonalityModule* pers_ = nullptr;
  CustomizationStorage               storage_;
  CustomizationBlob                  data_;
  SecretEventEngine                  secrets_;
};

} // namespace CustomMod
