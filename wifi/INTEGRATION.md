# `wifi/` Module Integration Guide

## Folder Architecture
| File | Responsibility |
| :--- | :--- |
| `WifiTypes.h` | `WifiState`, `WifiPowerMode`, `WifiCredSlot`, `ScannedNet`, `WifiStatusInfo`, `rssiToBars()` |
| `WifiStorage.h` | Persistent ESP32 NVS (`wifi_cfg`) multi-network credential store (passwords are **never** printed) |
| `WifiPortal.h` | Captive AP setup mode (`MiniAgent-Setup` @ `192.168.4.1`) + mobile-friendly HTML UI |
| `WifiManager.h` | Non-blocking state machine: async 2.4 GHz scan, priority connect, exponential backoff, battery power hooks |
| `WifiUI.h` | Dedicated 128×64 OLED Wi-Fi menu + reusable `drawMiniSignalBars()` header icon |
| `WifiModule.h` | Single umbrella header (`#include "wifi/WifiModule.h"`) |

---

## 1. Hooking Into `setup()` and `loop()`

```cpp
#include "wifi/WifiModule.h"

WifiMod::WifiManager wifiMgr;
WifiMod::WifiUI      wifiUI;

void onWifiState(WifiMod::WifiState st, const WifiMod::WifiStatusInfo& info) {
  // Notify lyrics/ or clock when network comes online
  if (st == WifiMod::WIFI_STATE_CONNECTED) {
    Serial.printf("[APP] Online on %s (%d dBm)\n", info.activeSsid, info.rssi);
  }
}

void setup() {
  wifiMgr.setStateCallback(onWifiState);
  wifiMgr.begin(2 * 3600);           // UTC+2 (Cairo, EG)
  wifiUI.begin(&wifiMgr, &sound);
  // Register portal & /api/wifi/* routes on your WebServer:
  wifiMgr.registerWebRoutes(webServer);
}

void loop() {
  wifiMgr.update(millis());          // 100% non-blocking (safe at 60 FPS!)
}
```

## 2. Triggering AP Configuration Portal
- **From OLED Menu:** Open `Main Menu → Wi-Fi Manager → AP Setup Portal` (or select an unsaved SSID from `Scan 2.4GHz Nets`).
- **From Code:** Call `wifiMgr.startPortal();` — creates open AP **`MiniAgent-Setup`** at **`http://192.168.4.1/wifi`** with DNS captive redirect.
- **Automatic Fallback:** If no saved network is reachable after 2 full priority rounds, `WifiManager` automatically opens `AP_PORTAL` so you can select a network from your phone without re-flashing.

## 3. Reading Status & Signal Strength From Other Modules
- **`lyrics/` (Check before fetching synced lyrics):**
  ```cpp
  if (wifiMgr.isOnline()) { /* network & internet reachable */ }
  ```
- **`battery/` (Throttle or disable Wi-Fi radio on low battery):**
  ```cpp
  wifiMgr.setPowerMode(WifiMod::WIFI_PWR_LOW_WARNING);       // pauses scans, max modem sleep
  wifiMgr.setPowerMode(WifiMod::WIFI_PWR_CRITICAL_SHUTDOWN); // turns Wi-Fi radio OFF
  wifiMgr.setPowerMode(WifiMod::WIFI_PWR_NORMAL);            // restores normal Wi-Fi
  ```
- **Signal Bars & Status anywhere on OLED:**
  ```cpp
  WifiMod::WifiStatusInfo info = wifiMgr.getInfo(); // state, activeSsid, ipStr, rssi, signalBars (0..4)
  WifiMod::WifiUI::drawMiniSignalBars(oled, 114, 1, info.signalBars, info.state, nowMs);
  ```
