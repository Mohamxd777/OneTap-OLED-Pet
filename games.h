#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Preferences.h>
#include <math.h>
#include "config.h"
#include "input.h"
#include "sound.h"

// ============================================================================
// 8 Built-in 60 FPS One-Touch Retro Games (TTP223 on GPIO 4 ONLY!)
//   1. Flappy Bird   : Tap = Flap
//   2. Chrome Dino   : Tap = Jump (hold slightly = higher jump)
//   3. Ping Pong     : Hold = Paddle UP, Release = Glide DOWN
//   4. Snake         : Tap = Turn Right (CW), Hold 0.25s = Turn Left (CCW)
//   5. Breakout      : Hold = Paddle RIGHT, Release = Glide LEFT
//   6. Space Blaster : Auto-fire! Hold = Move RIGHT, Release = Drift LEFT
//   7. Meteor Dodge  : Hold = Move RIGHT, Release = Drift LEFT
//   8. Reaction Test : Wait for NOW! flash -> Tap as fast as possible!
//
// Exiting ANY game:
//   - On Game Over: Tap = Play Again, Hold (0.45s) = Back to Menu
//   - Mid-game    : Long hold (1.45s) in tap-games, OR Triple-Tap in hold-games
// ============================================================================

enum GameId : uint8_t {
  GAME_FLAPPY = 0,
  GAME_DINO,
  GAME_PONG,
  GAME_SNAKE,
  GAME_BREAKOUT,
  GAME_SPACE,
  GAME_METEOR,
  GAME_REACTION,
  GAME_DJ_BEAT,
  GAME_TENNIS_1P,
  GAME_MEMORY,
  GAME_COUNT
};

inline const char* gameTitle(GameId g) {
  switch (g) {
    case GAME_FLAPPY:    return "Flappy Bird";
    case GAME_DINO:      return "Chrome Dino";
    case GAME_PONG:      return "Ping Pong";
    case GAME_SNAKE:     return "Snake";
    case GAME_BREAKOUT:  return "Breakout";
    case GAME_SPACE:     return "Space Blaster";
    case GAME_METEOR:    return "Meteor Dodge";
    case GAME_REACTION:  return "Reaction Test";
    case GAME_DJ_BEAT:   return "DJ Beat Drop";
    case GAME_TENNIS_1P: return "Tennis 1P";
    case GAME_MEMORY:    return "Memory Seq";
    default:             return "Game";
  }
}

inline const char* gameHint(GameId g) {
  switch (g) {
    case GAME_FLAPPY:    return "TAP: Flap";
    case GAME_DINO:      return "TAP: Jump";
    case GAME_PONG:      return "HOLD:Up  REL:Down";
    case GAME_SNAKE:     return "TAP:Right  HOLD:Left";
    case GAME_BREAKOUT:  return "HOLD:Right  REL:Left";
    case GAME_SPACE:     return "HOLD:Right  REL:Left";
    case GAME_METEOR:    return "HOLD:Right  REL:Left";
    case GAME_REACTION:  return "TAP ON FLASH!";
    case GAME_DJ_BEAT:   return "TAP ON BEAT RING!";
    case GAME_TENNIS_1P: return "HOLD:Up  REL:Down";
    case GAME_MEMORY:    return "L:TouchG4 R:BtnG5";
    default:             return "";
  }
}

class GameSuite {
public:
  void begin(Preferences* prefs, SoundEngine* sfx) {
    prefs_ = prefs;
    sfx_   = sfx;
    loadHighScores();
  }

  void loadHighScores() {
    if (!prefs_) return;
    for (uint8_t i = 0; i < GAME_COUNT; i++) {
      char k[8];
      snprintf(k, sizeof(k), "hs%u", i);
      highScore_[i] = prefs_->getInt(k, (i == GAME_REACTION) ? 9999 : 0);
    }
  }

  void resetHighScores() {
    for (uint8_t i = 0; i < GAME_COUNT; i++) {
      highScore_[i] = (i == GAME_REACTION) ? 9999 : 0;
      if (prefs_) {
        char k[8];
        snprintf(k, sizeof(k), "hs%u", i);
        prefs_->putInt(k, highScore_[i]);
      }
    }
  }

  using GameResultCb = void (*)(bool won, bool newBest, int score);
  using GameStartCb  = void (*)(GameId id, uint8_t activeMod);

  void setTempoBpm(uint16_t bpm) { tempoBpm_ = constrain(bpm, 70, 190); }
  void setResultCallback(GameResultCb cb) { resultCb_ = cb; }
  void setStartCallback(GameStartCb cb)   { startCb_ = cb; }
  void setReactionTag(const char* tag) { reactionTag_ = tag ? tag : ""; }
  void setGhostTag(const char* tag) {
    strncpy(ghostTag_, tag ? tag : "", sizeof(ghostTag_) - 1);
    ghostTag_[sizeof(ghostTag_) - 1] = '\0';
  }
  void setGhostHud(const char* hud) {
    strncpy(ghostHud_, hud ? hud : "", sizeof(ghostHud_) - 1);
    ghostHud_[sizeof(ghostHud_) - 1] = '\0';
  }
  GameId  activeGame() const     { return active_; }
  int     currentScore() const   { return score_; }
  bool    isGameOver() const     { return gameOver_; }
  int     highScore(GameId id) const { return (id < GAME_COUNT) ? highScore_[id] : 0; }
  void   setModifier(uint8_t mod) { activeMod_ = mod; }
  uint8_t activeModifier() const { return activeMod_; }
  bool   isPaused() const { return paused_ && !gameOver_; }
  void   pause() { if (!gameOver_ && !paused_) { paused_ = true; pauseSel_ = 0; if (sfx_) sfx_->play(SFX_MENU_TICK); } }
  void   resume() { if (paused_) { paused_ = false; if (sfx_) sfx_->play(SFX_MENU_SELECT); } }
  void   restartActive() { paused_ = false; exitRequested_ = false; start(active_); }
  void   requestExit() { paused_ = false; exitRequested_ = true; }

  void start(GameId id) {
    active_        = id;
    gameOver_      = false;
    paused_        = false;
    pauseSel_      = 0;
    exitRequested_ = false;
    chordArmed_    = false;
    wonFlag_       = false;
    score_         = 0;
    uint32_t now = millis();
    gameStartMs_ = now;
    stateMs_     = now;
    ghostTag_[0] = '\0';
    ghostHud_[0] = '\0';
    if (startCb_) startCb_(id, activeMod_);

    switch (id) {
      case GAME_FLAPPY:   initFlappy();   break;
      case GAME_DINO:     initDino();     break;
      case GAME_PONG:     initPong();     break;
      case GAME_SNAKE:    initSnake();    break;
      case GAME_BREAKOUT: initBreakout(); break;
      case GAME_SPACE:    initSpace();    break;
      case GAME_METEOR:   initMeteor();   break;
      case GAME_REACTION:  initReaction(now); break;
      case GAME_DJ_BEAT:   initDjBeat(now);   break;
      case GAME_TENNIS_1P: initTennis1P();    break;
      case GAME_MEMORY:    initMemory(now);   break;
      default: break;
    }
  }

  // Returns true if user wants to exit back to menu
  // Non-blocking ~800ms hold on EITHER GPIO4 (Touch) or GPIO5 (Button) exits cleanly!
  bool updateAndDraw(Adafruit_SSD1306& oled, const TouchEvents& ev, const ButtonEvents& btn,
                     float dt, uint32_t nowMs) {
    if (exitRequested_) {
      exitRequested_ = false;
      paused_ = false;
      return true;
    }

    if (gameOver_) {
      if (nowMs - gameOverMs_ > 350) {
        if (ev.tap) {
          sfx_->play(SFX_MENU_SELECT);
          start(active_);
          return false;
        }
        if (ev.selectHold || ev.hold800 || ev.exitHold || btn.shortPress || btn.hold800) {
          sfx_->play(SFX_MENU_BACK);
          return true;
        }
      }
      drawGameOver(oled, nowMs);
      return false;
    }

    // Physical Pause / Resume / Restart / Exit Overlay (zero heap!)
    if (paused_) {
      if (ev.hold800 || btn.hold800 || ev.exitHold) {
        paused_ = false;
        sfx_->play(SFX_MENU_BACK);
        return true;
      }
      if (ev.tap) {
        pauseSel_ = (pauseSel_ + 1) % 3;
        sfx_->play(SFX_MENU_TICK);
      }
      if (ev.selectHold || btn.shortPress) {
        if (pauseSel_ == 0) {
          paused_ = false;
          sfx_->play(SFX_MENU_SELECT);
        } else if (pauseSel_ == 1) {
          paused_ = false;
          sfx_->play(SFX_MENU_SELECT);
          start(active_);
        } else {
          paused_ = false;
          sfx_->play(SFX_MENU_BACK);
          return true;
        }
      }
      drawPauseOverlay(oled);
      return false;
    }

    // Mid-game non-blocking ~800ms hold-to-exit:
    // Hold-paddle games use GPIO5 hold800 OR triple-tap on GPIO4 (so holding paddle stays smooth);
    // Tap games exit on ~800ms hold of EITHER GPIO4 or GPIO5!
    bool isHoldGame = (active_ == GAME_PONG || active_ == GAME_BREAKOUT ||
                       active_ == GAME_SPACE || active_ == GAME_METEOR ||
                       active_ == GAME_TENNIS_1P);
    if (btn.hold800) { sfx_->play(SFX_MENU_BACK); return true; }
    if (isHoldGame) {
      if (ev.tripleTap) { sfx_->play(SFX_MENU_BACK); return true; }
    } else {
      if (ev.hold800 || ev.exitHold) { sfx_->play(SFX_MENU_BACK); return true; }
    }

    // Physical Pause Trigger:
    //   - Touch-only 1P games: GPIO5 short press toggles Pause immediately!
    //   - Memory Seq (uses G5 as Right pad): simultaneous G4+G5 chord toggles Pause!
    if (active_ != GAME_MEMORY) {
      if (btn.shortPress) { pause(); drawPauseOverlay(oled); return false; }
    } else {
      bool chord = (ev.down && btn.down);
      if (chord && !chordArmed_) { chordArmed_ = true; pause(); drawPauseOverlay(oled); return false; }
      if (!chord) chordArmed_ = false;
    }

    // Apply optional compatible Game Modifier (0=Classic untouched; zero heap!)
    float effDt = dt;
    if (activeMod_ == 1) { // Speed Rush
      effDt = min(dt * 1.38f, 0.11f);
    } else if (activeMod_ == 4) { // Random Difficulty cadence shift every 3.5s
      static const float RAND_SCALES[4] = { 0.88f, 1.15f, 1.42f, 1.02f };
      effDt = min(dt * RAND_SCALES[(nowMs / 3500UL) & 3U], 0.11f);
    } else if (activeMod_ == 5) { // Survival progressive speed ramp
      float ramp = min(1.80f, 1.0f + (float)(nowMs - gameStartMs_) * 0.00004f);
      effDt = min(dt * ramp, 0.12f);
    }

    TouchEvents modEv = ev;
    if (activeMod_ == 2 && isHoldGame) { // Reverse Controls ONLY on compatible hold-paddle games!
      modEv.down = !ev.down;
    }

    switch (active_) {
      case GAME_FLAPPY:    runFlappy(oled, modEv, effDt, nowMs);        break;
      case GAME_DINO:      runDino(oled, modEv, effDt, nowMs);          break;
      case GAME_PONG:      runPong(oled, modEv, effDt, nowMs);          break;
      case GAME_SNAKE:     runSnake(oled, modEv, effDt, nowMs);         break;
      case GAME_BREAKOUT:  runBreakout(oled, modEv, effDt, nowMs);      break;
      case GAME_SPACE:     runSpace(oled, modEv, effDt, nowMs);         break;
      case GAME_METEOR:    runMeteor(oled, modEv, effDt, nowMs);        break;
      case GAME_REACTION:  runReaction(oled, ev, dt, nowMs);            break;
      case GAME_DJ_BEAT:   runDjBeat(oled, modEv, effDt, nowMs);        break;
      case GAME_TENNIS_1P: runTennis1P(oled, modEv, btn, effDt, nowMs); break;
      case GAME_MEMORY:    runMemory(oled, ev, btn, nowMs);             break;
      default: break;
    }
    return false;
  }

private:
  bool saveScore(int val, bool lowerIsBetter = false) {
    score_ = val;
    // CRITICAL RULE: Keep normal high scores (hs0..hs10) 100% separate from modified runs!
    if (activeMod_ != 0) return false;
    bool beat = lowerIsBetter ? (val < highScore_[active_]) : (val > highScore_[active_]);
    if (beat) {
      highScore_[active_] = val;
      if (prefs_) {
        char k[8];
        snprintf(k, sizeof(k), "hs%u", active_);
        prefs_->putInt(k, val);
      }
    }
    return beat;
  }

  void triggerGameOver(bool won = false) {
    gameOver_   = true;
    gameOverMs_ = millis();
    wonFlag_    = won;
    bool newBest = saveScore(score_, active_ == GAME_REACTION);
    sfx_->play(won ? SFX_WIN : SFX_GAME_OVER);
    if (resultCb_) resultCb_(won, newBest, score_);
  }

  void drawIntroBanner(Adafruit_SSD1306& oled, uint32_t nowMs) {
    // Non-intrusive live Personal Ghost Rival pace indicator (zero heap!)
    if (ghostHud_[0] && activeMod_ == 0 && active_ != GAME_PONG && active_ != GAME_TENNIS_1P) {
      oled.setTextSize(1);
      oled.setTextColor(SSD1306_WHITE);
      oled.setCursor(42, 1);
      oled.print(ghostHud_);
    }
    if (nowMs - gameStartMs_ < 1800) {
      oled.fillRect(0, 53, 128, 11, SSD1306_BLACK);
      oled.drawFastHLine(0, 53, 128, SSD1306_WHITE);
      oled.setTextSize(1);
      oled.setTextColor(SSD1306_WHITE);
      oled.setCursor(4, 55);
      oled.print(gameHint(active_));
    }
  }

  void drawPauseOverlay(Adafruit_SSD1306& oled) {
    static const char* const OPTS[3] = {"Resume Game", "Restart Game", "Exit to Menu"};
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(42, 2);
    oled.print(F("PAUSED"));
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
    oled.setCursor(2, 55);
    oled.print(F("G4:Next G5/Hold:OK"));
    oled.display();
  }

  void drawGameOver(Adafruit_SSD1306& oled, uint32_t nowMs) {
    oled.clearDisplay();
    oled.drawRoundRect(2, 2, 124, 60, 4, SSD1306_WHITE);
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(wonFlag_ ? 34 : 36, 7);
    oled.print(wonFlag_ ? F("YOU WIN!") : F("GAME OVER"));

    oled.setCursor(16, 21);
    if (active_ == GAME_REACTION) {
      oled.print(F("Time: ")); oled.print(score_); oled.print(F(" ms"));
      oled.setCursor(16, 32);
      oled.print(F("Best: "));
      if (highScore_[active_] < 9999) { oled.print(highScore_[active_]); oled.print(F(" ms")); }
      else oled.print(F("--"));
    } else {
      oled.print(F("Score: ")); oled.print(score_);
      oled.setCursor(16, 32);
      oled.print(F("Best : ")); oled.print(highScore_[active_]);
    }

    if (ghostTag_[0]) {
      oled.setCursor(16, 41);
      oled.print(ghostTag_);
    } else if (reactionTag_[0]) {
      oled.setCursor(16, 41);
      oled.print(reactionTag_);
    }

    if ((nowMs / 450) % 2 == 0) {
      oled.setCursor(8, 52);
      oled.print(F("TAP:Again HOLD:Menu"));
    }
    oled.display();
  }

  // ==================== 1. FLAPPY BIRD ====================
  struct Pipe { float x; int16_t gapY; bool scored; };
  float birdY_, birdVy_;
  Pipe  pipes_[3];

  void initFlappy() {
    birdY_  = 28.0f;
    birdVy_ = -30.0f;
    for (int i = 0; i < 3; i++) {
      pipes_[i].x      = 128.0f + i * 54.0f;
      pipes_[i].gapY   = random(18, 42);
      pipes_[i].scored = false;
    }
  }

  void runFlappy(Adafruit_SSD1306& oled, const TouchEvents& ev, float dt, uint32_t nowMs) {
    if (ev.pressed) {
      birdVy_ = -74.0f;
      sfx_->play(SFX_FLAP);
    }
    birdVy_ += 195.0f * dt;
    birdY_  += birdVy_ * dt;

    float speed = 40.0f + min(score_, 30) * 0.85f;
    const int16_t gapH = 24;

    for (int i = 0; i < 3; i++) {
      pipes_[i].x -= speed * dt;
      if (pipes_[i].x < -12) {
        float maxX = 0;
        for (int j = 0; j < 3; j++) if (pipes_[j].x > maxX) maxX = pipes_[j].x;
        pipes_[i].x      = maxX + 54.0f;
        pipes_[i].gapY   = random(18, 42);
        pipes_[i].scored = false;
      }
      if (!pipes_[i].scored && pipes_[i].x + 10 < 24) {
        pipes_[i].scored = true;
        score_++;
        sfx_->play(SFX_SCORE);
      }
      if (pipes_[i].x < 28 && pipes_[i].x + 10 > 20) {
        if (birdY_ - 3 < pipes_[i].gapY - gapH / 2 || birdY_ + 3 > pipes_[i].gapY + gapH / 2) {
          triggerGameOver();
          return;
        }
      }
    }
    if (birdY_ < 3 || birdY_ > 59) { triggerGameOver(); return; }

    oled.clearDisplay();
    oled.drawFastHLine(0, 62, 128, SSD1306_WHITE);
    for (int i = 0; i < 3; i++) {
      int16_t px = (int16_t)pipes_[i].x;
      int16_t topH = pipes_[i].gapY - gapH / 2;
      int16_t botY = pipes_[i].gapY + gapH / 2;
      oled.fillRect(px, 0, 10, topH, SSD1306_WHITE);
      oled.fillRect(px - 1, topH - 3, 12, 3, SSD1306_WHITE);
      oled.fillRect(px, botY, 10, 62 - botY, SSD1306_WHITE);
      oled.fillRect(px - 1, botY, 12, 3, SSD1306_WHITE);
    }
    int16_t by = (int16_t)birdY_;
    oled.fillCircle(24, by, 4, SSD1306_WHITE);
    oled.drawPixel(26, by - 1, SSD1306_BLACK);
    oled.drawLine(28, by, 30, by + 1, SSD1306_WHITE);
    int8_t wingY = ((nowMs / 100) % 2 == 0) ? -2 : 2;
    oled.drawLine(21, by, 18, by + wingY, SSD1306_WHITE);

    oled.setTextSize(1); oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(2, 2); oled.print(score_);
    drawIntroBanner(oled, nowMs);
    oled.display();
  }

  // ==================== 2. CHROME DINO RUN ====================
  struct DinoObs { float x; uint8_t type; bool active; };
  float dinoY_, dinoVy_, dinoDist_;
  DinoObs obs_[3];

  void initDino() {
    dinoY_ = 0.0f; dinoVy_ = 0.0f; dinoDist_ = 0.0f;
    for (int i = 0; i < 3; i++) {
      obs_[i].active = (i == 0);
      obs_[i].x      = 135.0f + i * 70.0f;
      obs_[i].type   = 0;
    }
  }

  void runDino(Adafruit_SSD1306& oled, const TouchEvents& ev, float dt, uint32_t nowMs) {
    if (ev.pressed && dinoY_ <= 0.5f) {
      dinoVy_ = 152.0f;
      sfx_->play(SFX_JUMP);
    }
    // Variable jump height: holding slightly while rising floats higher!
    float grav = (ev.down && dinoVy_ > 0) ? 280.0f : 420.0f;
    dinoVy_ -= grav * dt;
    dinoY_  += dinoVy_ * dt;
    if (dinoY_ < 0.0f) { dinoY_ = 0.0f; dinoVy_ = 0.0f; }

    float speed = 62.0f + min(dinoDist_ * 0.045f, 65.0f);
    dinoDist_ += speed * dt * 0.25f;
    int newScore = (int)dinoDist_;
    if (newScore / 100 > score_ / 100) sfx_->play(SFX_SCORE);
    score_ = newScore;

    float farthestX = 0;
    for (int i = 0; i < 3; i++) if (obs_[i].active && obs_[i].x > farthestX) farthestX = obs_[i].x;

    for (int i = 0; i < 3; i++) {
      if (!obs_[i].active) {
        if (farthestX < 70.0f) {
          obs_[i].active = true;
          obs_[i].x      = 130.0f + random(0, 40);
          // Type 2 = low/high jumpable pterodactyl so 1-touch can clear it cleanly!
          obs_[i].type   = (score_ > 50 && random(0, 10) < 3) ? 2 : random(0, 2);
          farthestX      = obs_[i].x;
        }
        continue;
      }
      obs_[i].x -= speed * dt;
      if (obs_[i].x < -14) { obs_[i].active = false; continue; }

      int16_t dTop = 56 - (int16_t)dinoY_ - 15;
      int16_t dBot = 56 - (int16_t)dinoY_;
      int16_t oLeft = (int16_t)obs_[i].x;
      int16_t oRight, oTop, oBot;
      if (obs_[i].type == 0)      { oRight = oLeft + 7;  oTop = 45; oBot = 56; }
      else if (obs_[i].type == 1) { oRight = oLeft + 9;  oTop = 41; oBot = 56; }
      else                        { oRight = oLeft + 11; oTop = 44; oBot = 51; } // low flyer to jump over

      if (23 > oLeft && 16 < oRight && dBot - 2 > oTop && dTop + 2 < oBot) {
        triggerGameOver();
        return;
      }
    }

    oled.clearDisplay();
    oled.drawFastHLine(0, 56, 128, SSD1306_WHITE);
    int16_t scroll = ((int16_t)(dinoDist_ * 4)) % 16;
    for (int x = -scroll; x < 128; x += 16) {
      oled.drawPixel(x + 3, 59, SSD1306_WHITE);
      oled.drawFastHLine(x + 9, 60, 3, SSD1306_WHITE);
    }

    int16_t dy = 56 - (int16_t)dinoY_;
    bool leg = ((nowMs / 90) % 2 == 0);
    oled.fillRect(17, dy - 15, 7, 5, SSD1306_WHITE);
    oled.drawPixel(21, dy - 14, SSD1306_BLACK);
    oled.fillRect(15, dy - 10, 7, 7, SSD1306_WHITE);
    oled.drawLine(13, dy - 8, 15, dy - 6, SSD1306_WHITE);
    oled.drawFastVLine(leg ? 16 : 18, dy - 3, 3, SSD1306_WHITE);
    oled.drawFastVLine(leg ? 20 : 19, dy - 3, 3, SSD1306_WHITE);

    for (int i = 0; i < 3; i++) {
      if (!obs_[i].active) continue;
      int16_t ox = (int16_t)obs_[i].x;
      if (obs_[i].type == 0) {
        oled.fillRect(ox + 2, 45, 3, 11, SSD1306_WHITE);
        oled.fillRect(ox, 48, 2, 4, SSD1306_WHITE);
        oled.fillRect(ox + 5, 47, 2, 4, SSD1306_WHITE);
      } else if (obs_[i].type == 1) {
        oled.fillRect(ox + 3, 41, 3, 15, SSD1306_WHITE);
        oled.fillRect(ox, 45, 3, 5, SSD1306_WHITE);
        oled.fillRect(ox + 6, 44, 3, 5, SSD1306_WHITE);
      } else {
        oled.fillRect(ox + 2, 46, 8, 3, SSD1306_WHITE);
        int8_t w = ((nowMs / 120) % 2 == 0) ? -4 : 4;
        oled.drawLine(ox + 5, 46, ox + 8, 46 + w, SSD1306_WHITE);
      }
    }

    oled.setTextSize(1); oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(86, 2); oled.printf("%05d", score_);
    drawIntroBanner(oled, nowMs);
    oled.display();
  }

  // ==================== 3. PING PONG (1-TOUCH GLIDE!) ====================
  float pPlayerY_, pAiY_, pBallX_, pBallY_, pVx_, pVy_;
  uint8_t pAiScore_;

  void resetPongBall(int8_t dir) {
    pBallX_ = 64.0f; pBallY_ = 32.0f;
    pVx_ = dir * 64.0f;
    pVy_ = (random(0, 2) ? 1 : -1) * random(22, 42);
  }

  void initPong() {
    pPlayerY_ = 24.0f; pAiY_ = 24.0f; pAiScore_ = 0;
    resetPongBall(1);
  }

  void runPong(Adafruit_SSD1306& oled, const TouchEvents& ev, float dt, uint32_t nowMs) {
    const float padH = 18.0f;
    // Hold Touch -> Paddle rises UP; Release -> Paddle glides DOWN!
    if (ev.down) pPlayerY_ -= 74.0f * dt;
    else         pPlayerY_ += 58.0f * dt;
    pPlayerY_ = constrain(pPlayerY_, 2.0f, 62.0f - padH);

    float aiCenter = pAiY_ + padH * 0.5f;
    if (pBallY_ < aiCenter - 2.0f)      pAiY_ -= 48.0f * dt;
    else if (pBallY_ > aiCenter + 2.0f) pAiY_ += 48.0f * dt;
    pAiY_ = constrain(pAiY_, 2.0f, 62.0f - padH);

    pBallX_ += pVx_ * dt;
    pBallY_ += pVy_ * dt;

    if (pBallY_ <= 3.0f)  { pBallY_ = 3.0f;  pVy_ = fabsf(pVy_);  sfx_->play(SFX_PONG_HIT); }
    if (pBallY_ >= 60.0f) { pBallY_ = 60.0f; pVy_ = -fabsf(pVy_); sfx_->play(SFX_PONG_HIT); }

    if (pVx_ < 0 && pBallX_ <= 10.0f && pBallX_ >= 5.0f &&
        pBallY_ >= pPlayerY_ - 2 && pBallY_ <= pPlayerY_ + padH + 2) {
      pVx_ = min(115.0f, fabsf(pVx_) * 1.05f);
      pVy_ = ((pBallY_ - (pPlayerY_ + padH * 0.5f)) / (padH * 0.5f)) * 58.0f;
      sfx_->play(SFX_PONG_HIT);
    }
    if (pVx_ > 0 && pBallX_ >= 117.0f && pBallX_ <= 122.0f &&
        pBallY_ >= pAiY_ - 2 && pBallY_ <= pAiY_ + padH + 2) {
      pVx_ = -min(115.0f, fabsf(pVx_) * 1.04f);
      pVy_ = ((pBallY_ - (pAiY_ + padH * 0.5f)) / (padH * 0.5f)) * 56.0f;
      sfx_->play(SFX_PONG_HIT);
    }

    if (pBallX_ > 128.0f) {
      score_++; sfx_->play(SFX_SCORE);
      if (score_ >= 5) { triggerGameOver(true); return; }
      resetPongBall(-1);
    } else if (pBallX_ < 0.0f) {
      pAiScore_++; sfx_->play(SFX_ANNOYED);
      if (pAiScore_ >= (activeMod_ == 3 ? 1 : 5)) { triggerGameOver(false); return; }
      resetPongBall(1);
    }

    oled.clearDisplay();
    oled.drawRect(0, 0, 128, 64, SSD1306_WHITE);
    for (int y = 4; y < 60; y += 6) oled.drawFastVLine(64, y, 3, SSD1306_WHITE);
    oled.fillRect(6, (int16_t)pPlayerY_, 3, (int16_t)padH, SSD1306_WHITE);
    oled.fillRect(119, (int16_t)pAiY_, 3, (int16_t)padH, SSD1306_WHITE);
    oled.fillCircle((int16_t)pBallX_, (int16_t)pBallY_, 2, SSD1306_WHITE);

    oled.setTextSize(1); oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(48, 4); oled.print(score_);
    oled.setCursor(74, 4); oled.print(pAiScore_);
    drawIntroBanner(oled, nowMs);
    oled.display();
  }

  // ==================== 4. SNAKE (1-TOUCH: TAP=RIGHT, HOLD=LEFT) ====================
  static constexpr uint8_t SNAKE_MAX = 96;
  static constexpr uint8_t SN_COLS   = 30;
  static constexpr uint8_t SN_ROWS   = 13;
  int8_t   snX_[SNAKE_MAX], snY_[SNAKE_MAX];
  uint8_t  snLen_, snDir_, snNextDir_;
  int8_t   snFoodX_, snFoodY_;
  uint32_t snLastStepMs_;
  bool     snHoldTurned_;

  void spawnSnakeFood() {
    for (int tries = 0; tries < 40; tries++) {
      int8_t fx = random(0, SN_COLS), fy = random(0, SN_ROWS);
      bool hit = false;
      for (uint8_t i = 0; i < snLen_; i++) if (snX_[i] == fx && snY_[i] == fy) { hit = true; break; }
      if (!hit) { snFoodX_ = fx; snFoodY_ = fy; return; }
    }
  }

  void initSnake() {
    snLen_ = 4; snDir_ = 0; snNextDir_ = 0; snHoldTurned_ = false;
    for (uint8_t i = 0; i < snLen_; i++) { snX_[i] = 10 - i; snY_[i] = 6; }
    spawnSnakeFood();
    snLastStepMs_ = millis();
  }

  void runSnake(Adafruit_SSD1306& oled, const TouchEvents& ev, float dt, uint32_t nowMs) {
    (void)dt;
    // Quick tap (<240ms) -> Turn Right (CW); Hold >= 240ms -> Turn Left (CCW)!
    if (ev.down && !snHoldTurned_ && ev.heldMs >= 240) {
      snHoldTurned_ = true;
      snNextDir_ = (snDir_ + 3) & 3; // Left (CCW)
      sfx_->play(SFX_MENU_TICK);
    }
    if (ev.released) {
      if (!snHoldTurned_ && ev.heldMs < 240) {
        snNextDir_ = (snDir_ + 1) & 3; // Right (CW)
        sfx_->play(SFX_MENU_TICK);
      }
      snHoldTurned_ = false;
    }

    uint32_t stepMs = max<uint32_t>(85, 185 - score_ * 4);
    if (nowMs - snLastStepMs_ >= stepMs) {
      snLastStepMs_ = nowMs;
      snDir_ = snNextDir_;
      int8_t nx = snX_[0] + (snDir_ == 0 ? 1 : (snDir_ == 2 ? -1 : 0));
      int8_t ny = snY_[0] + (snDir_ == 1 ? 1 : (snDir_ == 3 ? -1 : 0));

      if (nx < 0 || nx >= SN_COLS || ny < 0 || ny >= SN_ROWS) { triggerGameOver(); return; }
      for (uint8_t i = 0; i < snLen_; i++) {
        if (snX_[i] == nx && snY_[i] == ny) { triggerGameOver(); return; }
      }

      bool ate = (nx == snFoodX_ && ny == snFoodY_);
      if (ate && snLen_ < SNAKE_MAX) snLen_++;
      for (int i = snLen_ - 1; i > 0; i--) { snX_[i] = snX_[i - 1]; snY_[i] = snY_[i - 1]; }
      snX_[0] = nx; snY_[0] = ny;
      if (ate) { score_++; sfx_->play(SFX_SCORE); spawnSnakeFood(); }
    }

    oled.clearDisplay();
    oled.setTextSize(1); oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(2, 0); oled.print(F("SNAKE"));
    oled.setCursor(86, 0); oled.print(F("SC:")); oled.print(score_);
    oled.drawRect(3, 9, SN_COLS * 4 + 2, SN_ROWS * 4 + 2, SSD1306_WHITE);

    if ((nowMs / 180) % 2 == 0) oled.fillRect(4 + snFoodX_ * 4 + 1, 10 + snFoodY_ * 4 + 1, 2, 2, SSD1306_WHITE);
    else                        oled.drawRect(4 + snFoodX_ * 4, 10 + snFoodY_ * 4, 4, 4, SSD1306_WHITE);
    for (uint8_t i = 0; i < snLen_; i++) {
      oled.fillRect(4 + snX_[i] * 4, 10 + snY_[i] * 4, 3, 3, SSD1306_WHITE);
    }
    drawIntroBanner(oled, nowMs);
    oled.display();
  }

  // ==================== 5. BREAKOUT (1-TOUCH GLIDE!) ====================
  float brPadX_, brBx_, brBy_, brVx_, brVy_;
  uint8_t brLives_;
  uint8_t brBricks_[4];

  void resetBreakoutBricks() { for (int r = 0; r < 4; r++) brBricks_[r] = 0xFF; }

  void initBreakout() {
    brPadX_ = 50.0f; brLives_ = (activeMod_ == 3) ? 1 : 3;
    resetBreakoutBricks();
    brBx_ = 64.0f; brBy_ = 48.0f; brVx_ = 46.0f; brVy_ = -50.0f;
  }

  void runBreakout(Adafruit_SSD1306& oled, const TouchEvents& ev, float dt, uint32_t nowMs) {
    const float padW = 28.0f;
    // Hold Touch -> Glide RIGHT, Release -> Glide LEFT!
    if (ev.down) brPadX_ += 86.0f * dt;
    else         brPadX_ -= 70.0f * dt;
    brPadX_ = constrain(brPadX_, 2.0f, 126.0f - padW);

    brBx_ += brVx_ * dt;
    brBy_ += brVy_ * dt;

    if (brBx_ <= 2.0f)   { brBx_ = 2.0f;   brVx_ = fabsf(brVx_);  sfx_->play(SFX_PONG_HIT); }
    if (brBx_ >= 125.0f) { brBx_ = 125.0f; brVx_ = -fabsf(brVx_); sfx_->play(SFX_PONG_HIT); }
    if (brBy_ <= 10.0f)  { brBy_ = 10.0f;  brVy_ = fabsf(brVy_);  sfx_->play(SFX_PONG_HIT); }

    if (brVy_ > 0 && brBy_ >= 57.0f && brBy_ <= 60.0f &&
        brBx_ >= brPadX_ - 2 && brBx_ <= brPadX_ + padW + 2) {
      brVy_ = -fabsf(brVy_);
      float hit = (brBx_ - (brPadX_ + padW * 0.5f)) / (padW * 0.5f);
      brVx_ = hit * 64.0f;
      sfx_->play(SFX_PONG_HIT);
    }

    bool anyLeft = false;
    for (int r = 0; r < 4; r++) {
      for (int c = 0; c < 8; c++) {
        if (!(brBricks_[r] & (1 << c))) continue;
        anyLeft = true;
        int16_t bx = 2 + c * 16, by = 11 + r * 6;
        if (brBx_ + 2 >= bx && brBx_ - 2 <= bx + 13 && brBy_ + 2 >= by && brBy_ - 2 <= by + 4) {
          brBricks_[r] &= ~(1 << c);
          brVy_ = -brVy_;
          score_ += 10;
          sfx_->play(SFX_BRICK_HIT);
        }
      }
    }
    if (!anyLeft) { resetBreakoutBricks(); brVy_ *= 1.07f; sfx_->play(SFX_WIN); }

    if (brBy_ > 64.0f) {
      brLives_--;
      if (brLives_ == 0) { triggerGameOver(); return; }
      sfx_->play(SFX_ANNOYED);
      brBx_ = brPadX_ + padW * 0.5f; brBy_ = 52.0f; brVy_ = -fabsf(brVy_);
    }

    oled.clearDisplay();
    oled.setTextSize(1); oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(2, 0); oled.print(F("SC:")); oled.print(score_);
    oled.setCursor(92, 0); oled.print(F("HP:")); oled.print(brLives_);
    oled.drawFastHLine(0, 9, 128, SSD1306_WHITE);

    for (int r = 0; r < 4; r++)
      for (int c = 0; c < 8; c++)
        if (brBricks_[r] & (1 << c)) oled.fillRect(2 + c * 16, 11 + r * 6, 14, 4, SSD1306_WHITE);

    oled.fillRect((int16_t)brPadX_, 59, (int16_t)padW, 3, SSD1306_WHITE);
    oled.fillCircle((int16_t)brBx_, (int16_t)brBy_, 2, SSD1306_WHITE);
    drawIntroBanner(oled, nowMs);
    oled.display();
  }

  // ==================== 6. SPACE BLASTER (1-TOUCH AUTO-FIRE!) ====================
  float spShipX_, spAlienX_, spAlienDir_;
  uint8_t spAliens_[3];
  struct Bullet { float x, y; bool active; };
  Bullet spLaser_[3], spBomb_[2];
  uint32_t spLastShotMs_, spLastBombMs_;

  void spawnAlienWave() {
    for (int r = 0; r < 3; r++) spAliens_[r] = 0xFF;
    spAlienX_ = 8.0f; spAlienDir_ = 1.0f;
  }

  void initSpace() {
    spShipX_ = 64.0f;
    spawnAlienWave();
    for (auto& b : spLaser_) b.active = false;
    for (auto& b : spBomb_)  b.active = false;
    spLastShotMs_ = millis();
    spLastBombMs_ = millis();
  }

  void runSpace(Adafruit_SSD1306& oled, const TouchEvents& ev, float dt, uint32_t nowMs) {
    if (ev.down) spShipX_ += 82.0f * dt;
    else         spShipX_ -= 68.0f * dt;
    spShipX_ = constrain(spShipX_, 6.0f, 122.0f);

    if (nowMs - spLastShotMs_ >= 340) {
      for (auto& b : spLaser_) {
        if (!b.active) {
          b.active = true; b.x = spShipX_; b.y = 54.0f;
          spLastShotMs_ = nowMs;
          sfx_->play(SFX_LASER);
          break;
        }
      }
    }

    spAlienX_ += spAlienDir_ * (14.0f + min(score_ / 40, 20)) * dt;
    if (spAlienX_ > 24.0f) { spAlienX_ = 24.0f; spAlienDir_ = -1.0f; }
    if (spAlienX_ < 4.0f)  { spAlienX_ = 4.0f;  spAlienDir_ = 1.0f; }

    if (nowMs - spLastBombMs_ >= 980) {
      spLastBombMs_ = nowMs;
      for (auto& b : spBomb_) {
        if (!b.active) {
          int col = random(0, 8);
          for (int r = 2; r >= 0; r--) {
            if (spAliens_[r] & (1 << col)) {
              b.active = true; b.x = spAlienX_ + col * 12 + 4; b.y = 14 + r * 9;
              break;
            }
          }
          break;
        }
      }
    }

    for (auto& b : spLaser_) {
      if (!b.active) continue;
      b.y -= 115.0f * dt;
      if (b.y < 8) { b.active = false; continue; }
      for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 8; c++) {
          if (!(spAliens_[r] & (1 << c))) continue;
          float ax = spAlienX_ + c * 12, ay = 10 + r * 9;
          if (b.x >= ax && b.x <= ax + 8 && b.y >= ay && b.y <= ay + 6) {
            spAliens_[r] &= ~(1 << c);
            b.active = false;
            score_ += 10;
            sfx_->play(SFX_BRICK_HIT);
          }
        }
      }
    }

    for (auto& b : spBomb_) {
      if (!b.active) continue;
      b.y += 54.0f * dt;
      if (b.y > 64) { b.active = false; continue; }
      if (fabsf(b.x - spShipX_) < 6 && b.y >= 55 && b.y <= 62) { triggerGameOver(); return; }
    }

    if ((spAliens_[0] | spAliens_[1] | spAliens_[2]) == 0) { spawnAlienWave(); sfx_->play(SFX_WIN); }

    oled.clearDisplay();
    oled.setTextSize(1); oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(2, 0); oled.print(F("SPACE"));
    oled.setCursor(86, 0); oled.print(F("SC:")); oled.print(score_);

    for (int r = 0; r < 3; r++) {
      for (int c = 0; c < 8; c++) {
        if (!(spAliens_[r] & (1 << c))) continue;
        int16_t ax = (int16_t)(spAlienX_ + c * 12), ay = 10 + r * 9;
        oled.fillRect(ax + 1, ay + 1, 6, 4, SSD1306_WHITE);
        oled.drawPixel(ax + 2, ay + 2, SSD1306_BLACK);
        oled.drawPixel(ax + 5, ay + 2, SSD1306_BLACK);
      }
    }
    for (auto& b : spLaser_) if (b.active) oled.drawFastVLine((int16_t)b.x, (int16_t)b.y, 4, SSD1306_WHITE);
    for (auto& b : spBomb_)  if (b.active) oled.fillCircle((int16_t)b.x, (int16_t)b.y, 2, SSD1306_WHITE);

    int16_t sx = (int16_t)spShipX_;
    oled.fillTriangle(sx, 54, sx - 6, 62, sx + 6, 62, SSD1306_WHITE);
    drawIntroBanner(oled, nowMs);
    oled.display();
  }

  // ==================== 7. METEOR DODGE (1-TOUCH GLIDE!) ====================
  struct Meteor { float x, y, vy; bool isStar; };
  float mtShipX_, mtTimer_;
  Meteor mtObjs_[6];

  void initMeteor() {
    mtShipX_ = 64.0f; mtTimer_ = 0.0f;
    for (int i = 0; i < 6; i++) {
      mtObjs_[i].x = random(6, 122);
      mtObjs_[i].y = -random(10, 90);
      mtObjs_[i].vy = random(30, 56);
      mtObjs_[i].isStar = (i == 5);
    }
  }

  void runMeteor(Adafruit_SSD1306& oled, const TouchEvents& ev, float dt, uint32_t nowMs) {
    if (ev.down) mtShipX_ += 88.0f * dt;
    else         mtShipX_ -= 72.0f * dt;
    mtShipX_ = constrain(mtShipX_, 6.0f, 122.0f);

    mtTimer_ += dt;
    if (mtTimer_ >= 0.4f) { mtTimer_ -= 0.4f; score_++; }

    float mult = 1.0f + min(score_ * 0.012f, 1.4f);
    for (int i = 0; i < 6; i++) {
      mtObjs_[i].y += mtObjs_[i].vy * mult * dt;
      if (mtObjs_[i].y > 68) {
        mtObjs_[i].x = random(6, 122);
        mtObjs_[i].y = -random(4, 24);
        mtObjs_[i].vy = random(32, 60);
      }
      if (fabsf(mtObjs_[i].x - mtShipX_) < 7 && mtObjs_[i].y >= 52 && mtObjs_[i].y <= 62) {
        if (mtObjs_[i].isStar) {
          score_ += 15; sfx_->play(SFX_SCORE);
          mtObjs_[i].y = -20; mtObjs_[i].x = random(8, 120);
        } else {
          triggerGameOver(); return;
        }
      }
    }

    oled.clearDisplay();
    oled.setTextSize(1); oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(2, 0); oled.print(F("METEOR"));
    oled.setCursor(90, 0); oled.print(score_);

    for (int i = 0; i < 6; i++) {
      int16_t mx = (int16_t)mtObjs_[i].x, my = (int16_t)mtObjs_[i].y;
      if (my < 8) continue;
      if (mtObjs_[i].isStar) {
        oled.drawLine(mx - 3, my, mx + 3, my, SSD1306_WHITE);
        oled.drawLine(mx, my - 3, mx, my + 3, SSD1306_WHITE);
      } else {
        oled.fillCircle(mx, my, 3, SSD1306_WHITE);
        oled.drawLine(mx, my - 3, mx, my - 7, SSD1306_WHITE);
      }
    }
    int16_t sx = (int16_t)mtShipX_;
    oled.fillTriangle(sx, 53, sx - 5, 62, sx + 5, 62, SSD1306_WHITE);
    drawIntroBanner(oled, nowMs);
    oled.display();
  }

  // ==================== 8. REACTION SPEED TEST ====================
  uint8_t  rxState_;
  uint32_t rxGoAtMs_;

  void initReaction(uint32_t nowMs) {
    rxState_  = 0;
    rxGoAtMs_ = nowMs + random(1500, 4200);
  }

  void runReaction(Adafruit_SSD1306& oled, const TouchEvents& ev, float dt, uint32_t nowMs) {
    (void)dt;
    if (rxState_ == 0) {
      if (ev.pressed) {
        rxState_ = 2; stateMs_ = nowMs; sfx_->play(SFX_ANNOYED);
      } else if (nowMs >= rxGoAtMs_) {
        rxState_ = 1; stateMs_ = nowMs; sfx_->play(SFX_SURPRISED);
      }
    } else if (rxState_ == 1) {
      if (ev.pressed) {
        score_ = (int)(nowMs - stateMs_);
        triggerGameOver(score_ < 280);
        return;
      }
    } else if (rxState_ == 2) {
      if (nowMs - stateMs_ > 1100) initReaction(nowMs);
    }

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    if (rxState_ == 0) {
      oled.setTextSize(1);
      oled.setCursor(20, 14); oled.print(F("WAIT FOR FLASH"));
      oled.drawRoundRect(34, 30, 60, 18, 4, SSD1306_WHITE);
      oled.setCursor(45, 35); oled.print(F("READY.."));
    } else if (rxState_ == 1) {
      oled.fillScreen(SSD1306_WHITE);
      oled.setTextColor(SSD1306_BLACK);
      oled.setTextSize(3);
      oled.setCursor(26, 20); oled.print(F("NOW!"));
    } else {
      oled.setTextSize(2);
      oled.setCursor(10, 22); oled.print(F("TOO EARLY"));
    }
    oled.display();
  }

  // ==================== 9. ORIGINAL DJ BEAT DROP (1P Visualizer Game!) ====================
  float    djRingR_;
  uint8_t  djCombo_;
  uint8_t  djLives_;
  uint32_t djMsgMs_;
  const char* djMsg_;

  void initDjBeat(uint32_t nowMs) {
    djRingR_ = 30.0f;
    djCombo_ = 0;
    djLives_ = (activeMod_ == 3) ? 1 : 3;
    djMsgMs_ = nowMs;
    djMsg_   = "DROP IT!";
  }

  void runDjBeat(Adafruit_SSD1306& oled, const TouchEvents& ev, float dt, uint32_t nowMs) {
    float speed = 17.0f * constrain((float)tempoBpm_ / 118.0f, 0.70f, 1.55f) + min(14.0f, score_ * 0.04f);
    djRingR_ -= speed * dt;

    if (ev.pressed) {
      float err = fabsf(djRingR_ - 13.0f);
      if (err <= 2.8f) {
        djCombo_++;
        score_ += 20 + min<int>(20, djCombo_ * 2);
        djMsg_ = "PERFECT!";
        djMsgMs_ = nowMs;
        sfx_->play(SFX_WIN);
        djRingR_ = 30.0f;
      } else if (err <= 5.5f) {
        djCombo_++;
        score_ += 10;
        djMsg_ = "GOOD!";
        djMsgMs_ = nowMs;
        sfx_->play(SFX_SCORE);
        djRingR_ = 30.0f;
      } else {
        djCombo_ = 0;
        if (djLives_ > 0) djLives_--;
        djMsg_ = "MISS!";
        djMsgMs_ = nowMs;
        sfx_->play(SFX_ANNOYED);
        djRingR_ = 30.0f;
        if (djLives_ == 0) { triggerGameOver(score_ >= 150); return; }
      }
    }

    if (djRingR_ < 7.0f) {
      djCombo_ = 0;
      if (djLives_ > 0) djLives_--;
      djMsg_ = "LATE!";
      djMsgMs_ = nowMs;
      sfx_->play(SFX_ANNOYED);
      djRingR_ = 30.0f;
      if (djLives_ == 0) { triggerGameOver(score_ >= 150); return; }
    }

    oled.clearDisplay();
    oled.setTextSize(1); oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(2, 1);  oled.printf("DJ %d", score_);
    oled.setCursor(74, 1); oled.printf("x%u", djCombo_);
    for (uint8_t i = 0; i < djLives_; i++) oled.fillCircle(110 + i * 6, 4, 2, SSD1306_WHITE);

    // Circular target zone + collapsing beat ring + 12 radial EQ rays!
    int16_t cx = 64, cy = 34;
    oled.drawCircle(cx, cy, 13, SSD1306_WHITE);
    oled.drawCircle(cx, cy, (int16_t)roundf(djRingR_), SSD1306_WHITE);
    float t = nowMs * 0.008f;
    for (int i = 0; i < 12; i++) {
      float a = i * 0.5236f + t * 0.35f;
      float pulse = (nowMs - djMsgMs_ < 180) ? 7.0f : (2.0f + fabsf(sinf(t + i)) * 4.0f);
      oled.drawLine(cx + (int16_t)(cosf(a) * 15), cy + (int16_t)(sinf(a) * 15),
                    cx + (int16_t)(cosf(a) * (15 + pulse)), cy + (int16_t)(sinf(a) * (15 + pulse)), SSD1306_WHITE);
    }
    // Mini headphones inside target ring
    oled.fillCircle(cx - 3, cy, 2, SSD1306_WHITE);
    oled.fillCircle(cx + 3, cy, 2, SSD1306_WHITE);
    oled.drawFastHLine(cx - 2, cy + 4, 5, SSD1306_WHITE);

    if (nowMs - djMsgMs_ < 550 && djMsg_) {
      oled.setCursor(2, 55); oled.print(djMsg_);
    } else {
      oled.setCursor(2, 55); oled.printf("%uBPM HOLD:Exit", tempoBpm_);
    }
    oled.display();
  }

  // ==================== 10. TENNIS 1P (vs CPU, Court & Arc Physics) ====================
  float   tnP1Y_, tnCpuY_, tnBx_, tnBy_, tnVx_, tnVy_;
  uint8_t tnPtsP1_, tnPtsCpu_;

  static const char* tennisPtStr(uint8_t p) {
    static const char* const PTS[5] = {"0", "15", "30", "40", "W"};
    return PTS[min<uint8_t>(p, 4)];
  }

  void resetTennisBall(int dir) {
    tnBx_ = 64.0f; tnBy_ = 37.0f;
    tnVx_ = dir * 58.0f;
    tnVy_ = (random(0, 2) ? 1.0f : -1.0f) * random(20, 38);
  }

  void initTennis1P() {
    tnP1Y_ = 32.0f; tnCpuY_ = 32.0f;
    tnPtsP1_ = 0; tnPtsCpu_ = 0;
    resetTennisBall(1);
  }

  void runTennis1P(Adafruit_SSD1306& oled, const TouchEvents& ev, const ButtonEvents& btn,
                   float dt, uint32_t nowMs) {
    const float padH = 13.0f;
    // Hold GPIO4 = racket UP, release = glide DOWN
    tnP1Y_ += (ev.down ? -66.0f : 56.0f) * dt;
    tnP1Y_ = constrain(tnP1Y_, 13.0f, 61.0f - padH);

    // Smart progressive CPU tracking
    float cpuTarget = tnBy_ - padH * 0.5f;
    float cpuSpd = 46.0f + min(26.0f, score_ * 2.5f);
    if (tnCpuY_ < cpuTarget - 1.5f) tnCpuY_ += cpuSpd * dt;
    else if (tnCpuY_ > cpuTarget + 1.5f) tnCpuY_ -= cpuSpd * dt;
    tnCpuY_ = constrain(tnCpuY_, 13.0f, 61.0f - padH);

    tnBx_ += tnVx_ * dt;
    tnBy_ += tnVy_ * dt;
    if (tnBy_ <= 14.0f) { tnBy_ = 14.0f; tnVy_ =  fabsf(tnVy_); }
    if (tnBy_ >= 60.0f) { tnBy_ = 60.0f; tnVy_ = -fabsf(tnVy_); }

    // Player racket (left)
    if (tnVx_ < 0 && tnBx_ <= 11.0f && tnBx_ >= 6.0f && tnBy_ >= tnP1Y_ - 2 && tnBy_ <= tnP1Y_ + padH + 2) {
      tnBx_ = 11.0f;
      tnVx_ = min(114.0f, fabsf(tnVx_) * 1.07f);
      tnVy_ = constrain(tnVy_ + (tnBy_ - (tnP1Y_ + padH * 0.5f)) * 4.0f, -68.0f, 68.0f);
      score_ += 5;
      sfx_->play(SFX_TAP);
    }
    // CPU racket (right)
    if (tnVx_ > 0 && tnBx_ >= 117.0f && tnBx_ <= 122.0f && tnBy_ >= tnCpuY_ - 2 && tnBy_ <= tnCpuY_ + padH + 2) {
      tnBx_ = 117.0f;
      tnVx_ = -min(114.0f, fabsf(tnVx_) * 1.05f);
      tnVy_ = constrain(tnVy_ + (tnBy_ - (tnCpuY_ + padH * 0.5f)) * 3.2f, -68.0f, 68.0f);
      sfx_->play(SFX_MENU_TICK);
    }

    if (tnBx_ < 2.0f) {
      tnPtsCpu_++; sfx_->play(SFX_ANNOYED);
      if (tnPtsCpu_ >= 4) { triggerGameOver(false); return; }
      resetTennisBall(1);
    } else if (tnBx_ > 126.0f) {
      tnPtsP1_++; score_ += 25; sfx_->play(SFX_SCORE);
      if (tnPtsP1_ >= 4) { triggerGameOver(true); return; }
      resetTennisBall(-1);
    }

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE); oled.setTextSize(1);
    oled.setCursor(2, 1);  oled.printf("YOU:%s", tennisPtStr(tnPtsP1_));
    oled.setCursor(46, 1); oled.print(F("TENNIS"));
    oled.setCursor(88, 1); oled.printf("CPU:%s", tennisPtStr(tnPtsCpu_));

    // Top-down tennis court markings (outer box, service lines, center net)
    oled.drawRect(2, 11, 124, 52, SSD1306_WHITE);
    oled.drawFastVLine(34, 17, 40, SSD1306_WHITE);
    oled.drawFastVLine(94, 17, 40, SSD1306_WHITE);
    oled.drawFastHLine(34, 37, 60, SSD1306_WHITE);
    for (int16_t y = 12; y < 62; y += 3) oled.drawPixel(64, y, SSD1306_WHITE);

    // Rackets & ball (slightly larger near center net to convey tennis lob arc!)
    oled.fillRoundRect(6,   (int16_t)tnP1Y_,  3, (int16_t)padH, 1, SSD1306_WHITE);
    oled.fillRoundRect(119, (int16_t)tnCpuY_, 3, (int16_t)padH, 1, SSD1306_WHITE);
    int16_t arcR = (fabsf(tnBx_ - 64.0f) < 18.0f) ? 3 : 2;
    oled.fillCircle((int16_t)tnBx_, (int16_t)tnBy_, arcR, SSD1306_WHITE);

    // Hold-exit bar for GPIO5 button
    if (btn.down && btn.heldMs > 220) {
      float p = constrain((float)(btn.heldMs - 220) / (float)(GAME_HOLD_EXIT_MS - 220), 0.0f, 1.0f);
      oled.fillRect(0, 0, 128, 3, SSD1306_BLACK);
      oled.fillRect(2, 1, (int16_t)(p * 124.0f), 2, SSD1306_WHITE);
    }
    drawIntroBanner(oled, nowMs);
    oled.display();
  }

  // ==================== 11. MEMORY SEQUENCE (Visual/Audio Pattern Game!) ====================
  static constexpr uint8_t MEM_MAX_SEQ = 20;
  uint8_t  memSeq_[MEM_MAX_SEQ];
  uint8_t  memLen_;
  uint8_t  memIdx_;
  uint8_t  memPhase_; // 0=SHOW_ON, 1=SHOW_GAP, 2=INPUT, 3=ROUND_OK
  uint8_t  memLitPad_; // 0=none, 1=Left(G4), 2=Right(G5)
  uint32_t memTimerMs_;

  void initMemory(uint32_t nowMs) {
    memLen_     = 2;
    for (uint8_t i = 0; i < MEM_MAX_SEQ; i++) memSeq_[i] = (uint8_t)random(1, 3); // 1 or 2
    memIdx_     = 0;
    memPhase_   = 1; // short pause before first playback
    memLitPad_  = 0;
    memTimerMs_ = nowMs + 450;
  }

  void runMemory(Adafruit_SSD1306& oled, const TouchEvents& ev, const ButtonEvents& btn, uint32_t nowMs) {
    if (memPhase_ == 1) {
      // Gap between shown steps
      if (nowMs >= memTimerMs_) {
        if (memIdx_ < memLen_) {
          memLitPad_  = memSeq_[memIdx_];
          memPhase_   = 0;
          memTimerMs_ = nowMs + max<uint32_t>(240, 460 - memLen_ * 14);
          sfx_->play(memLitPad_ == 1 ? SFX_SCORE : SFX_MENU_TICK);
        } else {
          // Sequence done -> player's turn!
          memPhase_  = 2;
          memIdx_    = 0;
          memLitPad_ = 0;
        }
      }
    } else if (memPhase_ == 0) {
      // Pad currently glowing
      if (nowMs >= memTimerMs_) {
        memLitPad_  = 0;
        memIdx_++;
        memPhase_   = 1;
        memTimerMs_ = nowMs + 180;
      }
    } else if (memPhase_ == 2) {
      // Player reproduction: GPIO4 Touch = Left Pad (1), GPIO5 Button = Right Pad (2)
      if (memLitPad_ != 0 && nowMs >= memTimerMs_) memLitPad_ = 0;
      uint8_t pick = 0;
      if (ev.pressed)       pick = 1;
      else if (btn.pressed) pick = 2;

      if (pick != 0) {
        memLitPad_  = pick;
        memTimerMs_ = nowMs + 170;
        if (pick == memSeq_[memIdx_]) {
          sfx_->play(pick == 1 ? SFX_SCORE : SFX_MENU_TICK);
          memIdx_++;
          if (memIdx_ >= memLen_) {
            score_ = (int)(memLen_ - 1) * 10;
            memPhase_   = 3;
            memTimerMs_ = nowMs + 650;
            sfx_->play(SFX_HAPPY);
          }
        } else {
          triggerGameOver(score_ >= 50);
          return;
        }
      }
    } else if (memPhase_ == 3) {
      if (nowMs >= memTimerMs_) {
        if (memLen_ < MEM_MAX_SEQ) {
          memSeq_[memLen_] = (uint8_t)random(1, 3);
          memLen_++;
        } else {
          score_ += 50;
          triggerGameOver(true);
          return;
        }
        memIdx_     = 0;
        memLitPad_  = 0;
        memPhase_   = 1;
        memTimerMs_ = nowMs + 420;
      }
    }

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE); oled.setTextSize(1);
    oled.setCursor(2, 1);  oled.printf("MEM R%u", memLen_ - 1);
    oled.setCursor(74, 1); oled.printf("PTS:%d", score_);
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    // Status caption
    oled.setCursor(28, 13);
    if (memPhase_ == 2)      oled.printf("YOUR TURN %u/%u", memIdx_, memLen_);
    else if (memPhase_ == 3) oled.print(F("  NICE! NEXT.."));
    else                     oled.print(F("  WATCH CLOSE!"));

    // Two big responsive pads: Left = Touch G4 (1), Right = Btn G5 (2)
    auto drawPad = [&](int16_t x, bool lit, const char* lbl, char sym) {
      if (lit) {
        oled.fillRoundRect(x, 24, 52, 26, 5, SSD1306_WHITE);
        oled.setTextColor(SSD1306_BLACK);
      } else {
        oled.drawRoundRect(x, 24, 52, 26, 5, SSD1306_WHITE);
        oled.setTextColor(SSD1306_WHITE);
      }
      oled.setTextSize(2);
      oled.setCursor(x + 20, 27); oled.print(sym);
      oled.setTextSize(1);
      oled.setCursor(x + 12, 42); oled.print(lbl);
      oled.setTextColor(SSD1306_WHITE);
    };
    drawPad(8,  memLitPad_ == 1, "T4(L)", 'A');
    drawPad(68, memLitPad_ == 2, "B5(R)", 'B');

    oled.setCursor(4, 55); oled.print(F("L:G4  R:G5  H:Exit"));
    uint32_t h = max(ev.down ? ev.heldMs : 0UL, btn.down ? btn.heldMs : 0UL);
    if (h > 220) {
      float p = constrain((float)(h - 220) / (float)(GAME_HOLD_EXIT_MS - 220), 0.0f, 1.0f);
      oled.fillRect(0, 0, 128, 3, SSD1306_BLACK);
      oled.fillRect(2, 1, (int16_t)(p * 124.0f), 2, SSD1306_WHITE);
    }
    oled.display();
  }

  Preferences* prefs_      = nullptr;
  SoundEngine* sfx_        = nullptr;
  GameId       active_        = GAME_FLAPPY;
  uint8_t      activeMod_     = 0; // 0=Classic (normal hs); 1..5=Modified (separate records!)
  bool         gameOver_      = false;
  bool         paused_        = false;
  uint8_t      pauseSel_      = 0;
  bool         exitRequested_ = false;
  bool         chordArmed_    = false;
  uint32_t     gameOverMs_    = 0;
  uint32_t     gameStartMs_= 0;
  bool         wonFlag_    = false;
  int          score_      = 0;
  int          highScore_[GAME_COUNT] = {};
  uint32_t     stateMs_     = 0;
  uint16_t     tempoBpm_    = 118;
  GameResultCb resultCb_    = nullptr;
  GameStartCb  startCb_     = nullptr;
  const char*  reactionTag_ = "";
  char         ghostTag_[24]= "";
  char         ghostHud_[14]= "";
};
