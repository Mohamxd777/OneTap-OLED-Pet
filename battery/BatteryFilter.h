#pragma once
#include <Arduino.h>
#include <math.h>
#include <stdint.h>

// ============================================================================
// battery/BatteryFilter.h
// Zero-heap, NaN-safe two-stage ADC voltage smoother:
//   Stage 1: Circular Moving Average (8-sample window) to reject Wi-Fi/BLE TX spikes
//   Stage 2: Exponential Moving Average (EMA) for rock-solid, flicker-free bar UI
// ============================================================================

namespace BatteryMod {

class BatteryFilter {
public:
  static constexpr uint8_t WINDOW_SIZE = 8;

  void reset(float initialVal = 0.0f) {
    for (uint8_t i = 0; i < WINDOW_SIZE; i++) buf_[i] = 0.0f;
    idx_         = 0;
    count_       = 0;
    initialized_ = false;
    ema_         = isfinite(initialVal) ? initialVal : 0.0f;
  }

  void setAlpha(float alpha) {
    if (!isfinite(alpha)) return;
    alpha_ = constrain(alpha, 0.05f, 0.80f);
  }

  // Push one finite sample and return the smoothed moving-avg + EMA value
  float push(float sample) {
    if (!isfinite(sample)) return ema_;

    buf_[idx_] = sample;
    idx_ = (idx_ + 1) % WINDOW_SIZE;
    if (count_ < WINDOW_SIZE) count_++;

    // Stage 1: Circular moving average (safe against div-by-zero)
    float sum = 0.0f;
    for (uint8_t i = 0; i < count_; i++) sum += buf_[i];
    float avg = (count_ > 0) ? (sum / (float)count_) : sample;

    // Stage 2: EMA smoothing
    if (!initialized_) {
      ema_         = avg;
      initialized_ = true;
    } else {
      ema_ = ema_ + alpha_ * (avg - ema_);
    }
    return ema_;
  }

  float value() const      { return isfinite(ema_) ? ema_ : 0.0f; }
  bool  ready() const      { return initialized_; }
  uint8_t samples() const  { return count_; }

private:
  float   buf_[WINDOW_SIZE] = {};
  uint8_t idx_              = 0;
  uint8_t count_            = 0;
  float   alpha_            = 0.18f;
  float   ema_              = 0.0f;
  bool    initialized_      = false;
};

} // namespace BatteryMod
