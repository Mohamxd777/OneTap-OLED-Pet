#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>
#include "CustomizationTypes.h"
#include "CustomizationStorage.h"
#include "FormsStorage.h"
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
    formStorage_.load(formData_);

    enforceUnlockConstraints();

    uint32_t seed = (uint32_t)ESP.getEfuseMac() ^ micros() ^ 0xA51C3E11UL;
    secrets_.begin(seed);

    Serial.printf("[CUST] Loaded: form=%s pre=%s expr=%s thm=%s acc=%s(var=%d) eye=%s fx=%s\n",
                  formName(activeForm()),
                  identityPresetName(data_.presetId),
                  expressionName((ExpressionId)data_.preferredExpr),
                  themeName((ThemeId)data_.theme),
                  accessoryName((AccessoryId)data_.accessory),
                  formData_.rareAccVariant ? 1 : 0,
                  eyeStyleName((EyeStyle)data_.eyeStyle),
                  ambientEffectName((AmbientEffectId)data_.ambientEffect));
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

  // Extended Phase 17 read-only signals for Alternate Forms & Expanded Accessories
  void setFormSignals(bool storyCh5, uint16_t cups, uint8_t platCnt,
                      uint8_t focusTier, uint8_t winterTier, uint8_t bossTier,
                      uint8_t dimsDisc) {
    storyCh5Done_   = storyCh5;
    cupsCompleted_  = cups;
    platinumCount_  = platCnt;
    focusAchTier_   = focusTier;
    winterAchTier_  = winterTier;
    bossAchTier_    = bossTier;
    dimsDiscovered_ = dimsDisc;
    // Refresh unlocked form bitmask opportunistically (does NOT change activeForm!)
    uint8_t nextM = computeUnlockedFormMask(formData_.unlockedMask, formUnlockContext());
    if (nextM != formData_.unlockedMask) {
      formData_.unlockedMask = nextM;
      formStorage_.markChanged(formData_, millis());
    }
    if (!signalsReady_) {
      signalsReady_ = true;
      enforceUnlockConstraints();
    }
  }

  FormUnlockContext formUnlockContext() const {
    FormUnlockContext c;
    c.evoStage       = evo_ ? (uint8_t)evo_->stage() : 0;
    c.ascRank        = evo_ ? (uint8_t)evo_->ascension() : 0;
    c.evoPath        = evo_ ? (uint8_t)evo_->path() : 0;
    c.bondLevel      = bondLevel_;
    c.resonanceRank  = resonanceRank_;
    c.storyCh5Done   = storyCh5Done_;
    c.worldSecrets   = worldSecrets_;
    c.bossesCleared  = bossesCleared_;
    c.cupsCompleted  = cupsCompleted_;
    c.achCount       = achCount_;
    c.platinumCount  = platinumCount_;
    c.focusAchTier   = focusAchTier_;
    c.winterAchTier  = winterAchTier_;
    c.bossAchTier    = bossAchTier_;
    c.dimsDiscovered = dimsDiscovered_;
    return c;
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

  void service(uint32_t nowMs) {
    storage_.service(nowMs);
    formStorage_.service(nowMs);
  }
  bool flushIfDirty(uint32_t nowMs) {
    bool a = storage_.flushIfDirty(nowMs);
    bool b = formStorage_.flushIfDirty(nowMs);
    return a || b;
  }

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
    return isAccessoryUnlockedForContext(a, formUnlockContext());
  }
  bool isFormUnlockedNow(AlternateFormId f) const {
    if (!isValidFormId((int32_t)f)) return false;
    uint8_t m = computeUnlockedFormMask(formData_.unlockedMask, formUnlockContext());
    return (m & (1U << (uint8_t)f)) != 0;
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

  // --- Phase 17 Alternate Forms & Rare Accessory Variant Mutators (Reversible, Non-Destructive!) ---
  bool setFormStrict(int32_t idx, uint32_t nowMs) {
    if (!isValidFormId(idx)) return false;
    uint32_t dk = readLocalDayKeyCust();
    if (!switchFormInBlob(formData_, idx, formUnlockContext(), dk)) return false;
    formStorage_.markChanged(formData_, nowMs);
    Serial.printf("[FORM] Active -> %s (prev=%s, switches=%u, effAcc=%s)\n",
                  formName(activeForm()), formName(prevForm()),
                  (unsigned)formData_.switchCount, accessoryName(effectiveAccessory()));
    return true;
  }

  bool revertForm(uint32_t nowMs) {
    uint32_t dk = readLocalDayKeyCust();
    if (!revertFormInBlob(formData_, formUnlockContext(), dk)) return false;
    formStorage_.markChanged(formData_, nowMs);
    Serial.printf("[FORM] Reverted -> %s (prev=%s)\n",
                  formName(activeForm()), formName(prevForm()));
    return true;
  }

  void cycleForm(uint32_t nowMs) {
    uint8_t base = formData_.activeForm % FORM_COUNT;
    for (uint8_t step = 1; step <= FORM_COUNT; step++) {
      uint8_t cand = (base + step) % FORM_COUNT;
      if (isFormUnlockedNow((AlternateFormId)cand)) { setFormStrict(cand, nowMs); return; }
    }
  }

  bool setRareAccessoryVariant(bool on, uint32_t nowMs) {
    formData_.rareAccVariant = on ? 1 : 0;
    formStorage_.markChanged(formData_, nowMs);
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
  AlternateFormId   activeForm() const          { return (AlternateFormId)(formData_.activeForm % FORM_COUNT); }
  AlternateFormId   prevForm() const            { return (AlternateFormId)(formData_.prevForm % FORM_COUNT); }
  bool              rareAccessoryVariant() const{ return formData_.rareAccVariant != 0; }
  AccessoryId       effectiveAccessory() const  { return resolveEffectiveAccessory(accessory(), activeForm()); }

  // Form-aware behavior layer (reuses existing Personality & EyeEngine; falls back cleanly!)
  uint8_t resolveFormHomeEmotion(uint8_t defaultEmo, bool specialAvailable = true) const {
    return resolveFormEmotion(activeForm(), false, specialAvailable, defaultEmo);
  }
  uint8_t resolveFormTapEmotion(uint8_t defaultEmo, bool specialAvailable = true) const {
    return resolveFormEmotion(activeForm(), true, specialAvailable, defaultEmo);
  }
  uint32_t scaleFormIdleDurationMs(uint32_t baseMs) const {
    AlternateFormId f = activeForm();
    if (f == FORM_STANDARD) return baseMs;
    return (baseMs * (uint32_t)ALTERNATE_FORM_DEFS[(uint8_t)f].idlePacePct) / 100UL;
  }
  uint32_t scaleFormCuddleHoldMs(uint32_t baseMs) const {
    AlternateFormId f = activeForm();
    if (f == FORM_STANDARD) return baseMs;
    return (baseMs * (uint32_t)ALTERNATE_FORM_DEFS[(uint8_t)f].cuddleBonusPct) / 100UL;
  }
  const char* activeFormCaption() const {
    AlternateFormId f = activeForm();
    return (f != FORM_STANDARD) ? ALTERNATE_FORM_DEFS[(uint8_t)f].caption : nullptr;
  }

  FormSnapshot formSnapshot() const {
    uint8_t m = computeUnlockedFormMask(formData_.unlockedMask, formUnlockContext());
    FormSnapshot s;
    s.activeForm     = activeForm();
    s.prevForm       = prevForm();
    s.unlockedMask   = m;
    s.unlockedCount  = popcount8Frm(m);
    s.rareAccVariant = rareAccessoryVariant();
    s.switchCount    = formData_.switchCount;
    s.dirty          = formStorage_.isDirty();
    s.nvsWriteCount  = formStorage_.writeCount();
    return s;
  }

  // Fixed-buffer JSON prepared for Phase 23 GET /api/forms (zero heap!)
  int formatFormsJson(char* buf, size_t cap) const {
    FormSnapshot fs = formSnapshot();
    uint16_t accMask = 0;
    for (uint8_t i = 0; i < ACC_COUNT; i++) if (isAccessoryUnlocked((AccessoryId)i)) accMask |= (uint16_t)(1U << i);
    return snprintf(buf, cap,
      "{\"v\":%u,\"form\":%u,\"formName\":\"%s\",\"tag\":\"%s\",\"prev\":%u,"
      "\"unlMask\":%u,\"unlCnt\":%u,\"tot\":%u,\"rareVar\":%s,\"sw\":%u,"
      "\"acc\":%u,\"accName\":\"%s\",\"accEff\":%u,\"accMask\":%u,\"accTot\":%u}",
      (unsigned)formData_.version, (unsigned)fs.activeForm, formName(fs.activeForm),
      formShort(fs.activeForm), (unsigned)fs.prevForm,
      (unsigned)fs.unlockedMask, (unsigned)fs.unlockedCount, (unsigned)FORM_COUNT,
      fs.rareAccVariant ? "true" : "false", (unsigned)fs.switchCount,
      (unsigned)data_.accessory, accessoryName(accessory()),
      (unsigned)effectiveAccessory(), (unsigned)accMask, (unsigned)ACC_COUNT
    );
  }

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

  // --- 60 FPS Zero-Heap Home Screen Overlays (Theme + Form + Eye + Accessory + Ambient FX + Aura + Secrets!) ---
  void renderHomeOverlays(Adafruit_SSD1306& oled, bool isEmotionMode, uint32_t nowMs, uint8_t currentEmo = 0) const {
    drawThemeOverlay(oled, theme(), nowMs);
    drawAmbientEffectOverlay(oled, ambientEffect(), nowMs);

    if (isEmotionMode) {
      drawAlternateFormOverlay(oled, activeForm(), nowMs);
      drawEyeStyleOverlay(oled, eyeStyle(), nowMs);
      drawAccessoryOverlay(oled, effectiveAccessory(), currentEmo, rareAccessoryVariant(), nowMs);
      drawExpressionAura(oled, EXPRESSION_DEFS[data_.preferredExpr % EXPR_COUNT].auraStyle, nowMs);
    }

    secrets_.renderOverlay(oled, nowMs);
  }

  // Fixed-buffer JSON serializer for GET /api/custom (zero heap churn!)
  int formatCustomizationJson(char* buf, size_t cap) const {
    IdentityUnlockContext uc = unlockContext();
    uint8_t  eyeMask = 0, thmMask = 0, preMask = 0, grtMask = 0, fxMask = 0;
    uint16_t accMask = 0, exprMask = 0;
    for (uint8_t i = 0; i < EYE_STYLE_COUNT; i++) if (isEyeUnlocked((EyeStyle)i))           eyeMask  |= (1U << i);
    for (uint8_t i = 0; i < ACC_COUNT;       i++) if (isAccessoryUnlocked((AccessoryId)i))  accMask  |= (uint16_t)(1U << i);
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
    if (!isEyeUnlocked((EyeStyle)data_.eyeStyle)) data_.eyeStyle = EYE_CLASSIC;
    if (!isThemeUnlocked((ThemeId)data_.theme))   data_.theme    = THEME_CLASSIC;
    if (data_.accessory >= ACC_COUNT) {
      data_.accessory = ACC_NONE;
    } else if (data_.accessory < 6 || signalsReady_) {
      if (!isAccessoryUnlocked((AccessoryId)data_.accessory)) data_.accessory = ACC_NONE;
    }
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

  static uint32_t readLocalDayKeyCust() {
    struct tm ti;
    if (!getLocalTime(&ti, 0)) return 0;
    int y = ti.tm_year + 1900, m = ti.tm_mon + 1, d = ti.tm_mday;
    if (y < 2024 || y > 2099 || m < 1 || m > 12 || d < 1 || d > 31) return 0;
    return (uint32_t)y * 10000UL + (uint32_t)m * 100UL + (uint32_t)d;
  }

  static void drawAlternateFormOverlay(Adafruit_SSD1306& oled, AlternateFormId f, uint32_t nowMs) {
    if (f == FORM_STANDARD) return;
    float t = nowMs * 0.003f;
    bool pulse = ((nowMs / 360) & 1) == 0;
    if (f == FORM_GUARDIAN) {
      // Aegis Guardian: Twin protective corner shield emblems (strictly in outer margins x=2..11 & 116..125)
      oled.drawLine(3, 24, 10, 24, SSD1306_WHITE);
      oled.drawLine(3, 24, 3, 31, SSD1306_WHITE);
      oled.drawLine(10, 24, 10, 31, SSD1306_WHITE);
      oled.drawLine(3, 31, 6, 35, SSD1306_WHITE);
      oled.drawLine(10, 31, 6, 35, SSD1306_WHITE);
      oled.drawLine(117, 24, 124, 24, SSD1306_WHITE);
      oled.drawLine(117, 24, 117, 31, SSD1306_WHITE);
      oled.drawLine(124, 24, 124, 31, SSD1306_WHITE);
      oled.drawLine(117, 31, 121, 35, SSD1306_WHITE);
      oled.drawLine(124, 31, 121, 35, SSD1306_WHITE);
      if (pulse) { oled.drawPixel(6, 28, SSD1306_WHITE); oled.drawPixel(121, 28, SSD1306_WHITE); }
    } else if (f == FORM_EXPLORER) {
      // Rift Pathfinder: Mini compass rose in bottom-right corner + subtle top scan arc
      oled.drawCircle(118, 52, 5, SSD1306_WHITE);
      int16_t nx = (int16_t)roundf(cosf(t) * 4.0f);
      int16_t ny = (int16_t)roundf(sinf(t) * 4.0f);
      oled.drawLine(118, 52, 118 + nx, 52 + ny, SSD1306_WHITE);
      oled.drawFastHLine(4, 11, pulse ? 8 : 5, SSD1306_WHITE);
      oled.drawFastHLine(116, 11, pulse ? 8 : 5, SSD1306_WHITE);
    } else if (f == FORM_CHAMPION) {
      // Apex Champion: Bold outer-edge victory wings (x=2..11 & 116..125, y=22..42)
      int16_t lift = pulse ? -1 : 0;
      oled.drawLine(2, 24 + lift, 11, 28, SSD1306_WHITE);
      oled.drawLine(3, 30 + lift, 11, 33, SSD1306_WHITE);
      oled.drawLine(5, 36 + lift, 11, 38, SSD1306_WHITE);
      oled.drawLine(125, 24 + lift, 116, 28, SSD1306_WHITE);
      oled.drawLine(124, 30 + lift, 116, 33, SSD1306_WHITE);
      oled.drawLine(122, 36 + lift, 116, 38, SSD1306_WHITE);
    } else if (f == FORM_DREAMER) {
      // Astral Dreamer: Crescent moon (top-left) + softly bobbing dream star motes
      oled.drawCircle(10, 18, 4, SSD1306_WHITE);
      oled.fillCircle(12, 17, 3, SSD1306_BLACK);
      int16_t dy = (int16_t)roundf(sinf(t * 0.9f) * 3.0f);
      oled.drawPixel(118, 46 + dy, SSD1306_WHITE);
      oled.drawPixel(121, 40 - dy, SSD1306_WHITE);
      oled.drawPixel(8, 48 - dy, SSD1306_WHITE);
    } else if (f == FORM_PHANTOM) {
      // Rare Secret Form: Chrono Phantom — twin orbiting phase motes + dimensional corner ticks
      int16_t ox = 64 + (int16_t)roundf(cosf(t * 1.4f) * 58.0f);
      int16_t oy = 32 + (int16_t)roundf(sinf(t * 1.4f) * 24.0f);
      oled.drawCircle(ox, oy, 2, SSD1306_WHITE);
      oled.drawPixel(127 - ox, 63 - oy, SSD1306_WHITE);
      oled.drawFastVLine(2, 18, pulse ? 10 : 6, SSD1306_WHITE);
      oled.drawFastVLine(125, 36, pulse ? 10 : 6, SSD1306_WHITE);
    }
  }

  static void drawAccessoryOverlay(Adafruit_SSD1306& oled, AccessoryId a,
                                   uint8_t currentEmo, bool rareVar, uint32_t nowMs) {
    bool happyLike = (currentEmo == 1 || currentEmo == 2 || currentEmo == 10 || currentEmo == 11 || currentEmo == 13);
    bool fierceLike = (currentEmo == 3 || currentEmo == 4 || currentEmo == 10);
    bool surprisedLike = (currentEmo == 6 || currentEmo == 11);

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
    } else if (a == ACC_WIZARD_HAT) {
      // Pointed brimmed Wizard Hat (x=40..88, y=0..10) + expression-reactive twinkling star
      oled.fillRect(40, 0, 48, 11, SSD1306_BLACK);
      oled.drawFastHLine(41, 10, 46, SSD1306_WHITE);
      oled.drawFastHLine(45, 9, 38, SSD1306_WHITE);
      oled.drawLine(50, 9, 64, 0, SSD1306_WHITE);
      oled.drawLine(78, 9, 64, 0, SSD1306_WHITE);
      uint32_t rate = (happyLike || surprisedLike) ? 140UL : 340UL;
      if (((nowMs / rate) & 1) == 0) {
        oled.drawFastHLine(62, 5, 5, SSD1306_WHITE);
        oled.drawFastVLine(64, 3, 5, SSD1306_WHITE);
      }
      if (rareVar) {
        oled.drawPixel(44, 4, SSD1306_WHITE);
        oled.drawPixel(84, 4, SSD1306_WHITE);
      }
    } else if (a == ACC_ANGEL_HALO) {
      // Floating glowing Angel Halo (x=48..80, y=1..6)
      int16_t bob = ((nowMs / 320) & 1) ? 0 : 1;
      oled.drawRoundRect(50, 1 + bob, 28, 5, 2, SSD1306_WHITE);
      if (happyLike || rareVar) {
        oled.drawPixel(46, 3 + bob, SSD1306_WHITE);
        oled.drawPixel(81, 3 + bob, SSD1306_WHITE);
      }
      if (rareVar && ((nowMs / 240) & 1) == 0) {
        oled.drawPixel(64, 0, SSD1306_WHITE);
      }
    } else if (a == ACC_DEVIL_HORNS) {
      // Curved Devil Horns above outer brows (x=26..38 & 90..101, y=1..10)
      int16_t tw = (fierceLike && ((nowMs / 180) & 1)) ? -1 : 0;
      oled.fillTriangle(30, 10, 38, 10, 28, 2 + tw, SSD1306_WHITE);
      oled.fillTriangle(90, 10, 98, 10, 100, 2 + tw, SSD1306_WHITE);
      if (rareVar && ((nowMs / 220) & 1) == 0) {
        oled.drawPixel(27, 1, SSD1306_WHITE);
        oled.drawPixel(101, 1, SSD1306_WHITE);
      }
    } else if (a == ACC_FLOWER_CROWN) {
      // 3-Blossom Flower Crown garland (x=34..94, y=1..8)
      oled.drawFastHLine(38, 7, 52, SSD1306_WHITE);
      static const int16_t FX[3] = { 44, 64, 84 };
      for (uint8_t k = 0; k < 3; k++) {
        int16_t r = (k == 1 && happyLike) ? 3 : 2;
        oled.drawCircle(FX[k], 4, r, SSD1306_WHITE);
        oled.drawPixel(FX[k], 4, SSD1306_WHITE);
      }
      if (rareVar && ((nowMs / 300) & 1) == 0) {
        oled.drawPixel(35, 3, SSD1306_WHITE);
        oled.drawPixel(93, 3, SSD1306_WHITE);
      }
    } else if (a == ACC_SPACE_HELMET) {
      // Open-center rounded Space Helmet visor arc (x=4..123, y=1..52) + blinking comm antenna
      oled.drawFastHLine(24, 1, 80, SSD1306_WHITE);
      oled.drawLine(24, 1, 8, 12, SSD1306_WHITE);
      oled.drawLine(104, 1, 120, 12, SSD1306_WHITE);
      oled.drawFastVLine(8, 12, 34, SSD1306_WHITE);
      oled.drawFastVLine(120, 12, 34, SSD1306_WHITE);
      oled.drawLine(8, 46, 20, 52, SSD1306_WHITE);
      oled.drawLine(120, 46, 108, 52, SSD1306_WHITE);
      // Comm antenna on right side
      oled.drawFastVLine(122, 6, 8, SSD1306_WHITE);
      uint32_t blinkMs = surprisedLike ? 140UL : 420UL;
      if (((nowMs / blinkMs) & 1) == 0) oled.fillCircle(122, 5, 1, SSD1306_WHITE);
      if (rareVar) oled.drawLine(13, 14, 18, 10, SSD1306_WHITE);
    } else if (a == ACC_BUTTERFLY_WINGS) {
      // Delicate outer-edge Butterfly Wings (x=1..13 & 114..126, y=22..44)
      uint32_t flapMs = happyLike ? 160UL : 340UL;
      int16_t flap = ((nowMs / flapMs) & 1) ? 0 : 2;
      oled.drawRoundRect(2 + flap, 22, 10 - flap, 10, 3, SSD1306_WHITE);
      oled.drawRoundRect(4 + flap, 33, 8 - flap, 9, 3, SSD1306_WHITE);
      oled.drawRoundRect(116, 22, 10 - flap, 10, 3, SSD1306_WHITE);
      oled.drawRoundRect(116, 33, 8 - flap, 9, 3, SSD1306_WHITE);
      if (rareVar && ((nowMs / 260) & 1) == 0) {
        oled.drawPixel(1, 20, SSD1306_WHITE);
        oled.drawPixel(126, 20, SSD1306_WHITE);
      }
    }
  }

  EvolutionMod::EvolutionModule*     evo_  = nullptr;
  PersonalityMod::PersonalityModule* pers_ = nullptr;
  CustomizationStorage               storage_;
  CustomizationBlob                  data_;
  FormsStorage                       formStorage_;
  FormBlob                           formData_;
  SecretEventEngine                  secrets_;
  uint8_t                            bondLevel_      = 0;
  uint8_t                            resonanceRank_  = 0;
  uint8_t                            bossesCleared_  = 0;
  uint8_t                            worldSecrets_   = 0;
  uint8_t                            achCount_       = 0;
  bool                               storyCh5Done_   = false;
  uint16_t                           cupsCompleted_  = 0;
  uint8_t                            platinumCount_  = 0;
  uint8_t                            focusAchTier_   = 0;
  uint8_t                            winterAchTier_  = 0;
  uint8_t                            bossAchTier_    = 0;
  uint8_t                            dimsDiscovered_ = 0;
  bool                               signalsReady_   = false;
};

} // namespace CustomMod
