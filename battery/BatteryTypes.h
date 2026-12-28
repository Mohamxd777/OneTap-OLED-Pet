#pragma once
#include <Arduino.h>
#include <stdint.h>

// ============================================================================
// battery/BatteryTypes.h
// Core types, state enum, calibration constants, and safe defaults for the
// DeskBuddy single-cell LiPo battery & charging subsystem (ESP32-C3).
//
// Zero heap allocations — all structs are fixed-size value types.
// ============================================================================

namespace BatteryMod {

enum BatteryState : uint8_t {
  BATT_NORMAL = 0,
  BATT_LOW_WARNING,
  BATT_CRITICAL_SHUTDOWN,
  BATT_CHARGING,
  BATT_FULL
};

inline const char* stateName(BatteryState s) {
  switch (s) {
    case BATT_NORMAL:            return "NORMAL";
    case BATT_LOW_WARNING:       return "LOW_WARNING";
    case BATT_CRITICAL_SHUTDOWN: return "CRITICAL_SHUTDOWN";
    case BATT_CHARGING:          return "CHARGING";
    case BATT_FULL:              return "FULL";
    default:                     return "NORMAL";
  }
}

struct BatteryConfig {
  // ESP32-C3 ADC1 safe pin (GPIO 0 = ADC1_CH0; avoids strapping pins 2/8/9 and ADC2/Wi-Fi conflict!)
  // Set to -1 to disable hardware ADC sensing and run in safe default/mock mode.
  int8_t   adcPin              = 0;

  // Optional TP4056 open-drain status pins (active LOW with internal pull-up).
  // Leave -1 when not physically wired so the firmware compiles & runs cleanly.
  int8_t   chrgPin             = -1;   // e.g., GPIO 1 -> TP4056 CHRG (LOW while charging)
  int8_t   stdbyPin            = -1;   // e.g., GPIO 5 -> TP4056 STDBY (LOW when charge complete)

  // Voltage divider ratio: (R_top + R_bot) / R_bot.
  // Recommended: 100k + 100k = 2.0f (maps 4.20V -> 2.10V, safely within ESP32-C3 11dB ADC range).
  float    dividerRatio        = 2.0f;

  // Multimeter calibration multiplier (actualV / measuredV). Default 1.0f.
  float    calibrationFactor   = 1.0f;

  // Single-cell LiPo thresholds under load (V)
  float    vFull               = 4.16f;
  float    vEmpty              = 3.30f;
  float    vLowWarning         = 3.55f;
  float    vCriticalShutdown   = 3.35f;
  float    hysteresisV         = 0.06f;

  // Valid physical LiPo sensing window (readings outside this = unwired/floating ADC -> safe fallback)
  float    minValidV           = 2.60f;
  float    maxValidV           = 4.65f;

  // Filtering & timing
  float    emaAlpha            = 0.18f; // EMA smoothing factor (0.05..0.5)
  uint32_t sampleIntervalMs    = 250;   // Non-blocking ADC poll interval
  uint32_t criticalHoldMs      = 3000;  // Sustained low time before CRITICAL_SHUTDOWN
  float    fallbackVolts       = 3.95f; // Safe fallback voltage when ADC pin is floating/unwired
};

struct BatteryTelemetry {
  float        rawVolts;       // Latest instantaneous scaled voltage (V)
  float        filteredVolts;  // Moving-avg + EMA smoothed voltage (V)
  float        level;          // Normalized remaining capacity 0.0 .. 1.0 (guaranteed finite)
  uint8_t      segments;       // Quantized 0 .. 10 bar segments for flicker-free meter
  uint8_t      percent;        // Secondary diagnostic 0 .. 100%
  BatteryState state;          // Active state machine output
  bool         sensorValid;    // True when ADC reads a plausible LiPo voltage
  bool         mockActive;     // True when user/CLI is previewing a simulated state
  bool         isCharging;     // True in CHARGING or FULL
};

} // namespace BatteryMod
