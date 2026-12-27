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
  GAME_COUNT
};

inline const char* gameTitle(GameId g) {
  switch (g) {
    case GAME_FLAPPY:   return "Flappy Bird";
    case GAME_DINO:     return "Chrome Dino";
    case GAME_PONG:     return "Ping Pong";
    case GAME_SNAKE:    return "Snake";
    case GAME_BREAKOUT: return "Breakout";
    case GAME_SPACE:    return "Space Blaster";
    case GAME_METEOR:   return "Meteor Dodge";
    case GAME_REACTION: return "Reaction Test";
    default:            return "Game";
  }
}

inline const char* gameHint(GameId g) {
  switch (g) {
    case GAME_FLAPPY:   return "TAP: Flap";
    case GAME_DINO:     return "TAP: Jump";
    case GAME_PONG:     return "HOLD:Up  REL:Down";
    case GAME_SNAKE:    return "TAP:Right  HOLD:Left";
    case GAME_BREAKOUT: return "HOLD:Right  REL:Left";
    case GAME_SPACE:    return "HOLD:Right  REL:Left";
    case GAME_METEOR:   return "HOLD:Right  REL:Left";
    case GAME_REACTION: return "TAP ON FLASH!";
    default:            return "";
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

  void start(GameId id) {
    active_     = id;
    gameOver_   = false;
    wonFlag_    = false;
    score_      = 0;
    uint32_t now = millis();
    gameStartMs_ = now;
    stateMs_     = now;

    switch (id) {
      case GAME_FLAPPY:   initFlappy();   break;
      case GAME_DINO:     initDino();     break;
      case GAME_PONG:     initPong();     break;
      case GAME_SNAKE:    initSnake();    break;
      case GAME_BREAKOUT: initBreakout(); break;
      case GAME_SPACE:    initSpace();    break;
      case GAME_METEOR:   initMeteor();   break;
      case GAME_REACTION: initReaction(now); break;
      default: break;
    }
  }

  // Returns true if user wants to exit back to menu
  bool updateAndDraw(Adafruit_SSD1306& oled, const TouchEvents& ev, float dt, uint32_t nowMs) {
    if (gameOver_) {
      // Wait 350ms after dying so an in-flight tap doesn't accidentally restart
      if (nowMs - gameOverMs_ > 350) {
        if (ev.tap) {
          sfx_->play(SFX_MENU_SELECT);
          start(active_);
          return false;
        }
        if (ev.selectHold || ev.exitHold) {
          sfx_->play(SFX_MENU_BACK);
          return true;
        }
      }
      drawGameOver(oled, nowMs);
      return false;
    }

    // Mid-game exit check:
    // Hold-based games (Pong, Breakout, Space, Meteor) use triple-tap to exit
    // so holding Touch to stay at the wall never triggers an accidental quit!
    bool isHoldGame = (active_ == GAME_PONG || active_ == GAME_BREAKOUT ||
                       active_ == GAME_SPACE || active_ == GAME_METEOR);
    if (isHoldGame) {
      if (ev.tripleTap) { sfx_->play(SFX_MENU_BACK); return true; }
    } else {
      if (ev.exitHold)  { sfx_->play(SFX_MENU_BACK); return true; }
    }

    switch (active_) {
      case GAME_FLAPPY:   runFlappy(oled, ev, dt, nowMs);   break;
      case GAME_DINO:     runDino(oled, ev, dt, nowMs);     break;
      case GAME_PONG:     runPong(oled, ev, dt, nowMs);     break;
      case GAME_SNAKE:    runSnake(oled, ev, dt, nowMs);    break;
      case GAME_BREAKOUT: runBreakout(oled, ev, dt, nowMs); break;
      case GAME_SPACE:    runSpace(oled, ev, dt, nowMs);    break;
      case GAME_METEOR:   runMeteor(oled, ev, dt, nowMs);   break;
      case GAME_REACTION: runReaction(oled, ev, dt, nowMs); break;
      default: break;
    }
    return false;
  }

private:
  void saveScore(int val, bool lowerIsBetter = false) {
    score_ = val;
    bool beat = lowerIsBetter ? (val < highScore_[active_]) : (val > highScore_[active_]);
    if (beat) {
      highScore_[active_] = val;
      if (prefs_) {
        char k[8];
        snprintf(k, sizeof(k), "hs%u", active_);
        prefs_->putInt(k, val);
      }
    }
  }

  void triggerGameOver(bool won = false) {
    gameOver_   = true;
    gameOverMs_ = millis();
    wonFlag_    = won;
    saveScore(score_, active_ == GAME_REACTION);
    sfx_->play(won ? SFX_WIN : SFX_GAME_OVER);
  }

  void drawIntroBanner(Adafruit_SSD1306& oled, uint32_t nowMs) {
    if (nowMs - gameStartMs_ < 1800) {
      oled.fillRect(0, 53, 128, 11, SSD1306_BLACK);
      oled.drawFastHLine(0, 53, 128, SSD1306_WHITE);
      oled.setTextSize(1);
      oled.setTextColor(SSD1306_WHITE);
      oled.setCursor(4, 55);
      oled.print(gameHint(active_));
    }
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

    if ((nowMs / 450) % 2 == 0) {
      oled.setCursor(8, 48);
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
      if (pAiScore_ >= 5) { triggerGameOver(false); return; }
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
    brPadX_ = 50.0f; brLives_ = 3;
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

  Preferences* prefs_      = nullptr;
  SoundEngine* sfx_        = nullptr;
  GameId       active_     = GAME_FLAPPY;
  bool         gameOver_   = false;
  uint32_t     gameOverMs_ = 0;
  uint32_t     gameStartMs_= 0;
  bool         wonFlag_    = false;
  int          score_      = 0;
  int          highScore_[GAME_COUNT] = {};
  uint32_t     stateMs_    = 0;
};
