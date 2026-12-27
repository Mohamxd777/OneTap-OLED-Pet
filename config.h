#pragma once
#include <Arduino.h>

// ============================================================================
// My_mini_agent v0.2 - Hardware Pinout (ESP32-C3 SuperMini)
// Active 4-Pin Wiring Configuration (NO extra buttons needed!):
//   - OLED SSD1306 0.96" 128x64 I2C:
//       SDA -> GPIO 8
//       SCL -> GPIO 9
//   - Touch Sensor TTP223 (Cuddling + Menu Toggle + All Games & Timers):
//       I/O -> GPIO 4  (active HIGH)
//   - Passive Buzzer / Speaker:
//       (+) -> GPIO 3
// ============================================================================

constexpr uint8_t PIN_OLED_SDA = 8;
constexpr uint8_t PIN_OLED_SCL = 9;
constexpr uint8_t PIN_TOUCH    = 4;
constexpr uint8_t PIN_BUZZER   = 3;

constexpr uint8_t OLED_WIDTH          = 128;
constexpr uint8_t OLED_HEIGHT         = 64;
constexpr uint8_t OLED_ADDR_PRIMARY   = 0x3C;
constexpr uint8_t OLED_ADDR_SECONDARY = 0x3D;

// Target 60 FPS frame interval (~16.67 ms)
constexpr uint32_t FRAME_INTERVAL_US = 16667;

// Single-Touch timing thresholds (ms)
constexpr uint32_t TOUCH_DEBOUNCE_MS      = 26;
constexpr uint32_t TOUCH_SELECT_HOLD_MS   = 450;   // Hold in menu/apps -> Select / Secondary action
constexpr uint32_t TOUCH_CUDDLE_HOLD_MS   = 520;   // Hold in Pet mode -> Cuddle/Purr
constexpr uint32_t TOUCH_EXIT_HOLD_MS     = 1450;  // Long hold -> Toggle Menu / Back to Pet mode
constexpr uint32_t TOUCH_POKE_WINDOW_MS   = 2400;  // Window for rapid-poke annoyance
constexpr uint8_t  TOUCH_ANNOYED_TAPS     = 3;
constexpr uint8_t  TOUCH_ANGRY_TAPS       = 5;
