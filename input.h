#pragma once
#include <Arduino.h>
#include "config.h"

// ============================================================================
// Single-Touch Gesture Engine (TTP223 on GPIO 4, active HIGH)
// ============================================================================

struct TouchEvents {
  bool     pressed       = false;
  bool     tap           = false;
  bool     selectHold    = false; // >= 450ms
  bool     cuddleHold    = false; // >= 520ms
  bool     exitHold      = false; // >= 1450ms
  bool     musicExitHold = false; // >= 2000ms (exit Music without firing Prev)
  bool     released      = false;
  bool     tripleTap     = false; // 3 fast taps (mid-game exit for hold-games)

  bool     down          = false;
  uint32_t heldMs        = 0;
  uint32_t lastHeldMs    = 0;     // duration of hold when released == true
  uint8_t  rapidTapCount = 0;
};

class TouchManager {
public:
  void begin() {
    pinMode(PIN_TOUCH, INPUT_PULLDOWN);
  }

  void injectTap()        { virtTap_ = true; }
  void injectSelectHold() { virtSelect_ = true; }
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
      if (!exitFired_ && ev.heldMs >= TOUCH_EXIT_HOLD_MS) {
        exitFired_ = true;
        ev.exitHold = true;
      }
      if (!musicExitFired_ && ev.heldMs >= TOUCH_MUSIC_EXIT_MS) {
        musicExitFired_ = true;
        ev.musicExitHold = true;
      }
    }

    if (rapidTaps_ > 0 && (nowMs - lastTapMs_ > TOUCH_POKE_WINDOW_MS)) {
      rapidTaps_ = 0;
    }
    if (fastTaps_ > 0 && (nowMs - fastTapMs_ > 500)) {
      fastTaps_ = 0;
    }
    ev.rapidTapCount = rapidTaps_;

    if (virtTap_)    { ev.tap = true; ev.pressed = true; virtTap_ = false; }
    if (virtSelect_) { ev.selectHold = true; virtSelect_ = false; }
    if (virtExit_)   { ev.exitHold = true; ev.musicExitHold = true; ev.tripleTap = true; virtExit_ = false; }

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
  bool     exitFired_      = false;
  bool     musicExitFired_ = false;

  uint8_t  rapidTaps_   = 0;
  uint32_t lastTapMs_   = 0;
  uint8_t  fastTaps_    = 0;
  uint32_t fastTapMs_   = 0;

  bool     virtTap_     = false;
  bool     virtSelect_  = false;
  bool     virtExit_    = false;
};
