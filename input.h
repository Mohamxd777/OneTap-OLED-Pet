#pragma once
#include <Arduino.h>
#include "config.h"

// ============================================================================
// Single-Touch Gesture Engine (TTP223 on GPIO 4, active HIGH)
// Detects crisp edge events + hold milestones for 1-finger control everywhere:
//   - pressed    : finger just touched down (instant 0-lag for Flappy/Dino!)
//   - tap        : short tap released (< 450ms)
//   - selectHold : held >= 450ms (Select in menus / Secondary action in apps)
//   - cuddleHold : held >= 520ms (Petting/cuddling in Pet mode)
//   - exitHold   : held >= 1450ms (Toggle Pet Mode <-> Main Menu / Exit App)
//   - tripleTap  : 3 quick taps within 800ms (safe mid-game exit for hold-games)
//   - down       : live continuous state (for smooth Pong/Breakout/Space glide)
// ============================================================================

struct TouchEvents {
  bool     pressed       = false;
  bool     tap           = false;
  bool     selectHold    = false;
  bool     cuddleHold    = false;
  bool     exitHold      = false;
  bool     released      = false;
  bool     tripleTap     = false;

  bool     down          = false;
  uint32_t heldMs        = 0;
  uint8_t  rapidTapCount = 0;
};

class TouchManager {
public:
  void begin() {
    pinMode(PIN_TOUCH, INPUT_PULLDOWN);
  }

  // Serial remote test injections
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
          downMs_      = nowMs;
          selectFired_ = false;
          cuddleFired_ = false;
          exitFired_   = false;
          ev.pressed   = true;
        } else {
          ev.released = true;
          if (!selectFired_ && !exitFired_) {
            ev.tap = true;
            // Track rapid pokes (for Pet mode annoyance)
            if (nowMs - lastTapMs_ <= TOUCH_POKE_WINDOW_MS) rapidTaps_++;
            else rapidTaps_ = 1;
            lastTapMs_ = nowMs;

            // Track fast triple-tap (for exiting hold-based games cleanly)
            if (nowMs - fastTapMs_ <= 420) fastTaps_++;
            else fastTaps_ = 1;
            fastTapMs_ = nowMs;
            if (fastTaps_ >= 3) {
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
        ev.cuddleHold = true;
      }
      if (!exitFired_ && ev.heldMs >= TOUCH_EXIT_HOLD_MS) {
        exitFired_ = true;
        ev.exitHold = true;
      }
    }

    if (rapidTaps_ > 0 && (nowMs - lastTapMs_ > TOUCH_POKE_WINDOW_MS)) {
      rapidTaps_ = 0;
    }
    ev.rapidTapCount = rapidTaps_;

    // Merge virtual Serial injections
    if (virtTap_)    { ev.tap = true; ev.pressed = true; virtTap_ = false; }
    if (virtSelect_) { ev.selectHold = true; virtSelect_ = false; }
    if (virtExit_)   { ev.exitHold = true; ev.tripleTap = true; virtExit_ = false; }

    return ev;
  }

  void resetRapidTaps() { rapidTaps_ = 0; }

private:
  bool     rawPrev_     = false;
  bool     stable_      = false;
  uint32_t debMs_       = 0;
  uint32_t downMs_      = 0;
  bool     selectFired_ = false;
  bool     cuddleFired_ = false;
  bool     exitFired_   = false;

  uint8_t  rapidTaps_   = 0;
  uint32_t lastTapMs_   = 0;
  uint8_t  fastTaps_    = 0;
  uint32_t fastTapMs_   = 0;

  bool     virtTap_     = false;
  bool     virtSelect_  = false;
  bool     virtExit_    = false;
};
