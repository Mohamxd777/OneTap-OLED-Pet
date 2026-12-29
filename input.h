#pragma once
#include <Arduino.h>
#include "config.h"

// ============================================================================
// Dual Input Engine:
//   - TouchManager  : TTP223 Capacitive Touch on GPIO 4 (active HIGH, P1)
//   - ButtonManager : Physical Nav/Back/Media Button on GPIO 5
//                     (active LOW to GND with INPUT_PULLUP, P2 in 2P games)
// Both use strictly non-blocking debounce and support ~800ms hold-to-exit!
// ============================================================================

struct TouchEvents {
  bool     pressed       = false;
  bool     tap           = false;
  bool     selectHold    = false; // >= 450ms
  bool     cuddleHold    = false; // >= 520ms
  bool     hold800       = false; // >= 800ms (non-blocking game exit)
  bool     exitHold      = false; // >= 1450ms
  bool     musicExitHold = false; // >= 2000ms (exit Music without firing Prev)
  bool     released      = false;
  bool     tripleTap     = false; // 3 fast taps (alternate mid-game exit)

  bool     down          = false;
  uint32_t heldMs        = 0;
  uint32_t lastHeldMs    = 0;     // duration of hold when released == true
  uint8_t  rapidTapCount = 0;
};

struct ButtonEvents {
  bool     pressed    = false;    // rising edge (button pressed LOW)
  bool     shortPress = false;    // clean short press on release (< 800ms)
  bool     hold800    = false;    // non-blocking >= 800ms hold (game exit)
  bool     released   = false;
  bool     down       = false;
  uint32_t heldMs     = 0;
};

class TouchManager {
public:
  void begin() {
    pinMode(PIN_TOUCH, INPUT_PULLDOWN);
  }

  void injectTap()        { virtTap_ = true; }
  void injectSelectHold() { virtSelect_ = true; }
  void injectHold800()    { virtHold800_ = true; }
  void injectExitHold()   { virtExit_ = true; }

  TouchEvents update(uint32_t nowMs) {
    TouchEvents ev;

    bool raw = (digitalRead(PIN_TOUCH) == HIGH);
    if (raw != rawPrev_) {
      rawPrev_ = raw;
      debMs_   = nowMs;
    }

    if (nowMs - debMs_ >= TOUCH_DEBOUNCE_MS) {
      if (raw != stable_) {
        stable_ = raw;
        if (stable_) {
          downMs_         = nowMs;
          selectFired_    = false;
          cuddleFired_    = false;
          hold800Fired_   = false;
          exitFired_      = false;
          musicExitFired_ = false;
          ev.pressed      = true;
        } else {
          ev.released   = true;
          ev.lastHeldMs = nowMs - downMs_;
          if (!selectFired_ && !exitFired_) {
            ev.tap = true;
            if (nowMs - lastTapMs_ <= TOUCH_POKE_WINDOW_MS) rapidTaps_++;
            else rapidTaps_ = 1;
            lastTapMs_ = nowMs;

            if (nowMs - fastTapMs_ <= 480) fastTaps_++;
            else fastTaps_ = 1;
            fastTapMs_ = nowMs;

            if (fastTaps_ == 3) {
              ev.tripleTap = true;
              fastTaps_ = 0;
            }
          }
        }
      }
    }

    ev.down = stable_;
    if (stable_) {
      ev.heldMs = nowMs - downMs_;
      if (!selectFired_ && ev.heldMs >= TOUCH_SELECT_HOLD_MS) {
        selectFired_ = true;
        ev.selectHold = true;
      }
      if (!cuddleFired_ && ev.heldMs >= TOUCH_CUDDLE_HOLD_MS) {
        cuddleFired_ = true;
        rapidTaps_ = 0;
        fastTaps_  = 0;
        ev.cuddleHold = true;
      }
      if (!hold800Fired_ && ev.heldMs >= GAME_HOLD_EXIT_MS) {
        hold800Fired_ = true;
        ev.hold800 = true;
      }
      if (!exitFired_ && ev.heldMs >= TOUCH_EXIT_HOLD_MS) {
        exitFired_ = true;
        ev.exitHold = true;
      }
      if (!musicExitFired_ && ev.heldMs >= TOUCH_MUSIC_EXIT_MS) {
        musicExitFired_ = true;
        ev.musicExitHold = true;
      }
    }

    if (rapidTaps_ > 0 && (nowMs - lastTapMs_ > TOUCH_POKE_WINDOW_MS)) rapidTaps_ = 0;
    if (fastTaps_ > 0 && (nowMs - fastTapMs_ > 500))                   fastTaps_ = 0;
    ev.rapidTapCount = rapidTaps_;

    if (virtTap_)     { ev.tap = true; ev.pressed = true; virtTap_ = false; }
    if (virtSelect_)  { ev.selectHold = true; virtSelect_ = false; }
    if (virtHold800_) { ev.hold800 = true; virtHold800_ = false; }
    if (virtExit_)    { ev.exitHold = true; ev.hold800 = true; ev.musicExitHold = true; ev.tripleTap = true; virtExit_ = false; }

    return ev;
  }

  void resetRapidTaps() { rapidTaps_ = 0; fastTaps_ = 0; }

private:
  bool     rawPrev_        = false;
  bool     stable_         = false;
  uint32_t debMs_          = 0;
  uint32_t downMs_         = 0;
  bool     selectFired_    = false;
  bool     cuddleFired_    = false;
  bool     hold800Fired_   = false;
  bool     exitFired_      = false;
  bool     musicExitFired_ = false;

  uint8_t  rapidTaps_   = 0;
  uint32_t lastTapMs_   = 0;
  uint8_t  fastTaps_    = 0;
  uint32_t fastTapMs_   = 0;

  bool     virtTap_     = false;
  bool     virtSelect_  = false;
  bool     virtHold800_ = false;
  bool     virtExit_    = false;
};

class ButtonManager {
public:
  void begin() {
    pinMode(PIN_NAV_BTN, INPUT_PULLUP); // Active LOW to GND!
  }

  void injectShortPress() { virtShort_ = true; }
  void injectHold800()    { virtHold800_ = true; }

  ButtonEvents update(uint32_t nowMs) {
    ButtonEvents ev;

    bool raw = (digitalRead(PIN_NAV_BTN) == LOW);
    if (raw != rawPrev_) {
      rawPrev_ = raw;
      debMs_   = nowMs;
    }

    if (nowMs - debMs_ >= BTN_DEBOUNCE_MS) {
      if (raw != stable_) {
        stable_ = raw;
        if (stable_) {
          downMs_       = nowMs;
          hold800Fired_ = false;
          ev.pressed    = true;
        } else {
          ev.released = true;
          if (!hold800Fired_) ev.shortPress = true;
        }
      }
    }

    ev.down = stable_;
    if (stable_) {
      ev.heldMs = nowMs - downMs_;
      if (!hold800Fired_ && ev.heldMs >= GAME_HOLD_EXIT_MS) {
        hold800Fired_ = true;
        ev.hold800    = true;
      }
    }

    if (virtShort_)   { ev.pressed = true; ev.shortPress = true; virtShort_ = false; }
    if (virtHold800_) { ev.hold800 = true; virtHold800_ = false; }
    return ev;
  }

private:
  bool     rawPrev_      = false;
  bool     stable_       = false;
  uint32_t debMs_        = 0;
  uint32_t downMs_       = 0;
  bool     hold800Fired_ = false;

  bool     virtShort_    = false;
  bool     virtHold800_  = false;
};
