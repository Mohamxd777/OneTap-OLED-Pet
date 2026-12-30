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
// DeskBuddy Customization & Phase 11 Identity Studio Module.
//
// Extends existing CustomizationModule cleanly (zero duplicate managers!):
//   - Identity Presets (6 curated + Custom manual override)
//   - Expression Collection (12 structured expressions linked to real unlocks)
//   - Greeting Styles, Reaction Intensity, Ambient Effects, Favorite Idle
//   - 60 FPS zero-heap Home Screen Overlays (Theme + Eye + Accessory + FX + Aura + Secrets)
// ============================================================================

namespace CustomMod {

class CustomizationModule {
public:
  void begin(EvolutionMod::EvolutionModule* evo, PersonalityMod::PersonalityModule* pers) {
    evo_  = evo;
    pers_ = pers;
    storage_.load(data_);

    enforceUnlockConstraints();

    uint32_t seed = (uint32_t)ESP.getEfuseMac() ^ micros() ^ 0xA51C3E11UL;
    secrets_.begin(seed);

    Serial.printf("[CUST] Loaded: pre=%s expr=%s thm=%s acc=%s eye=%s fx=%s grt=%s int=%s fav=%s\n",
                  identityPresetName(data_.presetId),
                  expressionName((ExpressionId)data_.preferredExpr),
                  themeName((ThemeId)data_.theme),
                  accessoryName((AccessoryId)data_.accessory),
                  eyeStyleName((EyeStyle)data_.eyeStyle),
                  ambientEffectName((AmbientEffectId)data_.ambientEffect),
                  greetingStyleName((GreetingStyle)data_.greetingStyle),
                  reactionIntensityName((ReactionIntensity)data_.reactionIntensity),
                  favoriteIdleName((FavoriteIdleId)data_.favoriteIdle));
  }

  // Feed live read-only progression signals (Bond, Resonance, Boss, World, Ach)
  void setIdentitySignals(uint8_t bondLvl, uint8_t resRank, uint8_t bossesClr,
                          uint8_t worldSec, uint8_t achCnt) {
    bondLevel_     = bondLvl;
    resonanceRank_ = resRank;
    bossesCleared_ = bossesClr;
    worldSecrets_  = worldSec;
    achCount_      = achCnt;
  }

  IdentityUnlockContext unlockContext() const {
    IdentityUnlockContext c;
    c.evoStage      = evo_ ? (uint8_t)evo_->stage() : 0;
    c.ascRank       = evo_ ? (uint8_t)evo_->ascension() : 0;
    c.evoPath       = evo_ ? (uint8_t)evo_->path() : 0;
    c.bondLevel     = bondLevel_;
    c.resonanceRank = resonanceRank_;
    c.bossesCleared = bossesCleared_;
    c.worldSecrets  = worldSecrets_;
    c.achCount      = achCount_;
    return c;
  }

  void setSecretTriggerCallback(SecretEventEngine::TriggerCb cb) {
    secrets_.setTriggerCallback(cb);
  }

  void service(uint32_t nowMs) { storage_.service(nowMs); }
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

  // --- Evolution & Progression Unlock Checks (Read-Only; NEVER alters XP/Evolution!) ---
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
  bool isPresetUnlockedNow(IdentityPresetId p) const {
    return isPresetUnlocked(p, unlockContext());
  }
  bool isExpressionUnlockedNow(ExpressionId e) const {
    return isExpressionUnlocked(e, unlockContext());
  }
  bool isGreetingUnlockedNow(GreetingStyle g) const {
    return isGreetingUnlocked(g, unlockContext());
  }
  bool isAmbientUnlockedNow(AmbientEffectId fx) const {
    return isAmbientUnlocked(fx, unlockContext());
  }

  // --- Validated Mutators (Manual edits cleanly transition presetId -> PRESET_CUSTOM!) ---
  bool setEyeStyleStrict(int32_t idx, uint32_t nowMs) {
    if (idx < 0 || idx >= (int32_t)EYE_STYLE_COUNT) return false;
    if (!isEyeUnlocked((EyeStyle)idx)) return false;
    data_.eyeStyle = (uint8_t)idx;
    data_.presetId = (uint8_t)PRESET_CUSTOM;
    storage_.markChanged(data_, nowMs);
    return true;
  }

  bool setAccessoryStrict(int32_t idx, uint32_t nowMs) {
    if (idx < 0 || idx >= (int32_t)ACC_COUNT) return false;
    if (!isAccessoryUnlocked((AccessoryId)idx)) return false;
    data_.accessory = (uint8_t)idx;
    data_.presetId  = (uint8_t)PRESET_CUSTOM;
    storage_.markChanged(data_, nowMs);
    return true;
  }

  bool setThemeStrict(int32_t idx, uint32_t nowMs) {
    if (idx < 0 || idx >= (int32_t)THEME_COUNT) return false;
    if (!isThemeUnlocked((ThemeId)idx)) return false;
    data_.theme    = (uint8_t)idx;
    data_.presetId = (uint8_t)PRESET_CUSTOM;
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
    data_.presetId     = (uint8_t)PRESET_CUSTOM;
    storage_.markChanged(data_, nowMs);
    return true;
  }

  bool setAnimFreqStrict(int32_t idx, uint32_t nowMs) {
    if (idx < 0 || idx >= (int32_t)FREQ_COUNT) return false;
    data_.animFreq = (uint8_t)idx;
    data_.presetId = (uint8_t)PRESET_CUSTOM;
    storage_.markChanged(data_, nowMs);
    return true;
  }

  // --- Phase 11 Identity Studio Mutators ---
  bool applyPresetStrict(int32_t idx, uint32_t nowMs) {
    if (idx < 0 || idx >= (int32_t)PRESET_COUNT) return false;
    IdentityPresetId pid = (IdentityPresetId)idx;
    IdentityUnlockContext uc = unlockContext();
    if (!isPresetUnlocked(pid, uc)) return false;

    const IdentityPresetDef& pr = IDENTITY_PRESETS[idx];
    // Apply every component permitted by current unlocks (graceful fallback if a stage item is locked)
    if (isThemeUnlocked(pr.theme))              data_.theme         = (uint8_t)pr.theme;
    if (isAccessoryUnlocked(pr.accessory))      data_.accessory     = (uint8_t)pr.accessory;
    if (isEyeUnlocked(pr.eyeStyle))             data_.eyeStyle      = (uint8_t)pr.eyeStyle;
    if (isExpressionUnlocked(pr.expression, uc))data_.preferredExpr = (uint8_t)pr.expression;
    if (isGreetingUnlocked(pr.greeting, uc))    data_.greetingStyle = (uint8_t)pr.greeting;
    if (isAmbientUnlocked(pr.ambient, uc))      data_.ambientEffect = (uint8_t)pr.ambient;
    data_.reactionIntensity = (uint8_t)pr.intensity;
    data_.idleCategory      = (uint8_t)pr.idleCat;
    data_.animFreq          = (uint8_t)pr.animFreq;
    data_.favoriteIdle      = (uint8_t)pr.favIdle;
    data_.presetId          = (uint8_t)pid;
    storage_.markChanged(data_, nowMs);

    Serial.printf("[IDENTITY] Preset applied: %s (thm=%s acc=%s eye=%s expr=%s fx=%s)\n",
                  pr.name, themeName(theme()), accessoryName(accessory()),
                  eyeStyleName(eyeStyle()), expressionName(preferredExpression()),
                  ambientEffectName(ambientEffect()));
    return true;
  }

  bool setExpressionStrict(int32_t idx, uint32_t nowMs) {
    if (idx < 0 || idx >= (int32_t)EXPR_COUNT) return false;
    if (!isExpressionUnlockedNow((ExpressionId)idx)) return false;
    data_.preferredExpr = (uint8_t)idx;
    data_.presetId      = (uint8_t)PRESET_CUSTOM;
    storage_.markChanged(data_, nowMs);
    return true;
  }

  bool setGreetingStrict(int32_t idx, uint32_t nowMs) {
    if (idx < 0 || idx >= (int32_t)GREET_COUNT) return false;
    if (!isGreetingUnlockedNow((GreetingStyle)idx)) return false;
    data_.greetingStyle = (uint8_t)idx;
    data_.presetId      = (uint8_t)PRESET_CUSTOM;
    storage_.markChanged(data_, nowMs);
    return true;
  }

  bool setIntensityStrict(int32_t idx, uint32_t nowMs) {
    if (idx < 0 || idx >= (int32_t)REACT_COUNT) return false;
    data_.reactionIntensity = (uint8_t)idx;
    data_.presetId          = (uint8_t)PRESET_CUSTOM;
    storage_.markChanged(data_, nowMs);
    return true;
  }

  bool setAmbientStrict(int32_t idx, uint32_t nowMs) {
    if (idx < 0 || idx >= (int32_t)FX_COUNT) return false;
    if (!isAmbientUnlockedNow((AmbientEffectId)idx)) return false;
    data_.ambientEffect = (uint8_t)idx;
    data_.presetId      = (uint8_t)PRESET_CUSTOM;
    storage_.markChanged(data_, nowMs);
    return true;
  }

  bool setFavoriteIdleStrict(int32_t idx, uint32_t nowMs) {
    if (idx < 0 || idx >= (int32_t)FAV_IDLE_COUNT) return false;
    data_.favoriteIdle = (uint8_t)idx;
    data_.presetId     = (uint8_t)PRESET_CUSTOM;
    storage_.markChanged(data_, nowMs);
    return true;
  }

  // Cycle helpers for OLED Customize menu (skips locked items cleanly!)
  void cyclePreset(uint32_t nowMs) {
    uint8_t base = (data_.presetId < PRESET_COUNT) ? data_.presetId : (PRESET_COUNT - 1);
    for (uint8_t step = 1; step <= PRESET_COUNT; step++) {
      uint8_t cand = (base + step) % PRESET_COUNT;
      if (isPresetUnlockedNow((IdentityPresetId)cand)) { applyPresetStrict(cand, nowMs); return; }
    }
  }
  void cycleExpression(uint32_t nowMs) {
    for (uint8_t step = 1; step <= EXPR_COUNT; step++) {
      uint8_t cand = (data_.preferredExpr + step) % EXPR_COUNT;
      if (isExpressionUnlockedNow((ExpressionId)cand)) { setExpressionStrict(cand, nowMs); return; }
    }
  }
  void cycleGreeting(uint32_t nowMs) {
    for (uint8_t step = 1; step <= GREET_COUNT; step++) {
      uint8_t cand = (data_.greetingStyle + step) % GREET_COUNT;
      if (isGreetingUnlockedNow((GreetingStyle)cand)) { setGreetingStrict(cand, nowMs); return; }
    }
  }
  void cycleIntensity(uint32_t nowMs) {
    setIntensityStrict((data_.reactionIntensity + 1) % REACT_COUNT, nowMs);
  }
  void cycleAmbient(uint32_t nowMs) {
    for (uint8_t step = 1; step <= FX_COUNT; step++) {
      uint8_t cand = (data_.ambientEffect + step) % FX_COUNT;
      if (isAmbientUnlockedNow((AmbientEffectId)cand)) { setAmbientStrict(cand, nowMs); return; }
    }
  }
  void cycleFavoriteIdle(uint32_t nowMs) {
    setFavoriteIdleStrict((data_.favoriteIdle + 1) % FAV_IDLE_COUNT, nowMs);
  }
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
  EyeStyle          eyeStyle() const            { return (EyeStyle)data_.eyeStyle; }
  AccessoryId       accessory() const           { return (AccessoryId)data_.accessory; }
  ThemeId           theme() const               { return (ThemeId)data_.theme; }
  bool              animalsEnabled() const      { return data_.animalsEnabled != 0; }
  bool              secretEventsEnabled() const { return data_.secretEventsEnabled != 0; }
  IdleCategory      idleCategory() const        { return (IdleCategory)data_.idleCategory; }
  AnimFreq          animFreq() const            { return (AnimFreq)data_.animFreq; }
  uint8_t           presetId() const            { return data_.presetId; }
  ExpressionId      preferredExpression() const { return (ExpressionId)data_.preferredExpr; }
  uint8_t           preferredEmotionRaw() const { return EXPRESSION_DEFS[data_.preferredExpr % EXPR_COUNT].baseEmotion; }
  GreetingStyle     greetingStyle() const       { return (GreetingStyle)data_.greetingStyle; }
  const char*       activeGreetingText() const  { return greetingCaption(greetingStyle()); }
  ReactionIntensity reactionIntensity() const   { return (ReactionIntensity)data_.reactionIntensity; }
  AmbientEffectId   ambientEffect() const       { return (AmbientEffectId)data_.ambientEffect; }
  FavoriteIdleId    favoriteIdle() const        { return (FavoriteIdleId)data_.favoriteIdle; }

  // Scale reaction hold time using active ReactionIntensity (real behavioral effect!)
  uint32_t scaleReactionHoldMs(uint32_t baseMs) const {
    if (reactionIntensity() == REACT_SUBTLE)     return (baseMs * 70UL) / 100UL;
    if (reactionIntensity() == REACT_EXPRESSIVE) return (baseMs * 135UL) / 100UL;
    return baseMs;
  }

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
    s.presetId            = data_.presetId;
    s.preferredExpr       = preferredExpression();
    s.greetingStyle       = greetingStyle();
    s.reactionIntensity   = reactionIntensity();
    s.ambientEffect       = ambientEffect();
    s.favoriteIdle        = favoriteIdle();
    s.dirty               = storage_.isDirty();
    s.nvsWriteCount       = storage_.writeCount();
    return s;
  }

  bool shouldPickAnimalIdle(uint8_t tickCounter, PersonalityMod::PersonalityType pers) const {
    if (!animalsEnabled()) return false;
    if (favoriteIdle() == FAV_IDLE_PENGUIN && (tickCounter % 2) == 0) return true;
    if (idleCategory() == IDLE_CLASSIC) return false;
    if (idleCategory() == IDLE_ANIMALS || idleCategory() == IDLE_WINTER) return true;

    uint8_t mod = (animFreq() == FREQ_HIGH) ? 2 : ((animFreq() == FREQ_LOW) ? 6 : 4);
    if (pers == PersonalityMod::PERS_PLAYFUL && mod > 2) mod--;
    else if (pers == PersonalityMod::PERS_FOCUSED)       mod += 2;
    return (tickCounter % mod) == 0;
  }

  AnimalMod::AnimalSceneId chooseIdleAnimalScene(uint8_t tickCounter,
                                                 PersonalityMod::PersonalityType pers) const {
    if (favoriteIdle() == FAV_IDLE_PENGUIN && (tickCounter % 2) == 0) {
      return AnimalMod::ANIMAL_PENGUIN_WINTER;
    }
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

  // Returns mapped ActivityScene ID (1..28) if Favorite Idle is a Cute Scene and chosen on this tick (0 otherwise)
  uint8_t chooseFavoriteSceneId(uint8_t tickCounter) const {
    if ((tickCounter % 3) != 0) return 0; // Blended naturally so idle stays varied!
    switch (favoriteIdle()) {
      case FAV_IDLE_READING: return 1;  // SCENE_READING
      case FAV_IDLE_COFFEE:  return 3;  // SCENE_COFFEE
      case FAV_IDLE_PARTY:   return 15; // SCENE_PARTY
      case FAV_IDLE_OCEAN:   return 26; // SCENE_OCEAN_WAVE
      case FAV_IDLE_STARS:   return 27; // SCENE_SHOOTING_STARS
      case FAV_IDLE_RETRO:   return 28; // SCENE_RETRO_GAME
      default:               return 0;
    }
  }

  // --- 60 FPS Zero-Heap Home Screen Overlays (Theme + Eye + Accessory + Ambient FX + Expr Aura + Secrets!) ---
  void renderHomeOverlays(Adafruit_SSD1306& oled, bool isEmotionMode, uint32_t nowMs) const {
    drawThemeOverlay(oled, theme(), nowMs);
    drawAmbientEffectOverlay(oled, ambientEffect(), nowMs);

    if (isEmotionMode) {
      drawEyeStyleOverlay(oled, eyeStyle(), nowMs);
      drawAccessoryOverlay(oled, accessory(), nowMs);
      drawExpressionAura(oled, EXPRESSION_DEFS[data_.preferredExpr % EXPR_COUNT].auraStyle, nowMs);
    }

    secrets_.renderOverlay(oled, nowMs);
  }

  // Fixed-buffer JSON serializer for GET /api/custom (zero heap churn!)
  int formatCustomizationJson(char* buf, size_t cap) const {
    IdentityUnlockContext uc = unlockContext();
    uint8_t  eyeMask = 0, accMask = 0, thmMask = 0, preMask = 0, grtMask = 0, fxMask = 0;
    uint16_t exprMask = 0;
    for (uint8_t i = 0; i < EYE_STYLE_COUNT; i++) if (isEyeUnlocked((EyeStyle)i))           eyeMask  |= (1U << i);
    for (uint8_t i = 0; i < ACC_COUNT;       i++) if (isAccessoryUnlocked((AccessoryId)i))  accMask  |= (1U << i);
    for (uint8_t i = 0; i < THEME_COUNT;     i++) if (isThemeUnlocked((ThemeId)i))          thmMask  |= (1U << i);
    for (uint8_t i = 0; i < PRESET_COUNT;    i++) if (isPresetUnlocked((IdentityPresetId)i, uc)) preMask |= (1U << i);
    for (uint8_t i = 0; i < EXPR_COUNT;      i++) if (isExpressionUnlocked((ExpressionId)i, uc)) exprMask |= (uint16_t)(1U << i);
    for (uint8_t i = 0; i < GREET_COUNT;     i++) if (isGreetingUnlocked((GreetingStyle)i, uc))  grtMask |= (1U << i);
    for (uint8_t i = 0; i < FX_COUNT;        i++) if (isAmbientUnlocked((AmbientEffectId)i, uc)) fxMask  |= (1U << i);

    return snprintf(buf, cap,
      "{\"eye\":%u,\"eyeName\":\"%s\",\"acc\":%u,\"accName\":\"%s\","
      "\"thm\":%u,\"thmName\":\"%s\",\"ani\":%s,\"sec\":%s,"
      "\"cat\":%u,\"catName\":\"%s\",\"frq\":%u,\"frqName\":\"%s\","
      "\"eyeMask\":%u,\"accMask\":%u,\"thmMask\":%u,"
      "\"activeSec\":\"%s\",\"evoStage\":\"%s\","
      "\"pre\":%u,\"preName\":\"%s\",\"preMask\":%u,"
      "\"expr\":%u,\"exprName\":\"%s\",\"exprMask\":%u,"
      "\"grt\":%u,\"grtName\":\"%s\",\"grtMask\":%u,"
      "\"int\":%u,\"intName\":\"%s\","
      "\"fx\":%u,\"fxName\":\"%s\",\"fxMask\":%u,"
      "\"fav\":%u,\"favName\":\"%s\"}",
      (unsigned)data_.eyeStyle, eyeStyleName(eyeStyle()),
      (unsigned)data_.accessory, accessoryName(accessory()),
      (unsigned)data_.theme, themeName(theme()),
      animalsEnabled() ? "true" : "false",
      secretEventsEnabled() ? "true" : "false",
      (unsigned)data_.idleCategory, idleCategoryName(idleCategory()),
      (unsigned)data_.animFreq, animFreqName(animFreq()),
      (unsigned)eyeMask, (unsigned)accMask, (unsigned)thmMask,
      secretEventName(secrets_.activeEvent()),
      EvolutionMod::stageName(currentEvoStage()),
      (unsigned)data_.presetId, identityPresetName(data_.presetId), (unsigned)preMask,
      (unsigned)data_.preferredExpr, expressionName(preferredExpression()), (unsigned)exprMask,
      (unsigned)data_.greetingStyle, greetingStyleName(greetingStyle()), (unsigned)grtMask,
      (unsigned)data_.reactionIntensity, reactionIntensityName(reactionIntensity()),
      (unsigned)data_.ambientEffect, ambientEffectName(ambientEffect()), (unsigned)fxMask,
      (unsigned)data_.favoriteIdle, favoriteIdleName(favoriteIdle())
    );
  }

private:
  void enforceUnlockConstraints() {
    if (!isEyeUnlocked((EyeStyle)data_.eyeStyle))           data_.eyeStyle = EYE_CLASSIC;
    if (!isAccessoryUnlocked((AccessoryId)data_.accessory)) data_.accessory = ACC_NONE;
    if (!isThemeUnlocked((ThemeId)data_.theme))             data_.theme = THEME_CLASSIC;
  }

  static void drawAmbientEffectOverlay(Adafruit_SSD1306& oled, AmbientEffectId fx, uint32_t nowMs) {
    if (fx == FX_NONE) return;
    float t = nowMs * 0.002f;
    if (fx == FX_SPARKLES) {
      if ((nowMs / 300) & 1) {
        oled.drawFastHLine(7, 26, 3, SSD1306_WHITE); oled.drawFastVLine(8, 25, 3, SSD1306_WHITE);
        oled.drawFastHLine(118, 38, 3, SSD1306_WHITE); oled.drawFastVLine(119, 37, 3, SSD1306_WHITE);
      } else {
        oled.drawPixel(10, 42, SSD1306_WHITE);
        oled.drawPixel(118, 22, SSD1306_WHITE);
      }
    } else if (fx == FX_SNOW_DUST) {
      for (uint8_t i = 0; i < 5; i++) {
        int16_t sx = (int16_t)((12 + i * 26 + (int16_t)(sinf(t + i) * 4.0f)) % 128);
        int16_t sy = (int16_t)(10 + ((nowMs / (55 + i * 8) + i * 13) % 50));
        oled.drawPixel(sx, sy, SSD1306_WHITE);
      }
    } else if (fx == FX_FIREFLIES) {
      for (uint8_t i = 0; i < 3; i++) {
        int16_t fxX = (i == 0) ? 10 : ((i == 1) ? 117 : 64);
        int16_t fxY = 48 + (int16_t)(sinf(t * 1.4f + i * 2.1f) * 6.0f);
        if (((nowMs / (240 + i * 60)) & 1) == 0) oled.fillCircle(fxX, fxY, 1, SSD1306_WHITE);
      }
    } else if (fx == FX_PULSE) {
      int16_t bar = 3 + (int16_t)(fabsf(sinf(t * 3.0f)) * 5.0f);
      oled.drawFastVLine(2, 54 - bar, bar, SSD1306_WHITE);
      oled.drawFastVLine(125, 54 - bar, bar, SSD1306_WHITE);
    } else if (fx == FX_CELESTIAL) {
      int16_t ox = 64 + (int16_t)(cosf(t * 1.1f) * 56.0f);
      int16_t oy = 32 + (int16_t)(sinf(t * 1.1f) * 22.0f);
      oled.drawPixel(ox, oy, SSD1306_WHITE);
      oled.drawPixel(128 - ox, 64 - oy, SSD1306_WHITE);
    }
  }

  static void drawExpressionAura(Adafruit_SSD1306& oled, uint8_t auraStyle, uint32_t nowMs) {
    if (auraStyle == 0) return;
    bool blink = ((nowMs / 340) & 1) == 0;
    if (auraStyle == 1 && blink) { // Proud / Starry glint
      oled.drawFastHLine(112, 12, 5, SSD1306_WHITE); oled.drawFastVLine(114, 10, 5, SSD1306_WHITE);
    } else if (auraStyle == 2 && blink) { // Meadow blush shimmer
      oled.drawPixel(16, 44, SSD1306_WHITE); oled.drawPixel(111, 44, SSD1306_WHITE);
    } else if (auraStyle == 3) { // Soulbound tiny twin hearts
      int16_t dy = blink ? 0 : -1;
      oled.drawPixel(11, 18 + dy, SSD1306_WHITE); oled.drawPixel(13, 18 + dy, SSD1306_WHITE);
      oled.drawPixel(12, 19 + dy, SSD1306_WHITE);
      oled.drawPixel(114, 18 - dy, SSD1306_WHITE); oled.drawPixel(116, 18 - dy, SSD1306_WHITE);
      oled.drawPixel(115, 19 - dy, SSD1306_WHITE);
    } else if (auraStyle == 4) { // Ascended orbital halo
      oled.drawFastHLine(56, 3, 16, SSD1306_WHITE);
      if (blink) { oled.drawPixel(53, 4, SSD1306_WHITE); oled.drawPixel(74, 4, SSD1306_WHITE); }
    } else if (auraStyle == 5) { // Celestial constellation crest
      oled.drawFastHLine(54, 2, 20, SSD1306_WHITE);
      oled.drawPixel(64, 0, SSD1306_WHITE);
      if (blink) { oled.drawPixel(50, 4, SSD1306_WHITE); oled.drawPixel(78, 4, SSD1306_WHITE); }
    }
  }

  static void drawThemeOverlay(Adafruit_SSD1306& oled, ThemeId t, uint32_t nowMs) {
    if (t == THEME_WINTER_ICE) {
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
      oled.drawTriangle(7, 52, 2, 62, 12, 62, SSD1306_WHITE);
      oled.drawTriangle(120, 52, 115, 62, 125, 62, SSD1306_WHITE);
      if ((nowMs / 350) & 1) {
        oled.fillCircle(14 + (int16_t)(sinf(nowMs * 0.002f) * 3), 46, 1, SSD1306_WHITE);
        oled.fillCircle(112, 44 + (int16_t)(cosf(nowMs * 0.0025f) * 3), 1, SSD1306_WHITE);
      }
    } else if (t == THEME_SPACE) {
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
      AnimalMod::drawCozyWinterScarf(oled, 64, 41, 46, 22, nowMs, false);
    } else if (a == ACC_BEANIE) {
      oled.fillRect(28, 0, 72, 10, SSD1306_BLACK);
      oled.drawFastHLine(30, 9, 68, SSD1306_WHITE);
      oled.drawFastHLine(32, 7, 64, SSD1306_WHITE);
      for (int16_t x = 34; x < 94; x += 6) oled.drawFastVLine(x, 7, 3, SSD1306_WHITE);
      oled.drawLine(32, 7, 46, 2, SSD1306_WHITE);
      oled.drawLine(96, 7, 82, 2, SSD1306_WHITE);
      oled.drawFastHLine(46, 2, 36, SSD1306_WHITE);
      oled.fillCircle(64, 2, 3, SSD1306_WHITE);
    } else if (a == ACC_SHADES) {
      oled.fillRoundRect(16, 17, 40, 15, 3, SSD1306_BLACK);
      oled.drawRoundRect(16, 17, 40, 15, 3, SSD1306_WHITE);
      oled.fillRoundRect(72, 17, 40, 15, 3, SSD1306_BLACK);
      oled.drawRoundRect(72, 17, 40, 15, 3, SSD1306_WHITE);
      oled.drawFastHLine(56, 22, 16, SSD1306_WHITE);
      oled.drawLine(21, 28, 28, 20, SSD1306_WHITE);
      oled.drawLine(77, 28, 84, 20, SSD1306_WHITE);
    } else if (a == ACC_HEADPHONES) {
      oled.drawFastHLine(20, 2, 88, SSD1306_WHITE);
      oled.drawLine(20, 2, 10, 14, SSD1306_WHITE);
      oled.drawLine(108, 2, 118, 14, SSD1306_WHITE);
      oled.fillRoundRect(4, 15, 8, 26, 3, SSD1306_WHITE);
      oled.fillRoundRect(116, 15, 8, 26, 3, SSD1306_WHITE);
    } else if (a == ACC_CROWN) {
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
  uint8_t                            bondLevel_     = 0;
  uint8_t                            resonanceRank_ = 0;
  uint8_t                            bossesCleared_ = 0;
  uint8_t                            worldSecrets_  = 0;
  uint8_t                            achCount_      = 0;
};

} // namespace CustomMod
