#pragma once
#include <Arduino.h>

// ============================================================================
// My_mini_agent v0.8 - Verified Active Pinout & Config (ESP32-C3 SuperMini)
//   - OLED SSD1306 0.96" 128x64 I2C: SDA -> GPIO 8, SCL -> GPIO 9
//   - Touch Sensor TTP223          : I/O -> GPIO 4 (active HIGH, P1 in 2P games)
//   - Passive Buzzer / Speaker     : (+) -> GPIO 3
//   - Physical Nav/Back/Media Btn  : BTN -> GPIO 5 (active LOW to GND, INPUT_PULLUP, P2 in 2P games)
// ============================================================================

constexpr uint8_t PIN_OLED_SDA = 8;
constexpr uint8_t PIN_OLED_SCL = 9;
constexpr uint8_t PIN_TOUCH    = 4;
constexpr uint8_t PIN_BUZZER   = 3;
constexpr uint8_t PIN_NAV_BTN  = 5;

// Optional Single-Cell LiPo Battery Sensing (ESP32-C3 safe ADC1_CH0; avoids strapping pins & GPIO5)
constexpr int8_t  PIN_BATT_ADC       = 0;     // GPIO 0 (ADC1_CH0) via 100k/100k voltage divider
constexpr int8_t  PIN_BATT_CHRG      = -1;    // Optional TP4056 CHRG pin (active LOW, e.g. GPIO 1)
constexpr int8_t  PIN_BATT_STDBY     = -1;    // Optional TP4056 STDBY pin (active LOW)
constexpr float   BATT_DIVIDER_RATIO = 2.0f;  // (100k + 100k) / 100k
constexpr float   BATT_CAL_FACTOR    = 1.0f;  // Multimeter calibration factor (actualV / measuredV)

constexpr uint8_t OLED_WIDTH          = 128;
constexpr uint8_t OLED_HEIGHT         = 64;
constexpr uint8_t OLED_ADDR_PRIMARY   = 0x3C;
constexpr uint8_t OLED_ADDR_SECONDARY = 0x3D;

// Saved Multi-Wi-Fi Networks (loaded from gitignored local secrets.h;
// falls back to placeholder secrets.example.h so tracked source has NO credentials!)
struct WiFiCred {
  const char* ssid;
  const char* pass;
};

#if defined(__has_include)
  #if __has_include("secrets.h")
    #include "secrets.h"
  #else
    #include "secrets.example.h"
  #endif
#else
  #include "secrets.h"
#endif

static constexpr uint8_t DEFAULT_WIFI_COUNT = SECRET_WIFI_COUNT;
#define DEFAULT_WIFI_LIST SECRET_WIFI_LIST

constexpr int32_t DEFAULT_UTC_OFFSET_SEC = 2 * 3600; // Cairo, EG (UTC+2)
static constexpr const char* DEFAULT_PLACE   = "Cairo, EG";
static constexpr const char* BLE_DEVICE_NAME = "Mini Agent";

// Target 60 FPS frame interval (~16.67 ms)
constexpr uint32_t FRAME_INTERVAL_US = 16667;

// Single-Touch & GPIO5 Button timing thresholds (ms)
constexpr uint32_t TOUCH_DEBOUNCE_MS      = 24;
constexpr uint32_t BTN_DEBOUNCE_MS        = 28;
constexpr uint32_t TOUCH_SELECT_HOLD_MS   = 450;
constexpr uint32_t TOUCH_CUDDLE_HOLD_MS   = 520;
constexpr uint32_t TOUCH_PREV_MIN_MS      = 700;
constexpr uint32_t GAME_HOLD_EXIT_MS      = 800;  // Hold either GPIO4 or GPIO5 (~800ms) to exit games!
constexpr uint32_t TOUCH_EXIT_HOLD_MS     = 1450;
constexpr uint32_t TOUCH_MUSIC_EXIT_MS    = 2000;
constexpr uint32_t TOUCH_POKE_WINDOW_MS   = 2200;
constexpr uint32_t MUSIC_MULTITAP_GAP_MS  = 420;
