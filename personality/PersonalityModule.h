#pragma once
#include <Arduino.h>
#include <string.h>
#include <time.h>
#include "PersonalityTypes.h"
#include "PersonalityStorage.h"

// ============================================================================
// personality/PersonalityModule.h
// DeskBuddy Evolution Phase 1 — Deep Local Personality AI & Memory Engine.
//
// Preserves 100% of v1.0 Phase 2 public API & behaviors while adding:
//   - Persistent memory of last played game, last defeated boss, key milestones
//   - Organic behavioral patterns derived from real user habits
//   - Returning-session recognition (both NTP epoch absence & offline idle)
//   - Evolution-stage & level scaled reactions (Baby < Buddy < Elite richness!)
//   - Rarity-tiered reaction library (Common / Uncommon / Rare) with anti-repeat
//     and strict cooldowns (100% local, deterministic, zero heap, zero cloud!)
// ============================================================================

namespace PersonalityMod {

class PersonalityModule {
public:
  using ChangeCb = void (*)(PersonalityType newType, PersonalityType prevType);

  void begin() {
    storage_.load(mem_);
    active_ = (PersonalityType)mem_.activeType;
    if (!isValidPersonality((int32_t)active_)) active_ = PERS_PLAYFUL;
    bootMs_ = millis();
    lastInteractionMs_ = bootMs_;
    Serial.printf("[PERS-AI] Loaded: %s | Trait=%s | LastGame=%u LastBoss=%u Rare=%u\n",
                  personalityName(active_), patternName(pattern()),
                  (unsigned)mem_.lastGameId, (unsigned)mem_.lastBossId,
                  (unsigned)mem_.rareCount);
  }

  void setChangeCallback(ChangeCb cb) { changeCb_ = cb; }

  // Switches personality immediately without restarting or awarding XP
  bool setPersonality(PersonalityType next, uint32_t nowMs) {
    if (!isValidPersonality((int32_t)next)) return false;
    PersonalityType prev = active_;
    active_          = next;
    mem_.activeType  = (uint8_t)next;
    storage_.markChanged(mem_, nowMs);
    if (prev != active_) {
      Serial.printf("[PERS-AI] Switched: %s -> %s\n",
                    personalityName(prev), personalityName(active_));
      if (changeCb_) changeCb_(active_, prev);
    }
    return true;
  }

  bool setPersonalityStrict(int32_t idx, uint32_t nowMs) {
    if (!isValidPersonality(idx)) {
      Serial.printf("[PERS-AI] Rejected invalid personality index %ld (valid: 0..3)\n", (long)idx);
      return false;
    }
    return setPersonality((PersonalityType)idx, nowMs);
  }

  void cycleNext(uint32_t nowMs) {
    setPersonality((PersonalityType)(((uint8_t)active_ + 1) % PERS_COUNT), nowMs);
  }

  // Called in loop() outside 60 FPS render: handles debounced NVS + NTP returning-session check
  bool service(uint32_t nowMs) {
    if (!epochReturnChecked_ && (nowMs - lastEpochPollMs_ >= 3000UL)) {
      lastEpochPollMs_ = nowMs;
      time_t nowSec = time(nullptr);
      if (nowSec > 1700000000L) { // Valid synced clock (>= Nov 2023)
        epochReturnChecked_ = true;
        uint32_t ep = (uint32_t)nowSec;
        if (mem_.lastSeenEpoch > 1700000000UL && ep > mem_.lastSeenEpoch) {
          uint32_t awaySec = ep - mem_.lastSeenEpoch;
          if (awaySec >= 1800UL) { // Away >= 30 minutes across sessions!
            triggerReturnGreeting(awaySec, nowMs);
          }
        }
        mem_.lastSeenEpoch = ep;
        // Only write epoch if shifted meaningfully (>= 15 min) to protect flash wear!
        if (lastSavedEpoch_ == 0 || (ep > lastSavedEpoch_ && (ep - lastSavedEpoch_) >= 900UL)) {
          lastSavedEpoch_ = ep;
          storage_.markChanged(mem_, nowMs);
        }
      }
    }
    return storage_.service(nowMs);
  }

  bool flushIfDirty(uint32_t nowMs) { return storage_.flushIfDirty(nowMs); }

  // --- Evolution & Bond Context Awareness (injected cleanly without circular header deps) ---
  void setEvolutionContext(uint8_t evoStage, uint16_t evoLevel) {
    evoStage_ = evoStage;
    evoLevel_ = evoLevel;
  }

  void setBondContext(uint8_t bondLevel) {
    bondLevel_ = bondLevel;
  }
  uint8_t bondLevel() const { return bondLevel_; }

  // --- Meaningful Memory Recorders (only mark dirty on meaningful milestones!) ---
  void rememberGame(bool is2P, uint8_t gameId, bool won, uint32_t nowMs) {
    mem_.lastGameId    = gameId;
    mem_.lastGameFlags = (uint8_t)((is2P ? 1U : 0U) | (won ? 2U : 0U));
    if (mem_.gameSessions < 65535) mem_.gameSessions++;
    if (won) {
      if (mem_.winStreak < 99) mem_.winStreak++;
      mem_.lossStreak = 0;
    } else {
      if (mem_.lossStreak < 99) mem_.lossStreak++;
      mem_.winStreak = 0;
    }
    recomputePattern();
    lastInteractionMs_ = nowMs;
    storage_.markChanged(mem_, nowMs);
  }

  void rememberBoss(uint8_t bossId, bool won, uint32_t nowMs) {
    if (won) {
      mem_.lastBossId = bossId;
      if (mem_.winStreak < 99) mem_.winStreak++;
      mem_.lossStreak = 0;
    } else {
      if (mem_.lossStreak < 99) mem_.lossStreak++;
      mem_.winStreak = 0;
    }
    if (mem_.gameSessions < 65535) mem_.gameSessions++;
    recomputePattern();
    lastInteractionMs_ = nowMs;
    storage_.markChanged(mem_, nowMs);
  }

  void rememberMilestone(uint8_t achId, uint32_t nowMs) {
    mem_.lastAchId = achId;
    lastInteractionMs_ = nowMs;
    storage_.markChanged(mem_, nowMs);
  }

  void rememberFocus(uint32_t nowMs) {
    if (mem_.focusSessions < 65535) mem_.focusSessions++;
    recomputePattern();
    lastInteractionMs_ = nowMs;
    storage_.markChanged(mem_, nowMs);
  }

  void rememberCuddle(uint32_t nowMs) {
    if (mem_.cuddleSessions < 65535) mem_.cuddleSessions++;
    recomputePattern();
    lastInteractionMs_ = nowMs;
    // Save cuddle pattern every 3 cuddles to minimize NVS wear!
    if ((mem_.cuddleSessions % 3U) == 0U) {
      storage_.markChanged(mem_, nowMs);
    }
  }

  void rememberWorldVisit(uint8_t areaId, uint32_t nowMs) {
    mem_.lastWorldArea = areaId;
    if (mem_.worldVisits < 65535) mem_.worldVisits++;
    recomputePattern();
    lastInteractionMs_ = nowMs;
    storage_.markChanged(mem_, nowMs);
  }

  // Offline & online returning-session recognition on physical interaction!
  bool noteUserActivity(uint32_t nowMs, bool allowIdleGreeting = true) {
    uint32_t idleMs = (nowMs > lastInteractionMs_) ? (nowMs - lastInteractionMs_) : 0;
    lastInteractionMs_ = nowMs;
    // Offline returning-session trigger after >= 120 seconds of inactivity!
    if (allowIdleGreeting && idleMs >= 120000UL && (nowMs - lastReturnToastMs_ >= 120000UL)) {
      triggerReturnGreeting(idleMs / 1000UL, nowMs);
      return true;
    }
    return false;
  }

  // Deterministic diagnostic trigger for returning-session & rare reaction tests
  PersonalityReaction testTriggerReturn(uint32_t awaySec, uint32_t nowMs) {
    return triggerReturnGreeting(awaySec, nowMs);
  }

  PersonalityReaction testTriggerRare(uint32_t nowMs) {
    lastRareMs_ = 0; // Allow immediate verification in CLI test
    return resolveRareSurprise(nowMs);
  }

  // --- Read-Only Queries (Zero Heap!) ---
  PersonalityType              active()  const { return active_; }
  BehaviorPattern              pattern() const { return (BehaviorPattern)(mem_.pattern % PAT_COUNT); }
  const PersonalityMemoryBlob& memory()  const { return mem_; }
  bool                         hasCaption(uint32_t nowMs) const {
    return caption_[0] != '\0' && (int32_t)(captionUntilMs_ - nowMs) > 0;
  }
  const char*                  activeCaption() const { return caption_; }

  PersonalitySnapshot snapshot() const {
    PersonalitySnapshot s;
    s.active        = active_;
    s.pattern       = pattern();
    s.lastGameId    = mem_.lastGameId;
    s.lastBossId    = mem_.lastBossId;
    s.lastAchId     = mem_.lastAchId;
    s.winStreak     = mem_.winStreak;
    s.rareCount     = mem_.rareCount;
    s.returnCount   = mem_.returnCount;
    s.dirty         = storage_.isDirty();
    s.nvsWriteCount = storage_.writeCount();
    return s;
  }

  PersonalityProfile profile() const {
    switch (active_) {
      case PERS_PLAYFUL:     return { 75,  false, EMO_HAPPY  };
      case PERS_FOCUSED:     return { 190, true,  EMO_NORMAL };
      case PERS_SLEEPY:      return { 210, true,  EMO_SLEEPY };
      case PERS_COMPETITIVE: return { 95,  false, EMO_COOL   };
      default:               return { 100, false, EMO_NORMAL };
    }
  }

  uint32_t scaleIdleDurationMs(uint32_t baseMs) const {
    uint32_t pct = profile().idleCadenceScalePct;
    uint32_t out = (baseMs * pct) / 100UL;
    return constrain(out, 2200UL, 14000UL);
  }

  const char* gameResultTag(bool won, bool newBest = false) const {
    if (won && mem_.winStreak >= 3 && active_ == PERS_COMPETITIVE) return "UNSTOPPABLE!!";
    if (!won && mem_.lossStreak >= 2 && active_ == PERS_COMPETITIVE) return "RUN IT BACK!";
    switch (active_) {
      case PERS_PLAYFUL:
        return newBest ? "WOO! NEW BEST!" : (won ? "SO FUN! YAY!" : "HEHE AGAIN!");
      case PERS_FOCUSED:
        return newBest ? "NEW BENCHMARK"  : (won ? "CLEAN RUN."   : "RECALIBRATE.");
      case PERS_SLEEPY:
        return newBest ? "DREAM RECORD.." : (won ? "COZY WIN.."   : "ZZZ.. NICE");
      case PERS_COMPETITIVE:
        return newBest ? "RECORD SMASHED" : (won ? "CRUSHED IT!"  : "REMATCH NOW!");
      default:
        return "";
    }
  }

  // Contextual reaction resolver — backward-compatible signature + rich AI scaling!
  PersonalityReaction react(PersonalityContext ctx, uint32_t nowMs, bool lateHour = false) {
    PersonalityReaction r;
    step_++;

    // 1. Check Rare Unexpected Reaction (strict 75s cooldown, only on idle/tap/home!)
    if ((ctx == PCTX_IDLE_TICK || ctx == PCTX_USER_TAP || ctx == PCTX_RETURN_HOME) &&
        (nowMs - lastRareMs_ >= 75000UL)) {
      uint32_t roll = ((nowMs / 37UL) ^ (step_ * 73UL) ^ (evoLevel_ * 19UL)) % 23UL;
      // Evolved Elite/Buddy bots trigger slightly richer surprise variety!
      uint32_t threshold = (evoStage_ >= 2) ? 2UL : 1UL;
      if (roll < threshold) {
        r = resolveRareSurprise(nowMs);
        setCaption(r.line, nowMs, 3000UL);
        return r;
      }
    }

    // 2. Extended Phase 1 Contexts (Boss, Milestones, Evolution, Returning, World)
    if (ctx == PCTX_BOSS_WIN || ctx == PCTX_BOSS_LOSE || ctx == PCTX_MILESTONE_ACH ||
        ctx == PCTX_EVOLUTION_UP || ctx == PCTX_SESSION_RETURN || ctx == PCTX_WORLD_DISCOVERY) {
      resolveExtendedContext(ctx, nowMs, r);
      if (r.line[0]) setCaption(r.line, nowMs, 2800UL);
      return r;
    }

    // 3. Uncommon Memory-Aware Reaction (25s cooldown; references last game/boss/pattern!)
    if ((ctx == PCTX_IDLE_TICK || ctx == PCTX_RETURN_HOME || ctx == PCTX_USER_TAP) &&
        (nowMs - lastMemoryLineMs_ >= 25000UL) &&
        (mem_.lastGameId != 0xFF || mem_.lastBossId != 0xFF || evoStage_ >= 1)) {
      if ((step_ % 3U) == 0U) {
        lastMemoryLineMs_ = nowMs;
        resolveMemoryReaction(nowMs, r);
        if (r.line[0]) setCaption(r.line, nowMs, 2700UL);
        return r;
      }
    }

    // 4. Core Personality Baseline Reactions (preserved from Phase 2 + Evolution polish)
    switch (active_) {
      case PERS_PLAYFUL:     resolvePlayful(ctx, lateHour, r); break;
      case PERS_FOCUSED:     resolveFocused(ctx, lateHour, r); break;
      case PERS_SLEEPY:      resolveSleepy(ctx, lateHour, r);  break;
      case PERS_COMPETITIVE: resolveCompetitive(ctx, lateHour, r); break;
      default:               resolvePlayful(ctx, lateHour, r); break;
    }

    // Evolution & Bond richness: higher Bond levels add varied affectionate reactions (anti-repetition!)
    if (!r.line[0] && bondLevel_ >= 1 && (uint32_t)(nowMs - lastBondLineMs_) >= 18000UL &&
        (ctx == PCTX_USER_CUDDLE || ctx == PCTX_RETURN_HOME || ctx == PCTX_SESSION_RETURN ||
         ctx == PCTX_IDLE_TICK || ctx == PCTX_WORLD_DISCOVERY || ctx == PCTX_MILESTONE_ACH)) {
      static const char* const BOND_LINES_L1[] = { "Hey pal!", "Glad ur here", "Nice vibes!" };
      static const char* const BOND_LINES_L2[] = { "Trusted bud!", "Always ready", "Best duo!" };
      static const char* const BOND_LINES_L3[] = { "Close friend", "My favorite!", "Heart synced" };
      static const char* const BOND_LINES_L4[] = { "Soulmate!", "Legacy bond*", "Forever pal!" };
      const char* const* tbl = (bondLevel_ >= 4) ? BOND_LINES_L4 :
                               (bondLevel_ == 3) ? BOND_LINES_L3 :
                               (bondLevel_ == 2) ? BOND_LINES_L2 : BOND_LINES_L1;
      uint8_t pick = (bondStep_++) % 3U;
      snprintf(r.line, sizeof(r.line), "%s", tbl[pick]);
      if (bondLevel_ >= 3 && (ctx == PCTX_USER_CUDDLE || ctx == PCTX_RETURN_HOME)) {
        r.emotion = (pick == 0) ? EMO_LOVE : ((pick == 1) ? EMO_STARRY : EMO_HAPPY);
      }
      lastBondLineMs_ = nowMs;
      setCaption(r.line, nowMs, 2500UL);
    } else if (!r.line[0] && evoStage_ >= 1 && r.tag && r.tag[0] &&
        (ctx == PCTX_GAME_WIN || ctx == PCTX_GAME_HIGHSCORE || ctx == PCTX_FOCUS_DONE)) {
      snprintf(r.line, sizeof(r.line), "%s%s", (evoStage_ >= 2) ? "* " : "", r.tag);
      setCaption(r.line, nowMs, 2400UL);
    }
    return r;
  }

  void queueHomeReaction(const PersonalityReaction& r) {
    pendingHome_    = r;
    hasPendingHome_ = true;
    if (r.line[0]) setCaption(r.line, millis(), 3000UL);
  }

  bool consumeHomeReaction(PersonalityReaction& out) {
    if (!hasPendingHome_) return false;
    out             = pendingHome_;
    hasPendingHome_ = false;
    return true;
  }

  void setCaption(const char* text, uint32_t nowMs, uint32_t durMs = 2600UL) {
    if (!text || !text[0]) return;
    strncpy(caption_, text, sizeof(caption_) - 1);
    caption_[sizeof(caption_) - 1] = '\0';
    captionUntilMs_ = nowMs + durMs;
  }

  // Zero-heap OLED caption pill for Home screen AI voice/thought
  void drawCaptionIfActive(Adafruit_SSD1306& oled, uint32_t nowMs) const {
    if (!hasCaption(nowMs)) return;
    oled.fillRect(0, 54, 128, 10, SSD1306_BLACK);
    oled.drawFastHLine(0, 54, 128, SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(3, 56);
    oled.print(caption_);
  }

  static const char* shortGameLabel(uint8_t id, bool is2P) {
    if (id == 0xFF) return "None";
    if (is2P) {
      static const char* const G2[] = {"Reflex2P","TugWar","Beat2P","DJClash","Pong2P","Hockey","Volley","Tennis2P"};
      return G2[id % 8];
    }
    static const char* const G1[] = {"Flappy","Dino","Pong","Snake","Breakout","Blaster","Meteor","Reflex","DJBeat","Tennis","Memory"};
    return G1[id % 11];
  }

  static const char* shortBossLabel(uint8_t id) {
    if (id == 0xFF) return "None";
    static const char* const B[] = {"Glitch Bug","Frost Golem","Mega DJ"};
    return B[id % 3];
  }

private:
  void recomputePattern() {
    uint16_t g = mem_.gameSessions;
    uint16_t f = mem_.focusSessions * 2U;
    uint16_t c = mem_.cuddleSessions;
    uint16_t w = mem_.worldVisits * 2U;
    BehaviorPattern best = PAT_BALANCED;
    uint16_t top = 3; // Need at least a few real sessions before specializing!
    if (g > top) { top = g; best = PAT_GAMER; }
    if (f > top) { top = f; best = PAT_ZEN_FOCUS; }
    if (c > top) { top = c; best = PAT_CUDDLE_PAL; }
    if (w > top) { top = w; best = PAT_EXPLORER; }
    mem_.pattern = (uint8_t)best;
  }

  PersonalityReaction triggerReturnGreeting(uint32_t awaySec, uint32_t nowMs) {
    lastReturnToastMs_ = nowMs;
    if (mem_.returnCount < 65535) mem_.returnCount++;
    storage_.markChanged(mem_, nowMs);

    PersonalityReaction r;
    r.rarity = RARITY_UNCOMMON;
    r.holdMs = 3400;
    if (active_ == PERS_PLAYFUL) {
      r.emotion = EMO_STARRY; r.sfx = SFX_HAPPY; r.tag = "Missed u!";
      snprintf(r.line, sizeof(r.line), awaySec >= 3600 ? "Missed u! Play?" : "Yay u r back!");
    } else if (active_ == PERS_FOCUSED) {
      r.emotion = EMO_COOL; r.sfx = SFX_MENU_TICK; r.tag = "Welcome";
      snprintf(r.line, sizeof(r.line), "Session resumed.");
    } else if (active_ == PERS_SLEEPY) {
      r.emotion = EMO_SLEEPY; r.sfx = SFX_SLEEPY; r.tag = "Yawn..";
      snprintf(r.line, sizeof(r.line), "Oh.. hi again..");
    } else {
      r.emotion = EMO_COOL; r.sfx = SFX_SCORE; r.tag = "Back!";
      snprintf(r.line, sizeof(r.line), "Ready 4 round 2?");
    }
    queueHomeReaction(r);
    Serial.printf("[PERS-AI] Returning session (away=%lus, count=%u) -> '%s'\n",
                  (unsigned long)awaySec, (unsigned)mem_.returnCount, r.line);
    return r;
  }

  PersonalityReaction resolveRareSurprise(uint32_t nowMs) {
    lastRareMs_ = nowMs;
    if (mem_.rareCount < 65535) mem_.rareCount++;
    storage_.markChanged(mem_, nowMs);

    PersonalityReaction r;
    r.rarity = RARITY_RARE;
    r.holdMs = 3400;
    uint8_t pick = (uint8_t)((mem_.rareCount + (uint8_t)active_ + evoStage_) % 5U);
    if (pick == lastRareIdx_) pick = (pick + 1U) % 5U;
    lastRareIdx_ = pick;

    switch (pick) {
      case 0:
        r.emotion = EMO_STARRY; r.sfx = SFX_SURPRISED; r.tag = "RARE!";
        snprintf(r.line, sizeof(r.line), evoStage_ >= 2 ? "*Elite Sparkle!*" : "*Tiny Beep!*");
        break;
      case 1:
        r.emotion = EMO_DIZZY; r.sfx = SFX_DIZZY; r.tag = "Glitch?";
        snprintf(r.line, sizeof(r.line), "*happy glitch!*");
        break;
      case 2:
        r.emotion = EMO_LOVE; r.sfx = SFX_LOVE_PURR; r.tag = "Bestie";
        snprintf(r.line, sizeof(r.line), "Best desk buddy!");
        break;
      case 3:
        r.emotion = EMO_COOL; r.sfx = SFX_SCORE; r.tag = "Secret";
        snprintf(r.line, sizeof(r.line), "Trait:%s", patternName(pattern()));
        break;
      default:
        r.emotion = EMO_WINK; r.sfx = SFX_HAPPY; r.tag = "Lucky";
        snprintf(r.line, sizeof(r.line), (mem_.lastBossId != 0xFF) ? "Boss slayer!" : "Explore world?");
        break;
    }
    Serial.printf("[PERS-AI] RARE reaction #%u (%s): '%s'\n",
                  (unsigned)mem_.rareCount, personalityName(active_), r.line);
    return r;
  }

  void resolveMemoryReaction(uint32_t nowMs, PersonalityReaction& r) {
    (void)nowMs;
    r.rarity = RARITY_UNCOMMON;
    r.holdMs = 3000;
    uint8_t mode = (step_ / 3U) % 3U;

    if (mode == 0 && mem_.lastGameId != 0xFF) {
      bool is2P = (mem_.lastGameFlags & 1U) != 0;
      bool won  = (mem_.lastGameFlags & 2U) != 0;
      const char* gn = shortGameLabel(mem_.lastGameId, is2P);
      if (active_ == PERS_COMPETITIVE) {
        r.emotion = won ? EMO_STARRY : EMO_ANGRY;
        snprintf(r.line, sizeof(r.line), won ? "Own %s!" : "Rematch %s!", gn);
      } else if (active_ == PERS_SLEEPY) {
        r.emotion = EMO_SLEEPY;
        snprintf(r.line, sizeof(r.line), "Dreaming %s..", gn);
      } else {
        r.emotion = EMO_HAPPY;
        snprintf(r.line, sizeof(r.line), "Fun %s run!", gn);
      }
      r.tag = "Memory";
      return;
    }
    if (mode == 1 && mem_.lastBossId != 0xFF) {
      r.emotion = (active_ == PERS_SLEEPY) ? EMO_HAPPY : EMO_COOL;
      snprintf(r.line, sizeof(r.line), "Beat %s!", shortBossLabel(mem_.lastBossId));
      r.tag = "BossMem";
      return;
    }
    // Evolution & Trait reflection
    r.emotion = (evoStage_ >= 2) ? EMO_STARRY : profile().defaultHomeEmotion;
    if (evoStage_ >= 2) snprintf(r.line, sizeof(r.line), "Elite L%u %s", (unsigned)evoLevel_, patternName(pattern()));
    else if (evoStage_ == 1) snprintf(r.line, sizeof(r.line), "Buddy L%u vibe", (unsigned)evoLevel_);
    else snprintf(r.line, sizeof(r.line), "Growing L%u!", (unsigned)evoLevel_);
    r.tag = "Trait";
  }

  void resolveExtendedContext(PersonalityContext ctx, uint32_t nowMs, PersonalityReaction& r) {
    (void)nowMs;
    r.rarity = RARITY_UNCOMMON;
    r.holdMs = 3200;
    if (ctx == PCTX_BOSS_WIN) {
      r.emotion = EMO_STARRY; r.sfx = SFX_WIN; r.tag = "BOSS W!";
      snprintf(r.line, sizeof(r.line), (active_ == PERS_COMPETITIVE) ? "BOSS CRUSHED!" : "We beat %s!",
               shortBossLabel(mem_.lastBossId));
    } else if (ctx == PCTX_BOSS_LOSE) {
      r.emotion = (active_ == PERS_COMPETITIVE) ? EMO_ANGRY : EMO_WINK;
      r.sfx = SFX_ANNOYED; r.tag = "Rematch";
      snprintf(r.line, sizeof(r.line), (active_ == PERS_FOCUSED) ? "Analyze boss." : "Next try wins!");
    } else if (ctx == PCTX_MILESTONE_ACH) {
      r.emotion = EMO_STARRY; r.sfx = SFX_WIN; r.tag = "Badge!";
      snprintf(r.line, sizeof(r.line), (evoStage_ >= 2) ? "*Elite Milestone!*" : "New badge yay!");
    } else if (ctx == PCTX_EVOLUTION_UP) {
      r.emotion = EMO_STARRY; r.sfx = SFX_WIN; r.tag = "EVOLVED!";
      snprintf(r.line, sizeof(r.line), "Evolved L%u!", (unsigned)evoLevel_);
    } else if (ctx == PCTX_WORLD_DISCOVERY) {
      r.emotion = EMO_SURPRISED; r.sfx = SFX_WIN; r.tag = "Secret!";
      snprintf(r.line, sizeof(r.line), "World secret!");
    } else {
      r.emotion = EMO_HAPPY; r.tag = "Back!";
      snprintf(r.line, sizeof(r.line), "Welcome back!");
    }
  }

  void resolvePlayful(PersonalityContext ctx, bool lateHour, PersonalityReaction& r) {
    static const Emotion PLAY_EMOS[] = { EMO_HAPPY, EMO_WINK, EMO_STARRY, EMO_SURPRISED, EMO_LOVE };
    static const ActivityScene PLAY_SCENES[] = {
      SCENE_PARTY, SCENE_DANCING_ROBOT, SCENE_ROCKET, SCENE_DJ_PARTY, SCENE_PIZZA, SCENE_RETRO_GAME
    };
    switch (ctx) {
      case PCTX_IDLE_TICK:
        if ((step_ % 2) == 0) {
          r.preferScene = true;
          r.scene       = PLAY_SCENES[(step_ / 2) % (sizeof(PLAY_SCENES) / sizeof(PLAY_SCENES[0]))];
          r.holdMs      = 3600;
        } else {
          r.emotion     = PLAY_EMOS[step_ % (sizeof(PLAY_EMOS) / sizeof(PLAY_EMOS[0]))];
          r.holdMs      = 2800;
        }
        r.tag = "Play!";
        break;
      case PCTX_USER_TAP:
        r.emotion = PLAY_EMOS[step_ % 4]; r.sfx = SFX_HAPPY; r.holdMs = 2600; r.tag = "Yay!"; break;
      case PCTX_USER_CUDDLE:
        r.emotion = EMO_LOVE; r.sfx = SFX_LOVE_PURR; r.holdMs = 0; r.tag = "Hehe <3"; break;
      case PCTX_GAME_ENTER:
        r.emotion = EMO_STARRY; r.sfx = SFX_HAPPY; r.holdMs = 1800; r.tag = "Let's go!"; break;
      case PCTX_GAME_WIN:
      case PCTX_GAME_HIGHSCORE:
        r.emotion = EMO_STARRY; r.sfx = SFX_WIN; r.holdMs = 3200; r.tag = "Woohoo!"; break;
      case PCTX_GAME_LOSE:
        r.emotion = EMO_WINK; r.sfx = SFX_SURPRISED; r.holdMs = 2400; r.tag = "Again!"; break;
      case PCTX_FOCUS_START:
        r.emotion = EMO_HAPPY; r.sfx = SFX_MENU_SELECT; r.holdMs = 1800; r.tag = "You got it!"; break;
      case PCTX_FOCUS_DONE:
        r.emotion = EMO_STARRY; r.sfx = SFX_HAPPY; r.holdMs = 3000; r.tag = "Break time!"; break;
      case PCTX_LATE_HOUR:
        r.emotion = lateHour ? EMO_SLEEPY : EMO_WINK; r.holdMs = 3000; r.tag = "Night fun"; break;
      case PCTX_RETURN_HOME:
      default:
        r.emotion = EMO_HAPPY; r.holdMs = 1600; r.tag = "Hi!"; break;
    }
  }

  void resolveFocused(PersonalityContext ctx, bool lateHour, PersonalityReaction& r) {
    (void)lateHour;
    static const ActivityScene FOCUS_SCENES[] = {
      SCENE_READING, SCENE_MEDITATE, SCENE_COFFEE, SCENE_HACKER
    };
    switch (ctx) {
      case PCTX_IDLE_TICK:
        if ((step_ % 3) == 0) {
          r.preferScene = true;
          r.scene       = FOCUS_SCENES[(step_ / 3) % (sizeof(FOCUS_SCENES) / sizeof(FOCUS_SCENES[0]))];
          r.holdMs      = 6500;
        } else {
          r.emotion     = ((step_ % 2) == 0) ? EMO_NORMAL : EMO_COOL;
          r.holdMs      = 7200;
        }
        r.tag = "Focus";
        break;
      case PCTX_USER_TAP:
        r.emotion = ((step_ % 2) == 0) ? EMO_COOL : EMO_NORMAL; r.sfx = SFX_MENU_TICK; r.holdMs = 1600; r.tag = "Noted."; break;
      case PCTX_USER_CUDDLE:
        r.emotion = EMO_HAPPY; r.sfx = SFX_MENU_TICK; r.holdMs = 0; r.tag = "Calm"; break;
      case PCTX_GAME_ENTER:
        r.emotion = EMO_COOL; r.sfx = SFX_MENU_TICK; r.holdMs = 1400; r.tag = "Locked in"; break;
      case PCTX_GAME_WIN:
      case PCTX_GAME_HIGHSCORE:
        r.emotion = EMO_COOL; r.sfx = SFX_SCORE; r.holdMs = 2400; r.tag = "Clean win"; break;
      case PCTX_GAME_LOSE:
        r.emotion = EMO_NORMAL; r.sfx = SFX_MENU_TICK; r.holdMs = 1800; r.tag = "Retry."; break;
      case PCTX_FOCUS_START:
        r.emotion = EMO_COOL; r.sfx = SFX_MENU_TICK; r.holdMs = 2200; r.tag = "Deep work"; break;
      case PCTX_FOCUS_DONE:
        r.emotion = EMO_HAPPY; r.sfx = SFX_SCORE; r.holdMs = 2800; r.tag = "Complete"; break;
      case PCTX_RETURN_HOME:
      default:
        r.emotion = EMO_NORMAL; r.holdMs = 0; r.tag = "Ready"; break;
    }
  }

  void resolveSleepy(PersonalityContext ctx, bool lateHour, PersonalityReaction& r) {
    static const ActivityScene SLEEPY_SCENES[] = {
      SCENE_NIGHT_SLEEP, SCENE_RAINY, SCENE_OCEAN_WAVE, SCENE_SHOOTING_STARS, SCENE_COFFEE
    };
    switch (ctx) {
      case PCTX_IDLE_TICK:
        if (lateHour && (step_ % 2) == 0) {
          r.preferScene = true; r.scene = SCENE_NIGHT_SLEEP; r.holdMs = 8000;
        } else if ((step_ % 3) == 0) {
          r.preferScene = true;
          r.scene       = SLEEPY_SCENES[(step_ / 3) % (sizeof(SLEEPY_SCENES) / sizeof(SLEEPY_SCENES[0]))];
          r.holdMs      = 7200;
        } else {
          r.emotion     = ((step_ % 4) == 1) ? EMO_SHY : EMO_SLEEPY;
          r.holdMs      = 7500;
        }
        r.tag = "Zzz..";
        break;
      case PCTX_USER_TAP:
        r.emotion = ((step_ % 3) == 0) ? EMO_SURPRISED : EMO_SLEEPY; r.sfx = SFX_SLEEPY; r.holdMs = 2000; r.tag = "Mmh.."; break;
      case PCTX_USER_CUDDLE:
        r.emotion = EMO_LOVE; r.sfx = SFX_SLEEPY; r.holdMs = 0; r.tag = "Cozy.."; break;
      case PCTX_GAME_ENTER:
        r.emotion = EMO_SLEEPY; r.sfx = SFX_SLEEPY; r.holdMs = 1600; r.tag = "One try.."; break;
      case PCTX_GAME_WIN:
      case PCTX_GAME_HIGHSCORE:
        r.emotion = EMO_HAPPY; r.sfx = SFX_HAPPY; r.holdMs = 2600; r.tag = "Nap win.."; break;
      case PCTX_GAME_LOSE:
        r.emotion = EMO_SLEEPY; r.sfx = SFX_SLEEPY; r.holdMs = 2400; r.tag = "Zzz.. ok"; break;
      case PCTX_FOCUS_START:
        r.emotion = EMO_SLEEPY; r.sfx = SFX_MENU_TICK; r.holdMs = 1800; r.tag = "Slow pace"; break;
      case PCTX_FOCUS_DONE:
        r.emotion = EMO_SLEEPY; r.sfx = SFX_SLEEPY; r.holdMs = 3000; r.tag = "Rest now"; break;
      case PCTX_RETURN_HOME:
      default:
        r.emotion = EMO_SLEEPY; r.holdMs = 0; r.tag = "Zzz"; break;
    }
  }

  void resolveCompetitive(PersonalityContext ctx, bool lateHour, PersonalityReaction& r) {
    (void)lateHour;
    static const ActivityScene COMP_SCENES[] = {
      SCENE_GAMER, SCENE_WORKOUT, SCENE_RETRO_GAME, SCENE_LASER_PULSE, SCENE_EQ_WAVE
    };
    static const Emotion COMP_EMOS[] = { EMO_COOL, EMO_STARRY, EMO_SUSPICIOUS };
    switch (ctx) {
      case PCTX_IDLE_TICK:
        if ((step_ % 2) == 0) {
          r.preferScene = true;
          r.scene       = COMP_SCENES[(step_ / 2) % (sizeof(COMP_SCENES) / sizeof(COMP_SCENES[0]))];
          r.holdMs      = 4200;
        } else {
          r.emotion     = COMP_EMOS[step_ % (sizeof(COMP_EMOS) / sizeof(COMP_EMOS[0]))];
          r.holdMs      = 3400;
        }
        r.tag = "Hype!";
        break;
      case PCTX_USER_TAP:
        r.emotion = ((step_ % 2) == 0) ? EMO_COOL : EMO_STARRY; r.sfx = SFX_SCORE; r.holdMs = 2200; r.tag = "Ready!"; break;
      case PCTX_USER_CUDDLE:
        r.emotion = EMO_COOL; r.sfx = SFX_HAPPY; r.holdMs = 0; r.tag = "GG!"; break;
      case PCTX_GAME_ENTER:
        r.emotion = EMO_COOL; r.sfx = SFX_SCORE; r.holdMs = 1600; r.tag = "GAME ON!"; break;
      case PCTX_GAME_WIN:
        r.emotion = EMO_STARRY; r.sfx = SFX_WIN; r.holdMs = 3600; r.tag = "CRUSHED!"; break;
      case PCTX_GAME_HIGHSCORE:
        r.emotion = EMO_STARRY; r.sfx = SFX_WIN; r.holdMs = 4000; r.tag = "RECORD!"; break;
      case PCTX_GAME_LOSE:
        r.emotion = EMO_ANGRY; r.sfx = SFX_ANNOYED; r.holdMs = 3000; r.tag = "REMATCH!"; break;
      case PCTX_FOCUS_START:
        r.emotion = EMO_COOL; r.sfx = SFX_SCORE; r.holdMs = 1800; r.tag = "Beat clock"; break;
      case PCTX_FOCUS_DONE:
        r.emotion = EMO_STARRY; r.sfx = SFX_WIN; r.holdMs = 3200; r.tag = "Session W!"; break;
      case PCTX_RETURN_HOME:
      default:
        r.emotion = EMO_COOL; r.holdMs = 1600; r.tag = "Let's win"; break;
    }
  }

  PersonalityStorage    storage_;
  PersonalityMemoryBlob mem_;
  ChangeCb              changeCb_           = nullptr;
  PersonalityType       active_             = PERS_PLAYFUL;
  uint8_t               step_               = 0;
  uint8_t               evoStage_           = 0;
  uint16_t              evoLevel_           = 1;
  uint8_t               bondLevel_          = 0;
  uint8_t               bondStep_           = 0;
  uint32_t              lastBondLineMs_     = 0;
  uint8_t               lastRareIdx_        = 255;
  uint32_t              bootMs_             = 0;
  uint32_t              lastInteractionMs_  = 0;
  uint32_t              lastRareMs_         = 0;
  uint32_t              lastMemoryLineMs_   = 0;
  uint32_t              lastReturnToastMs_  = 0;
  uint32_t              lastEpochPollMs_    = 0;
  uint32_t              lastSavedEpoch_     = 0;
  bool                  epochReturnChecked_ = false;
  PersonalityReaction   pendingHome_;
  bool                  hasPendingHome_     = false;
  char                  caption_[28]        = "";
  uint32_t              captionUntilMs_     = 0;
};

} // namespace PersonalityMod
