#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>
#include "config.h"
#include "input.h"
#include "sound.h"

// ============================================================================
// games_2p.h — 7 Zero-Heap 60 FPS Two-Player Versus Mini-Games!
//   Player 1 (P1): GPIO 4 Touch Sensor (TTP223)
//   Player 2 (P2): GPIO 5 Physical Button (active LOW, INPUT_PULLUP)
//
//   1. Reflex Duel       : Wait for DRAW! flash -> fastest tap wins (first to 3)
//   2. Tug-of-War        : Rapid-tap rope battle pulling DeskBuddy across line
//   3. Beat Tap          : BPM-synced rhythm bar showdown (15s groove duel)
//   4. DJ Deck Clash     : Dual spinning vinyl decks -> hit top cue notch first
//   5. Ping Pong 2P      : Classic 2P paddle rally (tap flips direction, first to 5)
//   6. Air Hockey Mini   : Fast puck arena with goal slots (tap flips striker, to 5)
//   7. Neon Volley       : Center-net gravity volleyball (tap jumps/spikes, to 5)
//
// Universal Non-Blocking Exit:
//   Hold EITHER P1 (GPIO4) or P2 (GPIO5) for ~800ms to return to menu!
// ============================================================================

enum Game2PId : uint8_t {
  GAME2P_REFLEX = 0,
  GAME2P_TUG,
  GAME2P_BEAT,
  GAME2P_DJ_CLASH,
  GAME2P_PONG,
  GAME2P_HOCKEY,
  GAME2P_VOLLEY,
  GAME2P_TENNIS,
  GAME2P_COUNT
};

inline const char* game2PTitle(Game2PId g) {
  switch (g) {
    case GAME2P_REFLEX:   return "Reflex Duel";
    case GAME2P_TUG:      return "Tug-of-War";
    case GAME2P_BEAT:     return "Beat Tap";
    case GAME2P_DJ_CLASH: return "DJ Deck Clash";
    case GAME2P_PONG:     return "Ping Pong 2P";
    case GAME2P_HOCKEY:   return "Air Hockey";
    case GAME2P_VOLLEY:   return "Neon Volley";
    case GAME2P_TENNIS:   return "Tennis 2P";
    default:              return "2P Duel";
  }
}

class TwoPlayerSuite {
public:
  using MatchResultCb = void (*)(uint8_t winner, int p1Score, int p2Score);

  void begin(SoundEngine* sfx) { sfx_ = sfx; }
  void setTempoBpm(uint16_t bpm) { tempoBpm_ = constrain(bpm, 70, 190); }
  void setResultCallback(MatchResultCb cb) { resultCb_ = cb; }
  void setReactionTag(const char* tag) { reactionTag_ = tag ? tag : ""; }
  Game2PId activeGame() const { return active_; }
  bool     isPaused() const { return paused_ && !over_; }
  void     pause() { if (!over_ && !paused_) { paused_ = true; pauseSel_ = 0; if (sfx_) sfx_->play(SFX_MENU_TICK); } }
  void     resume() { if (paused_) { paused_ = false; if (sfx_) sfx_->play(SFX_MENU_SELECT); } }
  void     restartActive() { paused_ = false; exitRequested_ = false; start(active_); }
  void     requestExit() { paused_ = false; exitRequested_ = true; }

  void start(Game2PId id) {
    active_        = id;
    over_          = false;
    paused_        = false;
    pauseSel_      = 0;
    exitRequested_ = false;
    chordArmed_    = false;
    winner_        = 0;
    p1Score_   = 0;
    p2Score_   = 0;
    uint32_t now = millis();
    stateMs_   = now;
    roundMs_   = now;

    switch (id) {
      case GAME2P_REFLEX:   initReflex(now); break;
      case GAME2P_TUG:      initTug();       break;
      case GAME2P_BEAT:     initBeat(now);   break;
      case GAME2P_DJ_CLASH: initDjClash();   break;
      case GAME2P_PONG:     initPong2P();    break;
      case GAME2P_HOCKEY:   initHockey();    break;
      case GAME2P_VOLLEY:   initVolley();    break;
      case GAME2P_TENNIS:   initTennis2P();  break;
      default: break;
    }
  }

  // Returns true to exit back to 2P Games Menu
  bool updateAndDraw(Adafruit_SSD1306& oled, const TouchEvents& p1, const ButtonEvents& p2,
                     float dt, uint32_t nowMs) {
    if (exitRequested_) {
      exitRequested_ = false;
      paused_ = false;
      return true;
    }
    // Non-blocking ~800ms hold on EITHER input exits cleanly!
    if (p1.hold800 || p2.hold800) {
      paused_ = false;
      if (sfx_) sfx_->play(SFX_MENU_BACK);
      return true;
    }

    if (over_) {
      if (nowMs - overMs_ > 450) {
        if (p1.tap || p2.shortPress) {
          if (sfx_) sfx_->play(SFX_MENU_SELECT);
          start(active_);
          return false;
        }
      }
      drawMatchOver(oled, p1, p2, nowMs);
      return false;
    }

    if (paused_) {
      if (p1.tap) { pauseSel_ = (pauseSel_ + 1) % 3; if (sfx_) sfx_->play(SFX_MENU_TICK); }
      if (p1.selectHold || p2.shortPress) {
        if (pauseSel_ == 0)      { paused_ = false; if (sfx_) sfx_->play(SFX_MENU_SELECT); }
        else if (pauseSel_ == 1) { paused_ = false; if (sfx_) sfx_->play(SFX_MENU_SELECT); start(active_); }
        else                     { paused_ = false; if (sfx_) sfx_->play(SFX_MENU_BACK); return true; }
      }
      drawPauseOverlay(oled);
      return false;
    }

    // Simultaneous G4+G5 chord toggles Pause in 2P games without colliding with P1/P2 taps
    bool chord = (p1.down && p2.down);
    if (chord && !chordArmed_) { chordArmed_ = true; pause(); drawPauseOverlay(oled); return false; }
    if (!chord) chordArmed_ = false;

    switch (active_) {
      case GAME2P_REFLEX:   runReflex(oled, p1, p2, nowMs);      break;
      case GAME2P_TUG:      runTug(oled, p1, p2, dt, nowMs);     break;
      case GAME2P_BEAT:     runBeat(oled, p1, p2, dt, nowMs);    break;
      case GAME2P_DJ_CLASH: runDjClash(oled, p1, p2, dt, nowMs); break;
      case GAME2P_PONG:     runPong2P(oled, p1, p2, dt, nowMs);  break;
      case GAME2P_HOCKEY:   runHockey(oled, p1, p2, dt, nowMs);  break;
      case GAME2P_VOLLEY:   runVolley(oled, p1, p2, dt, nowMs);  break;
      case GAME2P_TENNIS:   runTennis2P(oled, p1, p2, dt, nowMs);break;
      default: break;
    }
    return false;
  }

private:
  void finishMatch(uint8_t winPlayer) {
    over_   = true;
    winner_ = winPlayer;
    overMs_ = millis();
    if (sfx_) sfx_->play(SFX_WIN);
    if (resultCb_) resultCb_(winPlayer, p1Score_, p2Score_);
  }

  static void drawHoldExitBar(Adafruit_SSD1306& oled, const TouchEvents& p1, const ButtonEvents& p2) {
    uint32_t h = max(p1.down ? p1.heldMs : 0UL, p2.down ? p2.heldMs : 0UL);
    if (h > 220) {
      float frac = constrain((float)(h - 220) / (float)(GAME_HOLD_EXIT_MS - 220), 0.0f, 1.0f);
      oled.fillRect(0, 0, 128, 3, SSD1306_BLACK);
      oled.fillRect(2, 1, (int16_t)(frac * 124.0f), 2, SSD1306_WHITE);
    }
  }

  void drawMatchOver(Adafruit_SSD1306& oled, const TouchEvents& p1, const ButtonEvents& p2, uint32_t nowMs) {
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.drawRoundRect(4, 4, 120, 44, 5, SSD1306_WHITE);
    oled.setTextSize(2);
    oled.setCursor(16, 11);
    if (winner_ == 1)      oled.print(F("P1 WINS!"));
    else if (winner_ == 2) oled.print(F("P2 WINS!"));
    else                   oled.print(F("  DRAW! "));
    oled.setTextSize(1);
    oled.setCursor(24, 31);
    oled.printf("P1:%d   vs   P2:%d", p1Score_, p2Score_);
    if (reactionTag_[0]) {
      oled.setCursor(16, 40);
      oled.print(reactionTag_);
    }
    oled.setCursor(4, 55);
    if ((nowMs / 450) % 2 == 0) oled.print(F("TAP:Rematch H:Exit"));
    else                        oled.print(F("P1=G4 P2=G5 H:Exit"));
    drawHoldExitBar(oled, p1, p2);
    oled.display();
  }

  // ==================== 1. REFLEX DUEL (Best of 5) ====================
  uint8_t  rxStage_;
  uint32_t rxGoAtMs_;
  const char* rxNote_;

  void initReflex(uint32_t nowMs) {
    rxStage_  = 0;
    rxGoAtMs_ = nowMs + random(1500, 3800);
    rxNote_   = "WAIT...";
  }

  void runReflex(Adafruit_SSD1306& oled, const TouchEvents& p1, const ButtonEvents& p2, uint32_t nowMs) {
    if (rxStage_ == 0) {
      if (p1.pressed) {
        p2Score_++; rxNote_ = "P1 EARLY! +P2"; rxStage_ = 2; stateMs_ = nowMs;
        if (sfx_) sfx_->play(SFX_ANNOYED);
      } else if (p2.pressed) {
        p1Score_++; rxNote_ = "P2 EARLY! +P1"; rxStage_ = 2; stateMs_ = nowMs;
        if (sfx_) sfx_->play(SFX_ANNOYED);
      } else if (nowMs >= rxGoAtMs_) {
        rxStage_ = 1; stateMs_ = nowMs;
        if (sfx_) sfx_->play(SFX_SURPRISED);
      }
    } else if (rxStage_ == 1) {
      if (p1.pressed) {
        p1Score_++; rxNote_ = "P1 FASTEST!"; rxStage_ = 2; stateMs_ = nowMs;
        if (sfx_) sfx_->play(SFX_SCORE);
      } else if (p2.pressed) {
        p2Score_++; rxNote_ = "P2 FASTEST!"; rxStage_ = 2; stateMs_ = nowMs;
        if (sfx_) sfx_->play(SFX_SCORE);
      }
    } else if (rxStage_ == 2) {
      if (p1Score_ >= 3) { finishMatch(1); return; }
      if (p2Score_ >= 3) { finishMatch(2); return; }
      if (nowMs - stateMs_ > 1200) initReflex(nowMs);
    }

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(2, 2);  oled.printf("P1:%d", p1Score_);
    oled.setCursor(44, 2); oled.print(F("REFLEX"));
    oled.setCursor(98, 2); oled.printf("P2:%d", p2Score_);
    oled.drawFastHLine(0, 11, 128, SSD1306_WHITE);

    if (rxStage_ == 0) {
      oled.setTextSize(2);
      oled.setCursor(18, 25); oled.print(F("STEADY.."));
    } else if (rxStage_ == 1) {
      oled.fillRect(0, 12, 128, 40, SSD1306_WHITE);
      oled.setTextColor(SSD1306_BLACK);
      oled.setTextSize(3);
      oled.setCursor(18, 21); oled.print(F("DRAW!"));
      oled.setTextColor(SSD1306_WHITE);
    } else {
      oled.setTextSize(1);
      oled.setCursor(20, 28); oled.print(rxNote_);
    }

    oled.setTextSize(1);
    oled.setCursor(4, 55); oled.print(F("P1:G4  P2:G5  H:Ex"));
    drawHoldExitBar(oled, p1, p2);
    oled.display();
  }

  // ==================== 2. TUG-OF-WAR ====================
  float    tugPos_;
  uint32_t tugSparkMs_;

  void initTug() { tugPos_ = 0.0f; tugSparkMs_ = 0; }

  void runTug(Adafruit_SSD1306& oled, const TouchEvents& p1, const ButtonEvents& p2, float dt, uint32_t nowMs) {
    (void)dt;
    if (p1.pressed) { tugPos_ -= 0.095f; p1Score_++; tugSparkMs_ = nowMs; if (sfx_) sfx_->play(SFX_TAP); }
    if (p2.pressed) { tugPos_ += 0.095f; p2Score_++; tugSparkMs_ = nowMs; if (sfx_) sfx_->play(SFX_MENU_TICK); }
    if (tugPos_ <= -1.0f) { finishMatch(1); return; }
    if (tugPos_ >=  1.0f) { finishMatch(2); return; }

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(2, 2);  oled.print(F("P1(G4)"));
    oled.setCursor(48, 2); oled.print(F("TUG!"));
    oled.setCursor(88, 2); oled.print(F("P2(G5)"));
    oled.drawFastHLine(0, 11, 128, SSD1306_WHITE);

    oled.drawFastVLine(14, 18, 30, SSD1306_WHITE);
    oled.drawFastVLine(114, 18, 30, SSD1306_WHITE);
    for (int16_t y = 20; y < 46; y += 4) oled.drawPixel(64, y, SSD1306_WHITE);

    int16_t knotX = 64 + (int16_t)roundf(tugPos_ * 48.0f);
    oled.drawFastHLine(8, 33, 112, SSD1306_WHITE);
    oled.drawFastHLine(8, 34, 112, SSD1306_WHITE);

    oled.fillRoundRect(knotX - 7, 25, 15, 14, 3, SSD1306_BLACK);
    oled.drawRoundRect(knotX - 7, 25, 15, 14, 3, SSD1306_WHITE);
    oled.fillCircle(knotX - 3, 30, 2, SSD1306_WHITE);
    oled.fillCircle(knotX + 3, 30, 2, SSD1306_WHITE);
    oled.drawFastHLine(knotX - 2, 35, 5, SSD1306_WHITE);

    if (nowMs - tugSparkMs_ < 90) {
      oled.drawPixel(knotX - 9, 24, SSD1306_WHITE);
      oled.drawPixel(knotX + 9, 24, SSD1306_WHITE);
    }
    oled.setCursor(4, 55); oled.print(F("MASH FAST!  H:Exit"));
    drawHoldExitBar(oled, p1, p2);
    oled.display();
  }

  // ==================== 3. BEAT TAP (15s BPM Rhythm Duel) ====================
  float    btPhase_;
  uint32_t btFlash1Ms_, btFlash2Ms_;

  void initBeat(uint32_t nowMs) { btPhase_ = 0.0f; roundMs_ = nowMs; btFlash1Ms_ = 0; btFlash2Ms_ = 0; }

  void runBeat(Adafruit_SSD1306& oled, const TouchEvents& p1, const ButtonEvents& p2, float dt, uint32_t nowMs) {
    btPhase_ += ((float)tempoBpm_ / 60.0f) * dt;
    if (btPhase_ >= 1.0f) btPhase_ -= 1.0f;

    float dist = fabsf(btPhase_ - 0.5f);
    if (p1.pressed) {
      if (dist < 0.10f)      { p1Score_ += 2; btFlash1Ms_ = nowMs; if (sfx_) sfx_->play(SFX_SCORE); }
      else if (dist < 0.22f) { p1Score_ += 1; btFlash1Ms_ = nowMs; if (sfx_) sfx_->play(SFX_MENU_TICK); }
      else                   { p1Score_ = max(0, p1Score_ - 1);    if (sfx_) sfx_->play(SFX_ANNOYED); }
    }
    if (p2.pressed) {
      if (dist < 0.10f)      { p2Score_ += 2; btFlash2Ms_ = nowMs; if (sfx_) sfx_->play(SFX_SCORE); }
      else if (dist < 0.22f) { p2Score_ += 1; btFlash2Ms_ = nowMs; if (sfx_) sfx_->play(SFX_MENU_TICK); }
      else                   { p2Score_ = max(0, p2Score_ - 1);    if (sfx_) sfx_->play(SFX_ANNOYED); }
    }

    uint32_t el = nowMs - roundMs_;
    if (el >= 15000UL) {
      finishMatch((p1Score_ > p2Score_) ? 1 : ((p2Score_ > p1Score_) ? 2 : 0));
      return;
    }
    uint8_t remSec = (uint8_t)((15000UL - el + 999) / 1000UL);

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE); oled.setTextSize(1);
    oled.setCursor(2, 2);  oled.printf("P1:%d", p1Score_);
    oled.setCursor(52, 2); oled.printf("%2us", remSec);
    oled.setCursor(96, 2); oled.printf("P2:%d", p2Score_);
    oled.drawFastHLine(0, 11, 128, SSD1306_WHITE);

    oled.drawRoundRect(8, 22, 112, 18, 4, SSD1306_WHITE);
    oled.drawRect(56, 20, 16, 22, SSD1306_WHITE);
    int16_t bx = 12 + (int16_t)roundf(btPhase_ * 100.0f);
    oled.fillRect(bx - 2, 24, 5, 14, SSD1306_WHITE);

    if (nowMs - btFlash1Ms_ < 160) oled.fillRoundRect(4, 43, 30, 9, 2, SSD1306_WHITE);
    if (nowMs - btFlash2Ms_ < 160) oled.fillRoundRect(94, 43, 30, 9, 2, SSD1306_WHITE);

    oled.setCursor(4, 55); oled.printf("%uBPM TAP CENTER!", tempoBpm_);
    drawHoldExitBar(oled, p1, p2);
    oled.display();
  }

  // ==================== 4. DJ TURNTABLE CLASH ====================
  float   djAng1_, djAng2_;
  uint8_t djEq1_, djEq2_;

  void initDjClash() { djAng1_ = 0.0f; djAng2_ = 3.14f; djEq1_ = 0; djEq2_ = 0; }

  void runDjClash(Adafruit_SSD1306& oled, const TouchEvents& p1, const ButtonEvents& p2, float dt, uint32_t nowMs) {
    float spd = 3.4f * constrain((float)tempoBpm_ / 118.0f, 0.70f, 1.60f);
    djAng1_ += spd * dt;         if (djAng1_ >= 6.283185f) djAng1_ -= 6.283185f;
    djAng2_ += spd * 1.07f * dt; if (djAng2_ >= 6.283185f) djAng2_ -= 6.283185f;

    auto hitNotch = [](float ang) -> bool { return fabsf(ang - 4.712389f) < 0.55f; };
    if (p1.pressed) {
      if (hitNotch(djAng1_)) { djEq1_++; p1Score_ = djEq1_; if (sfx_) sfx_->play(SFX_SCORE); }
      else                   { if (djEq1_ > 0) djEq1_--; p1Score_ = djEq1_; if (sfx_) sfx_->play(SFX_ANNOYED); }
    }
    if (p2.pressed) {
      if (hitNotch(djAng2_)) { djEq2_++; p2Score_ = djEq2_; if (sfx_) sfx_->play(SFX_SCORE); }
      else                   { if (djEq2_ > 0) djEq2_--; p2Score_ = djEq2_; if (sfx_) sfx_->play(SFX_ANNOYED); }
    }
    if (djEq1_ >= 10) { finishMatch(1); return; }
    if (djEq2_ >= 10) { finishMatch(2); return; }

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE); oled.setTextSize(1);
    oled.setCursor(2, 1);  oled.print(F("P1 DECK"));
    oled.setCursor(86, 1); oled.print(F("P2 DECK"));
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    auto drawDeck = [&](int16_t cx, float ang) {
      int16_t cy = 34;
      oled.drawCircle(cx, cy, 15, SSD1306_WHITE);
      oled.drawCircle(cx, cy, 6,  SSD1306_WHITE);
      oled.fillTriangle(cx, cy - 17, cx - 2, cy - 20, cx + 2, cy - 20, SSD1306_WHITE);
      oled.drawLine(cx, cy, cx + (int16_t)(cosf(ang) * 14), cy + (int16_t)(sinf(ang) * 14), SSD1306_WHITE);
    };
    drawDeck(24, djAng1_);
    drawDeck(104, djAng2_);

    oled.drawRect(52, 14, 9, 36, SSD1306_WHITE);
    oled.drawRect(67, 14, 9, 36, SSD1306_WHITE);
    for (uint8_t i = 0; i < djEq1_; i++) oled.fillRect(54, 47 - i * 3, 5, 2, SSD1306_WHITE);
    for (uint8_t i = 0; i < djEq2_; i++) oled.fillRect(69, 47 - i * 3, 5, 2, SSD1306_WHITE);

    oled.setCursor(6, 56); oled.print(F("HIT TOP NOTCH! H:Ex"));
    drawHoldExitBar(oled, p1, p2);
    oled.display();
    (void)nowMs;
  }

  // ==================== 5. PING PONG 2P (Tap flips paddle dir, first to 5!) ====================
  float ppY1_, ppY2_, ppDir1_, ppDir2_;
  float ppBx_, ppBy_, ppVx_, ppVy_;

  void resetPongBall(int dir) {
    ppBx_ = 64.0f; ppBy_ = 36.0f;
    ppVx_ = dir * 56.0f;
    ppVy_ = (random(0, 2) ? 1.0f : -1.0f) * random(24, 42);
  }

  void initPong2P() {
    ppY1_ = 30.0f; ppY2_ = 30.0f;
    ppDir1_ = -1.0f; ppDir2_ = 1.0f;
    resetPongBall(random(0, 2) ? 1 : -1);
  }

  void runPong2P(Adafruit_SSD1306& oled, const TouchEvents& p1, const ButtonEvents& p2, float dt, uint32_t nowMs) {
    const float padH = 14.0f, padSpd = 54.0f;
    if (p1.pressed) ppDir1_ = -ppDir1_;
    if (p2.pressed) ppDir2_ = -ppDir2_;

    ppY1_ += ppDir1_ * padSpd * dt;
    ppY2_ += ppDir2_ * padSpd * dt;
    if (ppY1_ < 12.0f) { ppY1_ = 12.0f; ppDir1_ =  1.0f; }
    if (ppY1_ > 62.0f - padH) { ppY1_ = 62.0f - padH; ppDir1_ = -1.0f; }
    if (ppY2_ < 12.0f) { ppY2_ = 12.0f; ppDir2_ =  1.0f; }
    if (ppY2_ > 62.0f - padH) { ppY2_ = 62.0f - padH; ppDir2_ = -1.0f; }

    ppBx_ += ppVx_ * dt;
    ppBy_ += ppVy_ * dt;
    if (ppBy_ <= 13.0f) { ppBy_ = 13.0f; ppVy_ = fabsf(ppVy_); }
    if (ppBy_ >= 61.0f) { ppBy_ = 61.0f; ppVy_ = -fabsf(ppVy_); }

    if (ppVx_ < 0 && ppBx_ <= 9.0f && ppBx_ >= 4.0f && ppBy_ >= ppY1_ - 2 && ppBy_ <= ppY1_ + padH + 2) {
      ppBx_ = 9.0f; ppVx_ = min(108.0f, fabsf(ppVx_) * 1.06f);
      ppVy_ += ((ppBy_ - (ppY1_ + padH * 0.5f)) * 3.5f);
      if (sfx_) sfx_->play(SFX_TAP);
    }
    if (ppVx_ > 0 && ppBx_ >= 119.0f && ppBx_ <= 124.0f && ppBy_ >= ppY2_ - 2 && ppBy_ <= ppY2_ + padH + 2) {
      ppBx_ = 119.0f; ppVx_ = -min(108.0f, fabsf(ppVx_) * 1.06f);
      ppVy_ += ((ppBy_ - (ppY2_ + padH * 0.5f)) * 3.5f);
      if (sfx_) sfx_->play(SFX_MENU_TICK);
    }

    if (ppBx_ < 1.0f) {
      p2Score_++; if (sfx_) sfx_->play(SFX_SCORE);
      if (p2Score_ >= 5) { finishMatch(2); return; }
      resetPongBall(-1);
    } else if (ppBx_ > 127.0f) {
      p1Score_++; if (sfx_) sfx_->play(SFX_SCORE);
      if (p1Score_ >= 5) { finishMatch(1); return; }
      resetPongBall(1);
    }

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE); oled.setTextSize(1);
    oled.setCursor(2, 1);  oled.printf("P1:%d", p1Score_);
    oled.setCursor(40, 1); oled.print(F("PONG 2P"));
    oled.setCursor(98, 1); oled.printf("P2:%d", p2Score_);
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);
    for (int16_t y = 13; y < 63; y += 5) oled.drawFastVLine(64, y, 2, SSD1306_WHITE);

    oled.fillRect(4,   (int16_t)ppY1_, 3, (int16_t)padH, SSD1306_WHITE);
    oled.fillRect(121, (int16_t)ppY2_, 3, (int16_t)padH, SSD1306_WHITE);
    oled.fillCircle((int16_t)ppBx_, (int16_t)ppBy_, 2, SSD1306_WHITE);
    drawHoldExitBar(oled, p1, p2);
    oled.display();
    (void)nowMs;
  }

  // ==================== 6. AIR HOCKEY MINI (Goal slots + fast puck, to 5!) ====================
  void initHockey() { initPong2P(); ppVx_ *= 1.15f; }

  void runHockey(Adafruit_SSD1306& oled, const TouchEvents& p1, const ButtonEvents& p2, float dt, uint32_t nowMs) {
    const float padSpd = 64.0f;
    if (p1.pressed) ppDir1_ = -ppDir1_;
    if (p2.pressed) ppDir2_ = -ppDir2_;

    ppY1_ += ppDir1_ * padSpd * dt;
    ppY2_ += ppDir2_ * padSpd * dt;
    if (ppY1_ < 16.0f) { ppY1_ = 16.0f; ppDir1_ =  1.0f; }
    if (ppY1_ > 57.0f) { ppY1_ = 57.0f; ppDir1_ = -1.0f; }
    if (ppY2_ < 16.0f) { ppY2_ = 16.0f; ppDir2_ =  1.0f; }
    if (ppY2_ > 57.0f) { ppY2_ = 57.0f; ppDir2_ = -1.0f; }

    ppBx_ += ppVx_ * dt;
    ppBy_ += ppVy_ * dt;
    if (ppBy_ <= 14.0f) { ppBy_ = 14.0f; ppVy_ = fabsf(ppVy_); }
    if (ppBy_ >= 59.0f) { ppBy_ = 59.0f; ppVy_ = -fabsf(ppVy_); }

    // Goal slot is y = 26..48; outside goal slot bounces off end-rink wall!
    bool inGoalY = (ppBy_ >= 26.0f && ppBy_ <= 48.0f);
    if (ppBx_ <= 3.0f && !inGoalY)   { ppBx_ = 3.0f;   ppVx_ =  fabsf(ppVx_); if (sfx_) sfx_->play(SFX_TAP); }
    if (ppBx_ >= 125.0f && !inGoalY) { ppBx_ = 125.0f; ppVx_ = -fabsf(ppVx_); if (sfx_) sfx_->play(SFX_TAP); }

    // Round strikers at x = 14 and x = 114
    auto hitStriker = [&](float sx, float sy, float pushSign) {
      float dx = ppBx_ - sx, dy = ppBy_ - sy;
      if (dx * dx + dy * dy <= 64.0f) { // r = 5 + 3
        ppBx_ = sx + pushSign * 9.0f;
        ppVx_ = pushSign * min(115.0f, max(62.0f, fabsf(ppVx_) * 1.07f));
        ppVy_ = constrain(dy * 9.0f, -65.0f, 65.0f);
        if (sfx_) sfx_->play(SFX_MENU_TICK);
      }
    };
    hitStriker(14.0f, ppY1_,  1.0f);
    hitStriker(114.0f, ppY2_, -1.0f);

    if (ppBx_ < 1.0f && inGoalY) {
      p2Score_++; if (sfx_) sfx_->play(SFX_SCORE);
      if (p2Score_ >= 5) { finishMatch(2); return; }
      resetPongBall(-1);
    } else if (ppBx_ > 127.0f && inGoalY) {
      p1Score_++; if (sfx_) sfx_->play(SFX_SCORE);
      if (p1Score_ >= 5) { finishMatch(1); return; }
      resetPongBall(1);
    }

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE); oled.setTextSize(1);
    oled.setCursor(2, 1);  oled.printf("P1:%d", p1Score_);
    oled.setCursor(34, 1); oled.print(F("AIR HOCKEY"));
    oled.setCursor(98, 1); oled.printf("P2:%d", p2Score_);

    // Rink outline with left/right open goal mouths
    oled.drawFastHLine(1, 11, 126, SSD1306_WHITE);
    oled.drawFastHLine(1, 62, 126, SSD1306_WHITE);
    oled.drawFastVLine(1, 11, 15, SSD1306_WHITE);   oled.drawFastVLine(1, 48, 15, SSD1306_WHITE);
    oled.drawFastVLine(126, 11, 15, SSD1306_WHITE); oled.drawFastVLine(126, 48, 15, SSD1306_WHITE);
    oled.drawFastVLine(64, 12, 50, SSD1306_WHITE);
    oled.drawCircle(64, 37, 9, SSD1306_WHITE);

    // Round strikers & puck
    oled.fillCircle(14,  (int16_t)ppY1_, 4, SSD1306_WHITE); oled.drawPixel(14, (int16_t)ppY1_, SSD1306_BLACK);
    oled.fillCircle(114, (int16_t)ppY2_, 4, SSD1306_WHITE); oled.drawPixel(114, (int16_t)ppY2_, SSD1306_BLACK);
    oled.fillCircle((int16_t)ppBx_, (int16_t)ppBy_, 3, SSD1306_WHITE);
    drawHoldExitBar(oled, p1, p2);
    oled.display();
    (void)nowMs;
  }

  // ==================== 7. NEON VOLLEY (Center-net gravity volleyball, to 5!) ====================
  float vlP1Y_, vlP1Vy_, vlP2Y_, vlP2Vy_;

  void serveVolley(int side) {
    ppBx_ = (side < 0) ? 28.0f : 100.0f;
    ppBy_ = 20.0f;
    ppVx_ = (side < 0) ? 24.0f : -24.0f;
    ppVy_ = -18.0f;
  }

  void initVolley() {
    vlP1Y_ = 55.0f; vlP1Vy_ = 0.0f;
    vlP2Y_ = 55.0f; vlP2Vy_ = 0.0f;
    serveVolley(random(0, 2) ? -1 : 1);
  }

  void runVolley(Adafruit_SSD1306& oled, const TouchEvents& p1, const ButtonEvents& p2, float dt, uint32_t nowMs) {
    // Players jump-spike on tap!
    if (p1.pressed && vlP1Y_ >= 53.0f) { vlP1Vy_ = -112.0f; if (sfx_) sfx_->play(SFX_TAP); }
    if (p2.pressed && vlP2Y_ >= 53.0f) { vlP2Vy_ = -112.0f; if (sfx_) sfx_->play(SFX_MENU_TICK); }

    vlP1Vy_ += 270.0f * dt; vlP1Y_ += vlP1Vy_ * dt;
    if (vlP1Y_ > 55.0f) { vlP1Y_ = 55.0f; vlP1Vy_ = 0.0f; }
    vlP2Vy_ += 270.0f * dt; vlP2Y_ += vlP2Vy_ * dt;
    if (vlP2Y_ > 55.0f) { vlP2Y_ = 55.0f; vlP2Vy_ = 0.0f; }

    // Volleyball gravity & wall/net physics
    ppVy_ += 82.0f * dt;
    ppBx_ += ppVx_ * dt;
    ppBy_ += ppVy_ * dt;

    if (ppBx_ < 5.0f)   { ppBx_ = 5.0f;   ppVx_ =  fabsf(ppVx_); }
    if (ppBx_ > 123.0f) { ppBx_ = 123.0f; ppVx_ = -fabsf(ppVx_); }
    if (ppBy_ < 14.0f)  { ppBy_ = 14.0f;  ppVy_ =  fabsf(ppVy_) * 0.7f; }

    // Center net at x=64, y=40..62
    if (fabsf(ppBx_ - 64.0f) < 4.0f && ppBy_ >= 38.0f) {
      if (ppBy_ < 42.0f) { ppBy_ = 38.0f; ppVy_ = -fabsf(ppVy_) * 0.85f; }
      else               { ppVx_ = (ppBx_ < 64.0f) ? -fabsf(ppVx_) : fabsf(ppVx_); }
    }

    // Player head spikes (P1 at x=28, P2 at x=100; generous hit radius so rallies feel super fun!)
    auto spike = [&](float px, float py, float sendX) {
      float dx = ppBx_ - px, dy = ppBy_ - py;
      if (dx * dx + dy * dy <= 144.0f && ppVy_ > -10.0f) {
        ppBy_ = py - 9.0f;
        ppVx_ = sendX * random(36, 52);
        ppVy_ = -68.0f - (py < 48.0f ? 14.0f : 0.0f);
        if (sfx_) sfx_->play(SFX_SCORE);
      }
    };
    spike(28.0f,  vlP1Y_,  1.0f);
    spike(100.0f, vlP2Y_, -1.0f);

    // Ball touches court floor -> opponent scores!
    if (ppBy_ >= 60.0f) {
      if (ppBx_ < 64.0f) {
        p2Score_++; if (sfx_) sfx_->play(SFX_ANNOYED);
        if (p2Score_ >= 5) { finishMatch(2); return; }
        serveVolley(1);
      } else {
        p1Score_++; if (sfx_) sfx_->play(SFX_ANNOYED);
        if (p1Score_ >= 5) { finishMatch(1); return; }
        serveVolley(-1);
      }
    }

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE); oled.setTextSize(1);
    oled.setCursor(2, 1);  oled.printf("P1:%d", p1Score_);
    oled.setCursor(32, 1); oled.print(F("NEON VOLLEY"));
    oled.setCursor(98, 1); oled.printf("P2:%d", p2Score_);
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    // Court floor + net
    oled.drawFastHLine(0, 62, 128, SSD1306_WHITE);
    oled.fillRect(63, 40, 2, 22, SSD1306_WHITE);

    // Cute bouncy bot blobs for P1 & P2 + glowing volleyball
    oled.fillCircle(28,  (int16_t)vlP1Y_, 6, SSD1306_WHITE);
    oled.drawPixel(30,   (int16_t)vlP1Y_ - 2, SSD1306_BLACK);
    oled.fillCircle(100, (int16_t)vlP2Y_, 6, SSD1306_WHITE);
    oled.drawPixel(98,   (int16_t)vlP2Y_ - 2, SSD1306_BLACK);
    oled.drawCircle((int16_t)ppBx_, (int16_t)ppBy_, 3, SSD1306_WHITE);
    oled.drawPixel((int16_t)ppBx_, (int16_t)ppBy_, SSD1306_WHITE);

    drawHoldExitBar(oled, p1, p2);
    oled.display();
    (void)nowMs;
  }

  // ==================== 8. TENNIS 2P (P1=G4, P2=G5, Court & Tennis Scoring!) ====================
  static const char* tennisPt2P(int p) {
    static const char* const PTS[5] = {"0", "15", "30", "40", "W"};
    return PTS[constrain(p, 0, 4)];
  }

  void initTennis2P() { initPong2P(); }

  void runTennis2P(Adafruit_SSD1306& oled, const TouchEvents& p1, const ButtonEvents& p2, float dt, uint32_t nowMs) {
    const float padH = 13.0f, padSpd = 58.0f;
    if (p1.pressed) ppDir1_ = -ppDir1_;
    if (p2.pressed) ppDir2_ = -ppDir2_;

    ppY1_ += ppDir1_ * padSpd * dt;
    ppY2_ += ppDir2_ * padSpd * dt;
    if (ppY1_ < 13.0f) { ppY1_ = 13.0f; ppDir1_ =  1.0f; }
    if (ppY1_ > 61.0f - padH) { ppY1_ = 61.0f - padH; ppDir1_ = -1.0f; }
    if (ppY2_ < 13.0f) { ppY2_ = 13.0f; ppDir2_ =  1.0f; }
    if (ppY2_ > 61.0f - padH) { ppY2_ = 61.0f - padH; ppDir2_ = -1.0f; }

    ppBx_ += ppVx_ * dt;
    ppBy_ += ppVy_ * dt;
    if (ppBy_ <= 14.0f) { ppBy_ = 14.0f; ppVy_ =  fabsf(ppVy_); }
    if (ppBy_ >= 60.0f) { ppBy_ = 60.0f; ppVy_ = -fabsf(ppVy_); }

    if (ppVx_ < 0 && ppBx_ <= 11.0f && ppBx_ >= 6.0f && ppBy_ >= ppY1_ - 2 && ppBy_ <= ppY1_ + padH + 2) {
      ppBx_ = 11.0f; ppVx_ = min(114.0f, fabsf(ppVx_) * 1.07f);
      ppVy_ = constrain(ppVy_ + (ppBy_ - (ppY1_ + padH * 0.5f)) * 3.8f, -66.0f, 66.0f);
      if (sfx_) sfx_->play(SFX_TAP);
    }
    if (ppVx_ > 0 && ppBx_ >= 117.0f && ppBx_ <= 122.0f && ppBy_ >= ppY2_ - 2 && ppBy_ <= ppY2_ + padH + 2) {
      ppBx_ = 117.0f; ppVx_ = -min(114.0f, fabsf(ppVx_) * 1.07f);
      ppVy_ = constrain(ppVy_ + (ppBy_ - (ppY2_ + padH * 0.5f)) * 3.8f, -66.0f, 66.0f);
      if (sfx_) sfx_->play(SFX_MENU_TICK);
    }

    if (ppBx_ < 2.0f) {
      p2Score_++; if (sfx_) sfx_->play(SFX_SCORE);
      if (p2Score_ >= 4) { finishMatch(2); return; }
      resetPongBall(-1);
    } else if (ppBx_ > 126.0f) {
      p1Score_++; if (sfx_) sfx_->play(SFX_SCORE);
      if (p1Score_ >= 4) { finishMatch(1); return; }
      resetPongBall(1);
    }

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE); oled.setTextSize(1);
    oled.setCursor(2, 1);  oled.printf("P1:%s", tennisPt2P(p1Score_));
    oled.setCursor(38, 1); oled.print(F("TENNIS 2P"));
    oled.setCursor(92, 1); oled.printf("P2:%s", tennisPt2P(p2Score_));

    // Top-down tennis court markings
    oled.drawRect(2, 11, 124, 52, SSD1306_WHITE);
    oled.drawFastVLine(34, 17, 40, SSD1306_WHITE);
    oled.drawFastVLine(94, 17, 40, SSD1306_WHITE);
    oled.drawFastHLine(34, 37, 60, SSD1306_WHITE);
    for (int16_t y = 12; y < 62; y += 3) oled.drawPixel(64, y, SSD1306_WHITE);

    oled.fillRoundRect(6,   (int16_t)ppY1_, 3, (int16_t)padH, 1, SSD1306_WHITE);
    oled.fillRoundRect(119, (int16_t)ppY2_, 3, (int16_t)padH, 1, SSD1306_WHITE);
    int16_t arcR = (fabsf(ppBx_ - 64.0f) < 18.0f) ? 3 : 2;
    oled.fillCircle((int16_t)ppBx_, (int16_t)ppBy_, arcR, SSD1306_WHITE);

    drawHoldExitBar(oled, p1, p2);
    oled.display();
    (void)nowMs;
  }

  void drawPauseOverlay(Adafruit_SSD1306& oled) {
    static const char* const OPTS[3] = {"Resume Duel", "Restart Duel", "Exit to Menu"};
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(34, 2); oled.print(F("2P PAUSED"));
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

  SoundEngine* sfx_           = nullptr;
  Game2PId     active_        = GAME2P_REFLEX;
  bool         over_          = false;
  bool         paused_        = false;
  uint8_t      pauseSel_      = 0;
  bool         exitRequested_ = false;
  bool         chordArmed_    = false;
  uint8_t      winner_    = 0;
  uint32_t     overMs_    = 0;
  int          p1Score_   = 0;
  int          p2Score_   = 0;
  uint32_t     stateMs_   = 0;
  uint32_t      roundMs_     = 0;
  uint16_t      tempoBpm_    = 118;
  MatchResultCb resultCb_    = nullptr;
  const char*   reactionTag_ = "";
};
