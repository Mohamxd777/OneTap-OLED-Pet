#pragma once
#include <Arduino.h>
#include <math.h>
#include <string.h>
#include "BatteryTypes.h"
#include "BatteryFilter.h"

// ============================================================================
// battery/BatteryModule.h
// Non-blocking LiPo Battery Sensing, Calibration, Filtering & State Machine.
//
// Features:
//   - Factory-calibrated analogReadMilliVolts() with 4x oversampling
//   - Two-stage Moving Average + EMA smoothing (zero flicker)
//   - Optional TP4056 CHRG / STDBY pin support (active LOW, internal pull-up)
//   - Graceful fallback when ADC pin is unwired, floating, or out-of-range
//     (never produces NaN/div-by-zero or false shutdown on USB-only power!)
//   - Hysteresis + sustained-low hold timer before entering CRITICAL_SHUTDOWN
//   - Clean state-change callback hook so main loop can pause heavy tasks
//     (Wi-Fi / BLE / visualizer / audio) cleanly before power-off!
//   - Built-in non-blocking mock/preview modes for instant UI testing.
// ============================================================================

namespace BatteryMod {

class BatteryModule {
public:
  using StateCallback = void (*)(BatteryState newState, BatteryState prevState, const BatteryTelemetry& info);

  void begin(const BatteryConfig& cfg = BatteryConfig()) {
    cfg_ = cfg;
    if (!isfinite(cfg_.dividerRatio) || cfg_.dividerRatio <= 0.05f)           cfg_.dividerRatio = 2.0f;
    if (!isfinite(cfg_.calibrationFactor) || cfg_.calibrationFactor <= 0.05f) cfg_.calibrationFactor = 1.0f;
    if (cfg_.vFull <= cfg_.vEmpty + 0.10f) { cfg_.vFull = 4.16f; cfg_.vEmpty = 3.30f; }

    filter_.reset(cfg_.fallbackVolts);
    filter_.setAlpha(cfg_.emaAlpha);

    memset(&tel_, 0, sizeof(tel_));
    tel_.rawVolts      = cfg_.fallbackVolts;
    tel_.filteredVolts = cfg_.fallbackVolts;
    tel_.level         = voltsToLevel(cfg_.fallbackVolts);
    tel_.segments      = levelToSegments(tel_.level);
    tel_.percent       = (uint8_t)roundf(tel_.level * 100.0f);
    tel_.state         = BATT_NORMAL;
    tel_.sensorValid   = false;
    tel_.mockActive    = false;
    tel_.isCharging    = false;

    if (cfg_.adcPin >= 0) {
      analogReadResolution(12);
      analogSetPinAttenuation(cfg_.adcPin, ADC_11db);
    }
    if (cfg_.chrgPin >= 0)  pinMode(cfg_.chrgPin,  INPUT_PULLUP);
    if (cfg_.stdbyPin >= 0) pinMode(cfg_.stdbyPin, INPUT_PULLUP);

    lastSampleMs_   = 0;
    critSinceMs_    = 0;
    validStreak_    = 0;
    invalidStreak_  = 0;

    // Take an initial non-blocking probe immediately
    sampleHardware(millis());
  }

  void setStateCallback(StateCallback cb) { stateCb_ = cb; }

  // Non-blocking main-loop tick (zero heap allocations, zero delay())
  void update(uint32_t nowMs) {
    if (tel_.mockActive) return; // Mock preview stays steady until changed/cleared
    if (lastSampleMs_ != 0 && (nowMs - lastSampleMs_ < cfg_.sampleIntervalMs)) return;
    lastSampleMs_ = nowMs;
    sampleHardware(nowMs);
  }

  // --- Clean Public Query API ---
  BatteryState            state() const     { return tel_.state; }
  const BatteryTelemetry& telemetry() const { return tel_; }
  const BatteryConfig&    config() const    { return cfg_; }
  bool                    isMock() const    { return tel_.mockActive; }

  // Convenience power fail-safe hooks for main loop / wifi / lyrics / audio
  bool shouldThrottleHeavyTasks() const {
    return tel_.state == BATT_LOW_WARNING || tel_.state == BATT_CRITICAL_SHUTDOWN;
  }
  bool shouldShutdownHeavyTasks() const {
    return tel_.state == BATT_CRITICAL_SHUTDOWN;
  }

  // --- Interactive Preview / Mock Controls (great for testing before soldering!) ---
  void setMockState(BatteryState s) {
    BatteryState prev = tel_.state;
    tel_.mockActive   = true;
    tel_.sensorValid  = false;
    switch (s) {
      case BATT_NORMAL:
        tel_.filteredVolts = 3.92f;
        tel_.isCharging    = false;
        break;
      case BATT_LOW_WARNING:
        tel_.filteredVolts = 3.46f;
        tel_.isCharging    = false;
        break;
      case BATT_CRITICAL_SHUTDOWN:
        tel_.filteredVolts = 3.28f;
        tel_.isCharging    = false;
        break;
      case BATT_CHARGING:
        tel_.filteredVolts = 3.84f;
        tel_.isCharging    = true;
        break;
      case BATT_FULL:
        tel_.filteredVolts = 4.20f;
        tel_.isCharging    = true;
        break;
    }
    tel_.rawVolts = tel_.filteredVolts;
    tel_.level    = voltsToLevel(tel_.filteredVolts);
    tel_.segments = levelToSegments(tel_.level);
    tel_.percent  = (uint8_t)roundf(tel_.level * 100.0f);
    tel_.state    = s;
    notifyIfChanged(prev, s);
  }

  void clearMock() {
    if (!tel_.mockActive) return;
    tel_.mockActive   = false;
    critSinceMs_      = 0;
    filter_.reset(cfg_.fallbackVolts);
    lastSampleMs_     = 0;
    sampleHardware(millis()); // evaluates live state & notifies callback once if changed
  }

  void cycleDemoState() {
    if (!tel_.mockActive) {
      setMockState(BATT_CHARGING);
      return;
    }
    switch (tel_.state) {
      case BATT_CHARGING:          setMockState(BATT_FULL); break;
      case BATT_FULL:              setMockState(BATT_LOW_WARNING); break;
      case BATT_LOW_WARNING:       setMockState(BATT_CRITICAL_SHUTDOWN); break;
      case BATT_CRITICAL_SHUTDOWN: setMockState(BATT_NORMAL); break;
      default:                     clearMock(); break; // Back to Live ADC
    }
  }

private:
  void sampleHardware(uint32_t nowMs) {
    BatteryState prev = tel_.state;

    // 1. Optional TP4056 hardware status pins (active LOW)
    bool hwChrg  = (cfg_.chrgPin  >= 0) && (digitalRead(cfg_.chrgPin)  == LOW);
    bool hwStdby = (cfg_.stdbyPin >= 0) && (digitalRead(cfg_.stdbyPin) == LOW);

    // 2. Read ADC with 4x oversampling (non-blocking, ~80us total)
    float instantV = -1.0f;
    if (cfg_.adcPin >= 0) {
      uint32_t mvSum = 0;
      for (uint8_t i = 0; i < 4; i++) mvSum += analogReadMilliVolts(cfg_.adcPin);
      float pinV = (mvSum * 0.25f) * 0.001f;
      instantV = pinV * cfg_.dividerRatio * cfg_.calibrationFactor;
    }

    bool plausible = isfinite(instantV) && (instantV >= cfg_.minValidV) && (instantV <= cfg_.maxValidV);
    if (plausible) {
      validStreak_   = min<uint8_t>(validStreak_ + 1, 20);
      invalidStreak_ = 0;
    } else {
      invalidStreak_ = min<uint8_t>(invalidStreak_ + 1, 20);
      validStreak_   = 0;
    }

    // Require 2 consecutive valid readings to trust a live battery; 4 invalid -> safe fallback
    if (validStreak_ >= 2) {
      tel_.sensorValid = true;
    } else if (invalidStreak_ >= 4 || !tel_.sensorValid) {
      tel_.sensorValid = false;
    }

    if (tel_.sensorValid && plausible) {
      tel_.rawVolts      = instantV;
      tel_.filteredVolts = filter_.push(instantV);
    } else {
      // Unwired / floating / out-of-range ADC -> safe fallback (never NaN or false cutoff!)
      tel_.rawVolts      = isfinite(instantV) && instantV >= 0.0f ? instantV : 0.0f;
      tel_.filteredVolts = cfg_.fallbackVolts;
    }

    tel_.level      = voltsToLevel(tel_.filteredVolts);
    tel_.segments   = levelToSegments(tel_.level);
    tel_.percent    = (uint8_t)roundf(tel_.level * 100.0f);
    tel_.isCharging = hwChrg || hwStdby;

    // 3. Evaluate non-blocking state machine with hysteresis & sustained-critical guard
    BatteryState next = evaluateState(tel_.filteredVolts, hwChrg, hwStdby, nowMs);
    tel_.state = next;
    notifyIfChanged(prev, next);
  }

  BatteryState evaluateState(float v, bool hwChrg, bool hwStdby, uint32_t nowMs) {
    // Hardware charge-status pins take immediate precedence when wired
    if (hwStdby) { critSinceMs_ = 0; return BATT_FULL; }
    if (hwChrg)  { critSinceMs_ = 0; return BATT_CHARGING; }

    // If ADC is unwired/floating (USB-only bench setup), stay safely in NORMAL
    if (!tel_.sensorValid) {
      critSinceMs_ = 0;
      return BATT_NORMAL;
    }

    // Full check with hysteresis
    if (v >= cfg_.vFull || (tel_.state == BATT_FULL && v >= cfg_.vFull - cfg_.hysteresisV)) {
      critSinceMs_ = 0;
      return BATT_FULL;
    }

    // Critical shutdown requires voltage <= cutoff continuously for criticalHoldMs
    if (v <= cfg_.vCriticalShutdown ||
        (tel_.state == BATT_CRITICAL_SHUTDOWN && v < cfg_.vCriticalShutdown + cfg_.hysteresisV)) {
      if (critSinceMs_ == 0) critSinceMs_ = nowMs;
      if (tel_.state == BATT_CRITICAL_SHUTDOWN || (nowMs - critSinceMs_ >= cfg_.criticalHoldMs)) {
        return BATT_CRITICAL_SHUTDOWN;
      }
      return BATT_LOW_WARNING;
    }
    critSinceMs_ = 0;

    // Low battery warning with hysteresis
    if (v <= cfg_.vLowWarning ||
        (tel_.state == BATT_LOW_WARNING && v < cfg_.vLowWarning + cfg_.hysteresisV)) {
      return BATT_LOW_WARNING;
    }

    return BATT_NORMAL;
  }

  // Piecewise single-cell LiPo discharge curve (more accurate than pure linear!)
  float voltsToLevel(float v) const {
    if (!isfinite(v)) return 0.5f;
    if (v >= cfg_.vFull)  return 1.0f;
    if (v <= cfg_.vEmpty) return 0.0f;

    // 4-point LiPo curve: 3.30V=0%, 3.60V=15%, 3.80V=50%, 4.00V=82%, 4.16V=100%
    static const float V_PTS[5] = {3.30f, 3.60f, 3.80f, 4.00f, 4.16f};
    static const float L_PTS[5] = {0.00f, 0.15f, 0.50f, 0.82f, 1.00f};

    for (uint8_t i = 0; i < 4; i++) {
      if (v <= V_PTS[i + 1]) {
        float span = V_PTS[i + 1] - V_PTS[i];
        float frac = (span > 0.001f) ? ((v - V_PTS[i]) / span) : 0.0f;
        return constrain(L_PTS[i] + frac * (L_PTS[i + 1] - L_PTS[i]), 0.0f, 1.0f);
      }
    }
    return 1.0f;
  }

  static uint8_t levelToSegments(float lvl) {
    if (!isfinite(lvl)) return 0;
    int s = (int)roundf(constrain(lvl, 0.0f, 1.0f) * 10.0f);
    return (uint8_t)constrain(s, 0, 10);
  }

  void notifyIfChanged(BatteryState prev, BatteryState next) {
    if (prev == next) return;
    Serial.printf("[BATT] State %s -> %s (V=%.2fV bars=%u/10 %s)\n",
                  stateName(prev), stateName(next),
                  tel_.filteredVolts, tel_.segments,
                  tel_.mockActive ? "MOCK" : (tel_.sensorValid ? "LIVE" : "USB-FALLBACK"));
    if (stateCb_) stateCb_(next, prev, tel_);
  }

  BatteryConfig    cfg_;
  BatteryFilter    filter_;
  BatteryTelemetry tel_;
  StateCallback    stateCb_       = nullptr;
  uint32_t         lastSampleMs_  = 0;
  uint32_t         critSinceMs_   = 0;
  uint8_t          validStreak_   = 0;
  uint8_t          invalidStreak_ = 0;
};

} // namespace BatteryMod
