#pragma once
#include <Arduino.h>
#include <stdint.h>

// ============================================================================
// wifi/WifiTypes.h
// Fixed-size, zero-heap types for the modular Wi-Fi Manager.
// Shared across wifi/, lyrics/ (online gate), apps/ (DeskClock), and battery/.
// ============================================================================

namespace WifiMod {

static constexpr uint8_t MAX_SAVED_NETWORKS = 6;
static constexpr uint8_t MAX_SCAN_RESULTS   = 12;
static constexpr uint8_t SSID_MAX_LEN       = 33; // 32 chars + NUL
static constexpr uint8_t PASS_MAX_LEN       = 65; // 64 chars + NUL

enum WifiState : uint8_t {
  WIFI_STATE_DISCONNECTED = 0,
  WIFI_STATE_SCANNING,
  WIFI_STATE_CONNECTING,
  WIFI_STATE_CONNECTED,
  WIFI_STATE_AP_PORTAL,
  WIFI_STATE_DISABLED_BATT,
  WIFI_STATE_RECONNECTING,
  WIFI_STATE_FAILED
};

// Power modes controlled by battery/ module (LOW_WARNING / CRITICAL_SHUTDOWN)
enum WifiPowerMode : uint8_t {
  WIFI_PWR_NORMAL = 0,       // Normal Wi-Fi + BLE coexistence modem sleep
  WIFI_PWR_LOW_WARNING,      // Throttled: pauses periodic scans, max modem sleep
  WIFI_PWR_CRITICAL_SHUTDOWN // Radio completely disabled (WIFI_OFF)
};

inline const char* stateName(WifiState s) {
  switch (s) {
    case WIFI_STATE_DISCONNECTED:  return "DISCONNECTED";
    case WIFI_STATE_SCANNING:      return "SCANNING";
    case WIFI_STATE_CONNECTING:    return "CONNECTING";
    case WIFI_STATE_CONNECTED:     return "CONNECTED";
    case WIFI_STATE_AP_PORTAL:     return "AP_PORTAL";
    case WIFI_STATE_DISABLED_BATT: return "LOW_BATT_OFF";
    case WIFI_STATE_RECONNECTING:  return "RECONNECTING";
    case WIFI_STATE_FAILED:        return "FAILED";
    default:                       return "UNKNOWN";
  }
}

struct WifiCredSlot {
  char ssid[SSID_MAX_LEN];
  char pass[PASS_MAX_LEN];
  bool used;
};

struct ScannedNet {
  char    ssid[SSID_MAX_LEN];
  int8_t  rssi;
  uint8_t authMode; // 0 = open, >0 = encrypted
  uint8_t channel;
  bool    isSaved;
};

struct WifiStatusInfo {
  WifiState     state;
  WifiPowerMode powerMode;
  char          activeSsid[SSID_MAX_LEN];
  char          ipStr[20];
  int8_t        rssi;
  uint8_t       signalBars;           // 0..4
  uint8_t       lastDisconnectReason; // ESP-IDF reason code (never leaks password!)
  uint8_t       savedCount;
  uint8_t       scanCount;
  uint32_t      nextRetryInMs;
  uint16_t      reconnectCount;
};

inline uint8_t rssiToBars(int8_t rssi) {
  if (rssi == 0 || rssi <= -92) return 0;
  if (rssi >= -58) return 4;
  if (rssi >= -68) return 3;
  if (rssi >= -78) return 2;
  return 1;
}

} // namespace WifiMod
