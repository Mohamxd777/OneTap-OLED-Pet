# DeskBuddy `battery/` Module — Wiring, Calibration & Integration Guide

## 1. Recommended ESP32-C3 SuperMini Hardware Wiring

Active DeskBuddy pins already in use:
- `GPIO 8` (I2C SDA — OLED) · `GPIO 9` (I2C SCL — OLED) · `GPIO 4` (TTP223 Touch) · `GPIO 3` (Buzzer)

### Safe ADC Pin Choice (Single-Cell LiPo Voltage Divider)
- **Use `GPIO 0` (`ADC1_CH0`)** for battery voltage sensing:
  - Uses **ADC1** (ADC2 conflicts with Wi-Fi on ESP32-C3 — never use `GPIO 5` for ADC while Wi-Fi is active).
  - Avoids boot strapping pins (`GPIO 2`, `GPIO 8`, `GPIO 9`) and USB D-/D+ (`GPIO 18`, `GPIO 19`).
- **Voltage Divider (`2.0x` ratio):**
  - `B+` (LiPo positive / TP4056 `B+`) ── `100 kΩ` ──┬── `GPIO 0` (`ADC1_CH0`)
  - `GND` ── `100 kΩ` ──────────────────────────────┘
  - Optional noise filter: place a `100 nF` ceramic capacitor between `GPIO 0` and `GND`.
  - Max battery voltage `4.20 V` divides to `2.10 V`, staying comfortably inside ESP32-C3's `ADC_11db` calibrated linear range (`~0.1 V – 2.5 V`), with only ~21 µA continuous divider draw.

### Optional Charge-Status Pins (TP4056)
- `chrgPin = 1` (`GPIO 1`, optional): connect to TP4056 `CHRG` pin (active LOW while charging; `INPUT_PULLUP` enabled).
- `stdbyPin = -1` (disabled by default): optional TP4056 `STDBY` pin (active LOW when charge completes).
- If `GPIO 0` is not yet wired (USB-only bench power), out-of-range/floating readings (`< 2.60 V` or `> 4.65 V`) automatically fall back to a safe `NORMAL` state (`3.95 V`) with no `NaN`, divide-by-zero, or false shutdown.

---

## 2. Cutoff Thresholds & Calibration

| Parameter | Default | Notes |
| --- | --- | --- |
| `dividerRatio` | `2.0f` | `(R_top + R_bot) / R_bot` for `100 kΩ / 100 kΩ` |
| `calibrationFactor` | `1.0f` | Measure real `V_batt` with a multimeter, then set `actualV / reportedV` |
| `vFull` | `4.16 V` | Full charge under light load |
| `vLowWarning` | `3.55 V` | Triggers `LOW_WARNING` (with `0.06 V` hysteresis) |
| `vCriticalShutdown` | `3.35 V` | Safe under-load LiPo cutoff; must stay below cutoff for `3000 ms` (`criticalHoldMs`) to ignore Wi-Fi TX dips |

`BatteryModule` uses ESP32-C3 factory eFuse-calibrated `analogReadMilliVolts()` with 4× oversampling, followed by an 8-sample moving average + EMA (`alpha = 0.18`) in `BatteryFilter.h`.

---

## 3. Main Loop Integration Hooks

```cpp
BatteryMod::BatteryConfig bcfg;
bcfg.adcPin            = 0;     // GPIO 0 (ADC1_CH0)
bcfg.chrgPin           = -1;    // Optional TP4056 CHRG (e.g. GPIO 1)
bcfg.dividerRatio      = 2.0f;  // 100k / 100k
bcfg.calibrationFactor = 1.0f;  // Tune with multimeter
battery.begin(bcfg);
battery.setStateCallback(onBatteryStateChange);
batteryUI.begin(&battery, &sound);
```

In `onBatteryStateChange(newState, prevState, info)`:
- `BATT_LOW_WARNING`: call `wifiMgr.setPowerMode(WifiMod::WIFI_PWR_LOW_WARNING)` and `oled.dim(true)`.
- `BATT_CRITICAL_SHUTDOWN`: call `wifiMgr.setPowerMode(WifiMod::WIFI_PWR_CRITICAL_SHUTDOWN)`, `lyrics.setPlaying(false)`, `sound.setMuted(true)`, and switch to the power-down battery screen.
- `BATT_NORMAL` / `BATT_CHARGING` / `BATT_FULL`: restore `wifiMgr.setPowerMode(WifiMod::WIFI_PWR_NORMAL)`, audio mute setting, and display contrast.

In `loop()`:
- Call `battery.update(nowMs);` (non-blocking, polls every `250 ms`).
- Render `BatteryUi::drawMiniBar(...)` and `BatteryUi::drawLowOverlayIfNeeded(...)` with zero heap allocations inside the 60 FPS render pass.
