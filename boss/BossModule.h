#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>
#include "BossTypes.h"
#include "BossStorage.h"
#include "../config.h"
#include "../input.h"
#include "../sound.h"
#include "../evolution/EvolutionModule.h"
#include "../personality/PersonalityModule.h"
#include "../progression/ProgressionModule.h"

// ============================================================================
// boss/BossModule.h
// DeskBuddy v1.0 Phase 6 — Complete 60 FPS Playable Boss Battles Engine!
//
// Existing Hardware Controls ONLY (ZERO extra buttons or GPIOs):
//   - Boss Hub    : GPIO4 Tap = Next Boss/Ending | GPIO4 Hold = Challenge | GPIO5 Short = Back
//   - Intro       : Auto-starts in 2.2s (GPIO4 Tap skips intro)
//   - Battle      : GPIO4 Tap = Laser Strike! | GPIO5 Short = Plasma Shield / Perfect Parry!
//                   (Touch-only fallback: GPIO4 Hold 240-620ms also raises Shield!)
//                   Hold GPIO4 or GPIO5 >= 800ms = Non-blocking Exit to Boss Hub
//   - Victory/Def : GPIO4 Tap = Next/Rematch | GPIO5 Short or Hold = Boss Hub
//
// Zero heap allocations inside update/render; strict duplicate-reward guards;
// centralized XP exclusively via EvolutionModule::awardXp()!
// ============================================================================

namespace BossMod {

class BossModule {
public:
  using BossResultCb = void (*)(bool won);

  void setResultCallback(BossResultCb cb) { resultCb_ = cb; }

  void begin(SoundEngine* sfx,
             EvolutionMod::EvolutionModule* evo,
             PersonalityMod::PersonalityModule* pers,
             ProgressionMod::ProgressionModule* prog) {
    sfx_  = sfx;
    evo_  = evo;
    pers_ = pers;
    prog_ = prog;
    storage_.load(data_);
    Serial.printf("[BOSS] Loaded: cleared=%u/3 wins=%u attempts=%u combo=%u title='%s'\n",
                  (unsigned)countClearedBits(data_.defeatedMask),
                  (unsigned)data_.totalWins,
                  (unsigned)data_.totalAttempts,
                  (unsigned)data_.bestCombo,
                  rankTitleForMask(data_.defeatedMask));
  }

  void service(uint32_t nowMs) { storage_.service(nowMs); }
  bool flushIfDirty(uint32_t nowMs) { return storage_.flushIfDirty(nowMs); }

  void enterHub() {
    phase_   = BPHASE_SELECT;
    hubSel_  = 0;
    phaseMs_ = millis();
  }

  bool isBossUnlocked(BossId id) const {
    if (id == BOSS_GLITCH_BUG) return true;
    EvolutionMod::EvolutionStage st = evo_ ? evo_->stage() : EvolutionMod::EVO_BABY;
    if (id == BOSS_FROST_GOLEM) {
      return ((data_.defeatedMask & (1U << BOSS_GLITCH_BUG)) != 0) || (st >= EvolutionMod::EVO_BUDDY);
    }
    if (id == BOSS_MEGA_DJ) {
      return ((data_.defeatedMask & (1U << BOSS_FROST_GOLEM)) != 0) || (st >= EvolutionMod::EVO_ELITE);
    }
    return false;
  }

  uint8_t unlockedMask() const {
    uint8_t m = 0;
    for (uint8_t i = 0; i < BOSS_COUNT; i++) {
      if (isBossUnlocked((BossId)i)) m |= (1U << i);
    }
    return m;
  }

  bool startBossStrict(int32_t rawIdx, uint32_t nowMs) {
    if (!isValidBossId(rawIdx)) return false;
    BossId id = (BossId)rawIdx;
    if (!isBossUnlocked(id)) return false;

    activeBoss_          = id;
    hubSel_              = (uint8_t)id;
    phase_               = BPHASE_INTRO;
    phaseMs_             = nowMs;
    paused_              = false;
    pauseSel_            = 0;
    chordArmed_          = false;
    battleRewardClaimed_ = false;
    lastXpAwarded_       = 0;
    wasFirstClear_       = false;
    battleId_++;

    // Initialize battle actors cleanly (zero heap)
    const BossDef& def   = BOSS_DEFS[(uint8_t)id];
    bossMaxHp_           = def.maxHp;
    bossHp_              = def.maxHp;
    playerHp_            = PLAYER_MAX_HP;
    combo_               = 0;
    maxBattleCombo_      = 0;
    enraged_             = false;
    enrageBannerUntil_   = 0;
    shieldUntilMs_       = 0;
    shieldCooldownUntil_ = 0;
    playerHurtUntil_     = 0;
    bossHurtUntil_       = 0;
    parryFlashUntil_     = 0;
    touchShieldArmed_    = false;
    telegraphActive_     = false;
    telegraphEndMs_      = 0;
    nextAttackMs_        = nowMs + 2900UL;
    battleStartMs_       = 0;
    clearSec_            = 0;
    dmgPopupVal_         = 0;
    dmgPopupUntil_       = 0;
    for (uint8_t i = 0; i < MAX_PROJS; i++) projs_[i].active = false;
    for (uint8_t i = 0; i < MAX_SHOTS; i++) shots_[i].active = false;

    data_.totalAttempts++;
    storage_.markChanged(data_, nowMs, false);
    if (sfx_) sfx_->play(SFX_SURPRISED);
    Serial.printf("[BOSS] Start #%u '%s' (HP=%u, battleId=%lu)\n",
                  (unsigned)id, def.name, (unsigned)def.maxHp, (unsigned long)battleId_);
    return true;
  }

  // Diagnostic / CLI safe victory & defeat triggers (respects strict single-claim guard!)
  bool debugForceVictory(int32_t rawIdx, uint32_t nowMs) {
    if (!startBossStrict(rawIdx, nowMs)) return false;
    battleStartMs_ = (nowMs > 12000UL) ? (nowMs - 12000UL) : 1000UL;
    combo_         = 4;
    maxBattleCombo_= 4;
    bossHp_        = 0;
    completeVictory(nowMs);
    return true;
  }

  bool debugForceDefeat(uint32_t nowMs) {
    if (phase_ != BPHASE_BATTLE && phase_ != BPHASE_INTRO) {
      startBossStrict(0, nowMs);
    }
    playerHp_ = 0;
    completeDefeat(nowMs);
    return true;
  }

  BossPhase activePhase() const { return phase_; }
  BossId    activeBoss()  const { return activeBoss_; }
  bool      inCombat()    const { return phase_ == BPHASE_INTRO || phase_ == BPHASE_BATTLE; }
  bool      isPaused()    const { return paused_ && phase_ == BPHASE_BATTLE; }
  void      pause()       { if (phase_ == BPHASE_BATTLE && !paused_) { paused_ = true; pauseSel_ = 0; if (sfx_) sfx_->play(SFX_MENU_TICK); } }
  void      resume()      { if (paused_) { paused_ = false; if (sfx_) sfx_->play(SFX_MENU_SELECT); } }
  void      restartActive(uint32_t nowMs) { paused_ = false; startBossStrict((int32_t)activeBoss_, nowMs); }
  void      exitToHub()   { paused_ = false; enterHub(); }

  BossSnapshot snapshot() const {
    BossSnapshot s;
    s.defeatedMask   = data_.defeatedMask;
    s.clearedCount   = countClearedBits(data_.defeatedMask);
    s.unlockedMask   = unlockedMask();
    s.totalAttempts  = data_.totalAttempts;
    s.totalWins      = data_.totalWins;
    s.bestCombo      = data_.bestCombo;
    s.endingUnlocked = (s.clearedCount >= BOSS_COUNT);
    s.dirty          = storage_.isDirty();
    s.nvsWriteCount  = storage_.writeCount();
    return s;
  }

  // Fixed-buffer JSON for GET /api/boss (zero heap, verified untruncated!)
  int formatBossJson(char* buf, size_t cap) const {
    BossSnapshot s = snapshot();
    return snprintf(buf, cap,
      "{\"title\":\"%s\",\"cleared\":%u,\"total\":%u,\"defMask\":%u,\"unlMask\":%u,"
      "\"wins\":%u,\"att\":%u,\"combo\":%u,\"ending\":%s,\"phase\":%u,"
      "\"bosses\":["
      "{\"i\":0,\"n\":\"%s\",\"t\":\"%s\",\"hp\":%u,\"xp\":%u,\"u\":%u,\"c\":%u,\"s\":%u},"
      "{\"i\":1,\"n\":\"%s\",\"t\":\"%s\",\"hp\":%u,\"xp\":%u,\"u\":%u,\"c\":%u,\"s\":%u},"
      "{\"i\":2,\"n\":\"%s\",\"t\":\"%s\",\"hp\":%u,\"xp\":%u,\"u\":%u,\"c\":%u,\"s\":%u}"
      "]}",
      rankTitleForMask(s.defeatedMask), (unsigned)s.clearedCount, (unsigned)BOSS_COUNT,
      (unsigned)s.defeatedMask, (unsigned)s.unlockedMask,
      (unsigned)s.totalWins, (unsigned)s.totalAttempts, (unsigned)s.bestCombo,
      s.endingUnlocked ? "true" : "false", (unsigned)phase_,
      BOSS_DEFS[0].name, BOSS_DEFS[0].tagline, (unsigned)BOSS_DEFS[0].maxHp, (unsigned)BOSS_DEFS[0].firstClearXp,
      (s.unlockedMask & 1) ? 1U : 0U, (s.defeatedMask & 1) ? 1U : 0U, (unsigned)data_.bestTimeSec[0],
      BOSS_DEFS[1].name, BOSS_DEFS[1].tagline, (unsigned)BOSS_DEFS[1].maxHp, (unsigned)BOSS_DEFS[1].firstClearXp,
      (s.unlockedMask & 2) ? 1U : 0U, (s.defeatedMask & 2) ? 1U : 0U, (unsigned)data_.bestTimeSec[1],
      BOSS_DEFS[2].name, BOSS_DEFS[2].tagline, (unsigned)BOSS_DEFS[2].maxHp, (unsigned)BOSS_DEFS[2].firstClearXp,
      (s.unlockedMask & 4) ? 1U : 0U, (s.defeatedMask & 4) ? 1U : 0U, (unsigned)data_.bestTimeSec[2]
    );
  }

  // Main 60 FPS update & draw — returns true to exit back to Main Menu
  bool updateAndDraw(Adafruit_SSD1306& oled, const TouchEvents& ev, const ButtonEvents& btn,
                     float dt, uint32_t nowMs) {
    switch (phase_) {
      case BPHASE_SELECT:  return runSelectHub(oled, ev, btn, nowMs);
      case BPHASE_INTRO:   runIntro(oled, ev, btn, nowMs); return false;
      case BPHASE_BATTLE:  runBattle(oled, ev, btn, dt, nowMs); return false;
      case BPHASE_VICTORY: runVictory(oled, ev, btn, nowMs); return false;
      case BPHASE_DEFEAT:  runDefeat(oled, ev, btn, nowMs); return false;
      case BPHASE_ENDING:  runEnding(oled, ev, btn, nowMs); return false;
      default:             phase_ = BPHASE_SELECT; return false;
    }
  }

  // Animated Boss Battles icon for Main Menu Carousel (zero heap!)
  static void drawMainMenuIcon(Adafruit_SSD1306& oled, int16_t cx, int16_t cy,
                               uint8_t clearedCount, uint32_t nowMs) {
    int16_t bob = (int16_t)(sinf(nowMs * 0.007f) * 2.0f);
    // Cute horned Pixel Boss skull/helm + crossed clash spark
    oled.drawRoundRect(cx - 10, cy - 8 + bob, 20, 15, 4, SSD1306_WHITE);
    oled.fillTriangle(cx - 10, cy - 5 + bob, cx - 13, cy - 11 + bob, cx - 5, cy - 8 + bob, SSD1306_WHITE);
    oled.fillTriangle(cx + 10, cy - 5 + bob, cx + 13, cy - 11 + bob, cx + 5, cy - 8 + bob, SSD1306_WHITE);
    // Glowing angry eyes
    oled.fillRect(cx - 6, cy - 3 + bob, 4, 3, SSD1306_WHITE);
    oled.fillRect(cx + 2, cy - 3 + bob, 4, 3, SSD1306_WHITE);
    oled.drawFastHLine(cx - 5, cy + 3 + bob, 10, SSD1306_WHITE);
    // Victory stars under boss showing progress (0..3)
    for (uint8_t i = 0; i < 3; i++) {
      int16_t sx = cx - 7 + i * 7;
      if (i < clearedCount) oled.fillCircle(sx, cy + 12, 2, SSD1306_WHITE);
      else                  oled.drawCircle(sx, cy + 12, 2, SSD1306_WHITE);
    }
  }

private:
  static constexpr uint8_t PLAYER_MAX_HP = 4;
  static constexpr uint8_t MAX_PROJS     = 5;
  static constexpr uint8_t MAX_SHOTS     = 4;

  struct Projectile {
    bool  active;
    float x, y;
    float vx, vy;
    uint8_t style; // 0=spark, 1=icicle, 2=bass-ring
  };

  struct PlayerShot {
    bool    active;
    float   x, y;
    float   vx;
    uint8_t dmg;
    bool    parryBeam;
  };

  // --- 1. BOSS HUB SELECTION SCREEN ---
  bool runSelectHub(Adafruit_SSD1306& oled, const TouchEvents& ev, const ButtonEvents& btn, uint32_t nowMs) {
    bool hasEnding = (countClearedBits(data_.defeatedMask) >= BOSS_COUNT);
    uint8_t itemCount = BOSS_COUNT + (hasEnding ? 2 : 1); // 3 bosses + [Ending] + < Back
    if (hubSel_ >= itemCount) hubSel_ = 0;

    if (ev.exitHold || btn.shortPress) {
      if (sfx_) sfx_->play(SFX_MENU_BACK);
      return true;
    }
    if (ev.tap) {
      hubSel_ = (hubSel_ + 1) % itemCount;
      if (sfx_) sfx_->play(SFX_MENU_TICK);
    }
    if (ev.selectHold) {
      if (hubSel_ < BOSS_COUNT) {
        if (isBossUnlocked((BossId)hubSel_)) {
          startBossStrict(hubSel_, nowMs);
        } else {
          if (sfx_) sfx_->play(SFX_ANNOYED);
        }
      } else if (hasEnding && hubSel_ == BOSS_COUNT) {
        phase_   = BPHASE_ENDING;
        phaseMs_ = nowMs;
        if (sfx_) sfx_->play(SFX_WIN);
    if (resultCb_) resultCb_(true);
      } else {
        if (sfx_) sfx_->play(SFX_MENU_BACK);
        return true;
      }
    }

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(2, 1);
    oled.print(F("BOSS ARENA"));
    oled.setCursor(80, 1);
    oled.printf("%u/3 WIN", (unsigned)countClearedBits(data_.defeatedMask));
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    // Compact title banner
    oled.setCursor(2, 12);
    oled.printf("%s | W:%u C:%u", rankTitleForMask(data_.defeatedMask),
                (unsigned)data_.totalWins, (unsigned)data_.bestCombo);

    // 3 visible rows scrolling cleanly
    uint8_t top = (hubSel_ >= 3) ? (hubSel_ - 2) : 0;
    for (uint8_t r = 0; r < 3; r++) {
      uint8_t idx = top + r;
      if (idx >= itemCount) break;
      int16_t y = 23 + r * 11;
      bool hi = (idx == hubSel_);
      if (hi) {
        oled.fillRoundRect(1, y - 1, 126, 10, 2, SSD1306_WHITE);
        oled.setTextColor(SSD1306_BLACK);
      }
      oled.setCursor(4, y);
      if (idx < BOSS_COUNT) {
        bool unl = isBossUnlocked((BossId)idx);
        bool clr = (data_.defeatedMask & (1U << idx)) != 0;
        oled.printf("%u.%s", (unsigned)(idx + 1), BOSS_DEFS[idx].name);
        oled.setCursor(92, y);
        if (!unl)      oled.print(F("[LOCK]"));
        else if (clr)  oled.print(F("[DONE]"));
        else           oled.printf("HP%u", (unsigned)BOSS_DEFS[idx].maxHp);
      } else if (hasEnding && idx == BOSS_COUNT) {
        oled.print(F("* Grand Ending *"));
      } else {
        oled.print(F("< Back to Menu"));
      }
      if (hi) oled.setTextColor(SSD1306_WHITE);
    }

    oled.setCursor(2, 56);
    oled.print(F("TAP:Next HOLD:Fight"));
    oled.display();
    return false;
  }

  // --- 2. BOSS INTRO CINEMATIC ---
  void runIntro(Adafruit_SSD1306& oled, const TouchEvents& ev, const ButtonEvents& btn, uint32_t nowMs) {
    if (ev.hold800 || btn.hold800) {
      if (sfx_) sfx_->play(SFX_MENU_BACK);
      enterHub();
      return;
    }
    uint32_t elapsed = nowMs - phaseMs_;
    if (elapsed >= 2200UL || (elapsed > 450UL && ev.tap)) {
      phase_         = BPHASE_BATTLE;
      phaseMs_       = nowMs;
      battleStartMs_ = nowMs;
      nextAttackMs_  = nowMs + 900UL;
      if (sfx_) sfx_->play(SFX_MENU_SELECT);
      return;
    }

    float prog = constrain((float)elapsed / 1400.0f, 0.0f, 1.0f);
    int16_t bx = 148 - (int16_t)(prog * 52.0f); // Boss slides into arena from right

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    if ((nowMs / 180) % 2 == 0) {
      oled.fillRect(0, 0, 128, 11, SSD1306_WHITE);
      oled.setTextColor(SSD1306_BLACK);
      oled.setCursor(24, 2);
      oled.print(F("! BOSS WARNING !"));
      oled.setTextColor(SSD1306_WHITE);
    } else {
      oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);
      oled.setCursor(24, 2);
      oled.print(F("! BOSS WARNING !"));
    }

    const BossDef& def = BOSS_DEFS[(uint8_t)activeBoss_];
    oled.setCursor(4, 18);
    oled.print(def.name);
    oled.setCursor(4, 28);
    oled.print(def.tagline);
    oled.setCursor(4, 39);
    oled.printf("HP:%u  +%uXP", (unsigned)def.maxHp, (unsigned)def.firstClearXp);

    drawBossSprite(oled, activeBoss_, bx, 34, false, false, nowMs);

    oled.setCursor(2, 55);
    oled.print(F("G4:Hit  G5:Parry"));
    oled.display();
  }

  // --- 3. ACTIVE 60 FPS BOSS BATTLE ARENA ---
  void runBattle(Adafruit_SSD1306& oled, const TouchEvents& ev, const ButtonEvents& btn,
                 float dt, uint32_t nowMs) {
    // Universal non-blocking 800ms hold-to-exit (GPIO4 or GPIO5)
    if (ev.hold800 || btn.hold800) {
      paused_ = false;
      if (sfx_) sfx_->play(SFX_MENU_BACK);
      enterHub();
      return;
    }

    // Physical Pause Overlay (zero heap, freezes combat physics!)
    if (paused_) {
      if (ev.tap) { pauseSel_ = (pauseSel_ + 1) % 3; if (sfx_) sfx_->play(SFX_MENU_TICK); }
      if (ev.selectHold || btn.shortPress) {
        if (pauseSel_ == 0)      { paused_ = false; if (sfx_) sfx_->play(SFX_MENU_SELECT); }
        else if (pauseSel_ == 1) { paused_ = false; startBossStrict((int32_t)activeBoss_, nowMs); }
        else                     { paused_ = false; if (sfx_) sfx_->play(SFX_MENU_BACK); enterHub(); }
      }
      drawBossPauseOverlay(oled);
      return;
    }

    // Simultaneous G4+G5 chord toggles Pause without colliding with Laser (G4) or Parry (G5)
    bool chord = (ev.down && btn.down);
    if (chord && !chordArmed_) { chordArmed_ = true; pause(); drawBossPauseOverlay(oled); return; }
    if (!chord) chordArmed_ = false;

    const BossDef& def = BOSS_DEFS[(uint8_t)activeBoss_];

    // --- Player Controls (Existing GPIO4 Touch + GPIO5 Button ONLY) ---
    // 1) GPIO4 Tap -> Rapid Laser Strike!
    if (ev.tap) {
      firePlayerShot(false, nowMs);
    }
    // 2) GPIO5 Short Press -> Plasma Shield / Perfect Parry!
    if (btn.shortPress) {
      activateShield(nowMs);
    }
    // Touch-only convenience: holding GPIO4 240..620ms also triggers Shield
    if (ev.down && ev.heldMs >= 240 && ev.heldMs < 650 && !touchShieldArmed_) {
      touchShieldArmed_ = true;
      activateShield(nowMs);
    }
    if (!ev.down) touchShieldArmed_ = false;

    // --- Boss Phase 2 Enrage at <= 50% HP ---
    if (!enraged_ && bossHp_ <= (bossMaxHp_ / 2)) {
      enraged_           = true;
      enrageBannerUntil_ = nowMs + 1300UL;
      if (sfx_) sfx_->play(SFX_ANGRY);
    }

    // --- Boss AI Attack Telegraph & Projectile Spawning ---
    uint16_t atkCd = enraged_ ? (uint16_t)(def.attackIntervalMs * 72 / 100) : def.attackIntervalMs;
    if (!telegraphActive_ && (int32_t)(nowMs - nextAttackMs_) >= 0) {
      telegraphActive_ = true;
      telegraphEndMs_  = nowMs + (enraged_ ? 360UL : 460UL);
      if (sfx_) sfx_->play(SFX_MENU_TICK);
    }
    if (telegraphActive_ && (int32_t)(nowMs - telegraphEndMs_) >= 0) {
      telegraphActive_ = false;
      nextAttackMs_    = nowMs + atkCd;
      spawnBossAttack(def);
    }

    // --- Update Player Shots ---
    const float bossHitX = 88.0f;
    for (uint8_t i = 0; i < MAX_SHOTS; i++) {
      if (!shots_[i].active) continue;
      shots_[i].x += shots_[i].vx * dt;
      if (shots_[i].x >= bossHitX) {
        shots_[i].active = false;
        uint16_t dmg = shots_[i].dmg;
        bossHp_        = (bossHp_ > dmg) ? (bossHp_ - dmg) : 0;
        bossHurtUntil_ = nowMs + 140UL;
        dmgPopupVal_   = dmg;
        dmgPopupUntil_ = nowMs + 520UL;
        if (combo_ < 99) combo_++;
        if (combo_ > maxBattleCombo_) maxBattleCombo_ = combo_;
        if (sfx_) sfx_->play(shots_[i].parryBeam ? SFX_SCORE : SFX_BRICK_HIT);
        if (bossHp_ == 0) {
          completeVictory(nowMs);
          return;
        }
      } else if (shots_[i].x > 128.0f) {
        shots_[i].active = false;
      }
    }

    // --- Update Boss Projectiles & Shield Parry Detection ---
    const float playerHitX = 25.0f;
    bool shieldUp = ((int32_t)(shieldUntilMs_ - nowMs) > 0);
    for (uint8_t i = 0; i < MAX_PROJS; i++) {
      if (!projs_[i].active) continue;
      projs_[i].x += projs_[i].vx * dt;
      projs_[i].y += projs_[i].vy * dt;
      if (projs_[i].y < 18.0f) { projs_[i].y = 18.0f; projs_[i].vy = fabsf(projs_[i].vy); }
      if (projs_[i].y > 51.0f) { projs_[i].y = 51.0f; projs_[i].vy = -fabsf(projs_[i].vy); }

      if (projs_[i].x <= playerHitX + 4.0f && projs_[i].x >= 10.0f) {
        projs_[i].active = false;
        if (shieldUp) {
          // PERFECT PARRY! Reflect high-damage counter beam straight into Boss!
          parryFlashUntil_ = nowMs + 420UL;
          combo_ = (combo_ + 2 < 99) ? (combo_ + 2) : 99;
          if (combo_ > maxBattleCombo_) maxBattleCombo_ = combo_;
          firePlayerShot(true, nowMs);
          if (sfx_) sfx_->play(SFX_SCORE);
        } else if ((int32_t)(playerHurtUntil_ - nowMs) <= 0) {
          // Player takes hit (with 700ms invulnerability grace)
          playerHurtUntil_ = nowMs + 700UL;
          combo_           = 0;
          if (playerHp_ > 0) playerHp_--;
          if (sfx_) sfx_->play(SFX_ANNOYED);
          if (playerHp_ == 0) {
            completeDefeat(nowMs);
            return;
          }
        }
      } else if (projs_[i].x < 0.0f) {
        projs_[i].active = false;
      }
    }

    // --- Render 60 FPS Arena (ZERO heap allocations!) ---
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);

    // Top HUD: Player Hearts (left) + Boss HP Bar (right)
    for (uint8_t h = 0; h < PLAYER_MAX_HP; h++) {
      int16_t hx = 2 + h * 7;
      if (h < playerHp_) oled.fillRect(hx, 2, 5, 5, SSD1306_WHITE);
      else               oled.drawRect(hx, 2, 5, 5, SSD1306_WHITE);
    }
    // Combo badge
    if (combo_ >= 2) {
      oled.setCursor(33, 1);
      oled.printf("x%u", (unsigned)min<uint16_t>(combo_, 99));
    }
    // Boss HP meter
    oled.drawRect(56, 1, 70, 7, SSD1306_WHITE);
    int16_t hpW = (bossMaxHp_ > 0) ? (int16_t)((uint32_t)bossHp_ * 66UL / bossMaxHp_) : 0;
    if (hpW > 0) oled.fillRect(58, 3, hpW, 3, SSD1306_WHITE);
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    // Subtle screen shake when player/boss takes impact
    int16_t shakeX = ((int32_t)(bossHurtUntil_ - nowMs) > 0 || (int32_t)(playerHurtUntil_ - nowMs) > 520)
                     ? (((nowMs / 35) % 2 == 0) ? -1 : 1) : 0;

    // Ground arena line
    oled.drawFastHLine(0, 54, 128, SSD1306_WHITE);

    // Draw Cute DeskBuddy Fighter on Left
    int16_t px = 14 + shakeX;
    int16_t py = 36 + (int16_t)(sinf(nowMs * 0.01f) * 1.5f);
    bool hurtBlink = ((int32_t)(playerHurtUntil_ - nowMs) > 0) && (((nowMs / 80) % 2) == 0);
    if (!hurtBlink) {
      oled.drawRoundRect(px - 9, py - 9, 18, 16, 4, SSD1306_WHITE);
      // Expressive DeskBuddy eyes (determined in combat!)
      oled.fillCircle(px - 4, py - 2, 2, SSD1306_WHITE);
      oled.fillCircle(px + 3, py - 2, 2, SSD1306_WHITE);
      oled.drawFastHLine(px - 3, py + 3, 6, SSD1306_WHITE);
    }
    // Plasma Shield Arc
    if (shieldUp) {
      oled.drawCircle(px + 2, py - 1, 13, SSD1306_WHITE);
      oled.drawFastVLine(px + 14, py - 11, 20, SSD1306_WHITE);
    }

    // Draw Boss on Right
    bool bossFlashing = ((int32_t)(bossHurtUntil_ - nowMs) > 0);
    int16_t by = 34 + (int16_t)(sinf(nowMs * (enraged_ ? 0.008f : 0.0045f)) * 4.0f);
    drawBossSprite(oled, activeBoss_, 102 + shakeX, by, enraged_, bossFlashing, nowMs);

    // Attack Telegraph exclamation mark
    if (telegraphActive_) {
      oled.fillRect(83, 14, 7, 9, SSD1306_WHITE);
      oled.setTextColor(SSD1306_BLACK);
      oled.setCursor(84, 15);
      oled.print('!');
      oled.setTextColor(SSD1306_WHITE);
    }

    // Draw Player Laser Shots / Parry Counter-Beams
    for (uint8_t i = 0; i < MAX_SHOTS; i++) {
      if (!shots_[i].active) continue;
      int16_t sx = (int16_t)shots_[i].x;
      int16_t sy = (int16_t)shots_[i].y;
      if (shots_[i].parryBeam) {
        oled.fillRoundRect(sx - 6, sy - 2, 12, 5, 2, SSD1306_WHITE);
      } else {
        oled.fillRect(sx - 3, sy - 1, 7, 2, SSD1306_WHITE);
      }
    }

    // Draw Incoming Boss Projectiles
    for (uint8_t i = 0; i < MAX_PROJS; i++) {
      if (!projs_[i].active) continue;
      int16_t rx = (int16_t)projs_[i].x;
      int16_t ry = (int16_t)projs_[i].y;
      if (projs_[i].style == 1) { // Frost icicle dart
        oled.fillTriangle(rx - 4, ry, rx + 3, ry - 2, rx + 3, ry + 2, SSD1306_WHITE);
      } else if (projs_[i].style == 2) { // DJ bass ring
        oled.drawCircle(rx, ry, 3, SSD1306_WHITE);
        oled.drawPixel(rx, ry, SSD1306_WHITE);
      } else { // Glitch spark square
        oled.fillRect(rx - 2, ry - 2, 4, 4, SSD1306_WHITE);
      }
    }

    // Floating Feedback Banners (PARRY! / ENRAGED! / Damage Popup)
    if ((int32_t)(parryFlashUntil_ - nowMs) > 0) {
      oled.setCursor(32, 14);
      oled.print(F("PARRY!"));
    } else if ((int32_t)(enrageBannerUntil_ - nowMs) > 0) {
      oled.setCursor(34, 14);
      oled.print(F("ENRAGED!"));
    }
    if ((int32_t)(dmgPopupUntil_ - nowMs) > 0 && dmgPopupVal_ > 0) {
      oled.setCursor(92, 12);
      oled.printf("-%u", (unsigned)dmgPopupVal_);
    }

    // Footer control hint / Shield CD bar
    oled.setCursor(2, 56);
    if ((int32_t)(shieldCooldownUntil_ - nowMs) > 0) {
      oled.print(F("G4:Hit  Shield CD.."));
    } else {
      oled.print(F("G4:Hit  G5:Parry"));
    }

    // Non-blocking 800ms hold-to-exit indicator bar
    uint32_t maxHold = max(ev.down ? ev.heldMs : 0UL, btn.down ? btn.heldMs : 0UL);
    if (maxHold > 260) {
      float p = constrain((float)(maxHold - 260) / (float)(GAME_HOLD_EXIT_MS - 260), 0.0f, 1.0f);
      oled.fillRect(0, 0, 128, 3, SSD1306_BLACK);
      oled.fillRect(2, 1, (int16_t)(p * 124.0f), 2, SSD1306_WHITE);
    }

    oled.display();
  }

  // --- 4. VICTORY SCREEN ---
  void runVictory(Adafruit_SSD1306& oled, const TouchEvents& ev, const ButtonEvents& btn, uint32_t nowMs) {
    if (nowMs - phaseMs_ > 600UL) {
      if (btn.shortPress || ev.exitHold || ev.hold800) {
        if (sfx_) sfx_->play(SFX_MENU_BACK);
        enterHub();
        return;
      }
      if (ev.tap) {
        // Trigger Grand Ending automatically once when all 3 bosses are cleared!
        if (countClearedBits(data_.defeatedMask) >= BOSS_COUNT && !data_.endingSeen) {
          data_.endingSeen = 1;
          storage_.markChanged(data_, nowMs, true);
          phase_   = BPHASE_ENDING;
          phaseMs_ = nowMs;
          if (sfx_) sfx_->play(SFX_WIN);
    if (resultCb_) resultCb_(true);
          return;
        }
        // Advance to next unlocked boss or rematch
        uint8_t nextIdx = ((uint8_t)activeBoss_ + 1) % BOSS_COUNT;
        if (isBossUnlocked((BossId)nextIdx)) startBossStrict(nextIdx, nowMs);
        else                                 startBossStrict((uint8_t)activeBoss_, nowMs);
        return;
      }
    }

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.fillRect(0, 0, 128, 11, SSD1306_WHITE);
    oled.setTextColor(SSD1306_BLACK);
    oled.setCursor(28, 2);
    oled.print(F("BOSS DEFEATED!"));
    oled.setTextColor(SSD1306_WHITE);

    // Celebratory star sparkles
    for (uint8_t i = 0; i < 6; i++) {
      int16_t sx = 12 + ((i * 23 + (nowMs / 40)) % 104);
      int16_t sy = 15 + ((i * 11) % 24);
      oled.drawPixel(sx, sy, SSD1306_WHITE);
    }

    oled.setCursor(6, 16);
    oled.printf("%s Cleared!", bossName(activeBoss_));
    oled.setCursor(6, 27);
    oled.printf("%s +%u XP", wasFirstClear_ ? "1ST CLEAR" : "REPLAY", (unsigned)lastXpAwarded_);
    oled.setCursor(6, 38);
    oled.printf("Time:%us  Combo:x%u", (unsigned)clearSec_, (unsigned)maxBattleCombo_);

    oled.drawFastHLine(0, 52, 128, SSD1306_WHITE);
    oled.setCursor(2, 55);
    if (countClearedBits(data_.defeatedMask) >= BOSS_COUNT && !data_.endingSeen) {
      oled.print(F("TAP:Grand Ending!"));
    } else {
      oled.print(F("TAP:Next  G5:Hub"));
    }
    oled.display();
  }

  // --- 5. DEFEAT / REMATCH SCREEN ---
  void runDefeat(Adafruit_SSD1306& oled, const TouchEvents& ev, const ButtonEvents& btn, uint32_t nowMs) {
    if (nowMs - phaseMs_ > 550UL) {
      if (btn.shortPress || ev.exitHold || ev.hold800) {
        if (sfx_) sfx_->play(SFX_MENU_BACK);
        enterHub();
        return;
      }
      if (ev.tap) {
        startBossStrict((uint8_t)activeBoss_, nowMs);
        return;
      }
    }

    uint8_t remPct = (bossMaxHp_ > 0) ? (uint8_t)((uint32_t)bossHp_ * 100UL / bossMaxHp_) : 0;
    const char* pep = pers_ ? pers_->gameResultTag(false, false) : "TRY AGAIN!";

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(32, 2);
    oled.print(F("KNOCKED OUT!"));
    oled.drawFastHLine(0, 11, 128, SSD1306_WHITE);

    oled.setCursor(6, 17);
    oled.printf("%s left: %u%%", bossName(activeBoss_), (unsigned)remPct);
    oled.setCursor(6, 29);
    oled.print(pep);
    oled.setCursor(6, 40);
    oled.print(F("Tip: G5 Parries hits!"));

    oled.drawFastHLine(0, 52, 128, SSD1306_WHITE);
    oled.setCursor(2, 55);
    oled.print(F("TAP:Retry  G5:Hub"));
    oled.display();
  }

  // --- 6. GRAND ENDING FINALE (ALL 3 BOSSES CLEARED) ---
  void runEnding(Adafruit_SSD1306& oled, const TouchEvents& ev, const ButtonEvents& btn, uint32_t nowMs) {
    if (nowMs - phaseMs_ > 700UL && (btn.shortPress || ev.exitHold || ev.tap)) {
      if (sfx_) sfx_->play(SFX_MENU_BACK);
      enterHub();
      return;
    }

    float t = nowMs * 0.004f;
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);

    // Animated fireworks bursts
    for (uint8_t f = 0; f < 3; f++) {
      int16_t fx = 20 + f * 44;
      int16_t fy = 14 + (f % 2) * 8;
      int16_t fr = ((nowMs / 65 + f * 5) % 10) + 2;
      for (uint8_t a = 0; a < 6; a++) {
        float ang = a * 1.047f;
        oled.drawPixel(fx + (int16_t)(cosf(ang) * fr), fy + (int16_t)(sinf(ang) * fr), SSD1306_WHITE);
      }
    }

    // Crowned DeskBuddy Hero center stage!
    int16_t hy = 34 + (int16_t)(sinf(t * 1.8f) * 2.0f);
    oled.drawRoundRect(52, hy - 7, 24, 18, 5, SSD1306_WHITE);
    // Victory Crown on top
    oled.fillTriangle(56, hy - 7, 58, hy - 13, 61, hy - 7, SSD1306_WHITE);
    oled.fillTriangle(61, hy - 7, 64, hy - 15, 67, hy - 7, SSD1306_WHITE);
    oled.fillTriangle(67, hy - 7, 70, hy - 13, 72, hy - 7, SSD1306_WHITE);
    // Happy curved eyes
    oled.drawFastHLine(57, hy - 1, 4, SSD1306_WHITE);
    oled.drawFastHLine(67, hy - 1, 4, SSD1306_WHITE);
    oled.drawFastHLine(61, hy + 5, 6, SSD1306_WHITE);

    oled.setCursor(20, 2);
    oled.print(F("* DESK LEGEND! *"));
    oled.setCursor(8, 49);
    oled.print(F("ALL 3 BOSSES CLEARED!"));
    oled.setCursor(22, 57);
    oled.print(F("TAP or G5: Hub"));
    oled.display();
  }

  // --- Combat Helpers (Zero Heap) ---
  void firePlayerShot(bool isParryBeam, uint32_t nowMs) {
    for (uint8_t i = 0; i < MAX_SHOTS; i++) {
      if (!shots_[i].active) {
        shots_[i].active    = true;
        shots_[i].x         = 26.0f;
        shots_[i].y         = 35.0f + ((float)((nowMs / 40) % 3) - 1.0f) * 3.0f;
        shots_[i].vx        = isParryBeam ? 135.0f : 108.0f;
        uint8_t bonus       = (combo_ >= 6) ? 4 : ((combo_ >= 3) ? 2 : 0);
        shots_[i].dmg       = isParryBeam ? 18 : (uint8_t)(6 + bonus);
        shots_[i].parryBeam = isParryBeam;
        if (!isParryBeam && sfx_) sfx_->play(SFX_LASER);
        return;
      }
    }
  }

  void activateShield(uint32_t nowMs) {
    if ((int32_t)(shieldCooldownUntil_ - nowMs) > 0) return;
    shieldUntilMs_       = nowMs + 560UL;
    shieldCooldownUntil_ = nowMs + 950UL;
    if (sfx_) sfx_->play(SFX_PONG_HIT);
  }

  void spawnBossAttack(const BossDef& def) {
    uint8_t count = (enraged_ && activeBoss_ != BOSS_GLITCH_BUG) ? 2 : 1;
    for (uint8_t n = 0; n < count; n++) {
      for (uint8_t i = 0; i < MAX_PROJS; i++) {
        if (!projs_[i].active) {
          projs_[i].active = true;
          projs_[i].x      = 92.0f + n * 14.0f;
          projs_[i].y      = 28.0f + (float)(((millis() + n * 17) % 16));
          projs_[i].vx     = -(def.projSpeed * (enraged_ ? 1.18f : 1.0f));
          projs_[i].vy     = (activeBoss_ == BOSS_GLITCH_BUG) ? (((n % 2) == 0) ? 18.0f : -18.0f) : 0.0f;
          projs_[i].style  = (uint8_t)activeBoss_;
          break;
        }
      }
    }
  }

  // --- Idempotent Single-Claim Victory Transition ---
  void completeVictory(uint32_t nowMs) {
    if (battleRewardClaimed_) return; // Hard duplicate-reward guard!
    battleRewardClaimed_ = true;

    phase_   = BPHASE_VICTORY;
    phaseMs_ = nowMs;
    uint32_t durMs = (battleStartMs_ > 0 && nowMs > battleStartMs_) ? (nowMs - battleStartMs_) : 1000UL;
    clearSec_ = (uint16_t)min<uint32_t>(999UL, max<uint32_t>(1UL, durMs / 1000UL));

    uint8_t idx = (uint8_t)activeBoss_;
    uint8_t bit = (uint8_t)(1U << idx);
    const BossDef& def = BOSS_DEFS[idx];

    wasFirstClear_ = ((data_.rewardClaimMask & bit) == 0);
    lastXpAwarded_ = wasFirstClear_ ? def.firstClearXp : def.replayXp;

    data_.defeatedMask    |= bit;
    data_.rewardClaimMask |= bit;
    data_.totalWins++;
    if (maxBattleCombo_ > data_.bestCombo) data_.bestCombo = maxBattleCombo_;
    if (data_.bestTimeSec[idx] == 0 || clearSec_ < data_.bestTimeSec[idx]) {
      data_.bestTimeSec[idx] = clearSec_;
    }
    storage_.markChanged(data_, nowMs, true);

    // Centralized XP reward via EvolutionModule ONLY (never mutates XP directly!)
    if (evo_) {
      evo_->awardXp(lastXpAwarded_, wasFirstClear_ ? "Boss1stClear" : "BossClear", nowMs);
    }
    // Progression achievements & daily missions integration!
    bool allDone = (countClearedBits(data_.defeatedMask) >= BOSS_COUNT);
    if (prog_) {
      prog_->onBossDefeated(idx, allDone, nowMs);
    }
    // Personality AI remembers boss defeat & celebrates!
    if (pers_) {
      pers_->rememberBoss(idx, true, nowMs);
      PersonalityMod::PersonalityReaction r =
        pers_->react(PersonalityMod::PCTX_BOSS_WIN, nowMs, false);
      pers_->queueHomeReaction(r);
    }
    if (sfx_) sfx_->play(SFX_WIN);
    if (resultCb_) resultCb_(true);

    Serial.printf("[BOSS] VICTORY #%u '%s' (%s +%u XP, %us, combo=%u, cleared=%u/3)\n",
                  (unsigned)idx, def.name, wasFirstClear_ ? "FIRST" : "REPLAY",
                  (unsigned)lastXpAwarded_, (unsigned)clearSec_, (unsigned)maxBattleCombo_,
                  (unsigned)countClearedBits(data_.defeatedMask));
  }

  void completeDefeat(uint32_t nowMs) {
    if (phase_ == BPHASE_DEFEAT) return;
    phase_   = BPHASE_DEFEAT;
    phaseMs_ = nowMs;
    if (pers_) {
      pers_->rememberBoss((uint8_t)activeBoss_, false, nowMs);
      PersonalityMod::PersonalityReaction r =
        pers_->react(PersonalityMod::PCTX_BOSS_LOSE, nowMs, false);
      pers_->queueHomeReaction(r);
    }
    if (sfx_) sfx_->play(SFX_GAME_OVER);
    if (resultCb_) resultCb_(false);
    Serial.printf("[BOSS] DEFEAT on #%u '%s' (bossHp=%u/%u)\n",
                  (unsigned)activeBoss_, bossName(activeBoss_),
                  (unsigned)bossHp_, (unsigned)bossMaxHp_);
  }

  // --- Original Procedural Pixel-Art Boss Sprites (Zero Heap / Zero Bitmap Bloat) ---
  static void drawBossSprite(Adafruit_SSD1306& oled, BossId id, int16_t cx, int16_t cy,
                             bool enraged, bool flash, uint32_t nowMs) {
    uint16_t col = flash ? SSD1306_BLACK : SSD1306_WHITE;
    if (flash) oled.fillRoundRect(cx - 15, cy - 13, 30, 26, 4, SSD1306_WHITE);

    if (id == BOSS_GLITCH_BUG) {
      // Fluttering Glitch Wings + Pixel Bug Shell + Antennae
      int16_t flap = ((nowMs / (enraged ? 80 : 140)) % 2 == 0) ? -4 : 2;
      oled.drawLine(cx - 8, cy - 5, cx - 15, cy - 11 + flap, col);
      oled.drawLine(cx + 8, cy - 5, cx + 15, cy - 11 + flap, col);
      oled.drawRoundRect(cx - 10, cy - 8, 20, 16, 4, col);
      oled.fillRect(cx - 6, cy - 3, 4, 3, col);
      oled.fillRect(cx + 2, cy - 3, 4, 3, col);
      // Glitch teeth
      for (int16_t gx = -6; gx <= 4; gx += 4) oled.fillRect(cx + gx, cy + 3, 2, 3, col);
    } else if (id == BOSS_FROST_GOLEM) {
      // Spiky Ice Crown + Hulking Crystalline Golem + Frost Core
      oled.fillTriangle(cx - 10, cy - 9, cx - 7, cy - 15, cx - 3, cy - 9, col);
      oled.fillTriangle(cx - 3, cy - 9, cx, cy - 16, cx + 3, cy - 9, col);
      oled.fillTriangle(cx + 3, cy - 9, cx + 7, cy - 15, cx + 10, cy - 9, col);
      oled.drawRect(cx - 12, cy - 9, 24, 19, col);
      oled.fillRect(cx - 7, cy - 4, 5, 3, col);
      oled.fillRect(cx + 2, cy - 4, 5, 3, col);
      oled.drawCircle(cx, cy + 4, enraged ? 4 : 3, col);
    } else {
      // Mega DJ Bot: Oversized Headphones + Spinning Deck Rings + Equalizer Mouth
      oled.drawCircle(cx, cy - 1, 12, col);
      oled.fillRect(cx - 15, cy - 5, 4, 9, col); // Left headphone cup
      oled.fillRect(cx + 11, cy - 5, 4, 9, col); // Right headphone cup
      oled.fillRect(cx - 6, cy - 4, 4, 3, col);
      oled.fillRect(cx + 2, cy - 4, 4, 3, col);
      for (uint8_t b = 0; b < 4; b++) {
        int16_t bh = 2 + ((nowMs / 90 + b) % 4);
        oled.fillRect(cx - 6 + b * 4, cy + 6 - bh, 2, bh, col);
      }
    }
  }

  void drawBossPauseOverlay(Adafruit_SSD1306& oled) {
    static const char* const OPTS[3] = {"Resume Battle", "Restart Boss", "Exit to Hub"};
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(28, 2); oled.print(F("BOSS PAUSED"));
    oled.drawFastHLine(0, 11, 128, SSD1306_WHITE);
    for (uint8_t i = 0; i < 3; i++) {
      int16_t y = 16 + i * 12;
      if (i == pauseSel_) {
        oled.fillRoundRect(10, y - 1, 108, 10, 2, SSD1306_WHITE);
        oled.setTextColor(SSD1306_BLACK);
        oled.setCursor(16, y); oled.print(F("> ")); oled.print(OPTS[i]);
        oled.setTextColor(SSD1306_WHITE);
      } else {
        oled.setCursor(22, y); oled.print(OPTS[i]);
      }
    }
    oled.setCursor(2, 55); oled.print(F("G4:Next G5/Hold:OK"));
    oled.display();
  }

  SoundEngine*                       sfx_  = nullptr;
  EvolutionMod::EvolutionModule*     evo_  = nullptr;
  PersonalityMod::PersonalityModule* pers_ = nullptr;
  ProgressionMod::ProgressionModule* prog_ = nullptr;
  BossResultCb                       resultCb_ = nullptr;
  BossStorage                        storage_;
  BossBlob                           data_;

  BossPhase phase_               = BPHASE_SELECT;
  BossId    activeBoss_          = BOSS_GLITCH_BUG;
  uint8_t   hubSel_              = 0;
  bool      paused_              = false;
  uint8_t   pauseSel_            = 0;
  bool      chordArmed_          = false;
  uint32_t  phaseMs_             = 0;
  uint32_t  battleId_            = 0;
  bool      battleRewardClaimed_ = false;
  bool      wasFirstClear_       = false;
  uint16_t  lastXpAwarded_       = 0;
  uint16_t  clearSec_            = 0;

  uint16_t  bossMaxHp_           = 60;
  uint16_t  bossHp_              = 60;
  uint8_t   playerHp_            = PLAYER_MAX_HP;
  uint16_t  combo_               = 0;
  uint16_t  maxBattleCombo_      = 0;
  bool      enraged_             = false;
  uint32_t  enrageBannerUntil_   = 0;
  uint32_t  shieldUntilMs_       = 0;
  uint32_t  shieldCooldownUntil_ = 0;
  uint32_t  playerHurtUntil_     = 0;
  uint32_t  bossHurtUntil_       = 0;
  uint32_t  parryFlashUntil_     = 0;
  bool      touchShieldArmed_    = false;
  bool      telegraphActive_     = false;
  uint32_t  telegraphEndMs_      = 0;
  uint32_t  nextAttackMs_        = 0;
  uint32_t  battleStartMs_       = 0;
  uint16_t  dmgPopupVal_         = 0;
  uint32_t  dmgPopupUntil_       = 0;

  Projectile projs_[MAX_PROJS]   = {};
  PlayerShot shots_[MAX_SHOTS]   = {};
};

} // namespace BossMod
