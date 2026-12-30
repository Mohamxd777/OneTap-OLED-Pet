#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "DiagnosticsTypes.h"
#include "DiagnosticsModule.h"
#include "../input.h"
#include "../sound.h"
#include "../wifi/WifiTypes.h"
#include "../battery/BatteryTypes.h"

// ============================================================================
// diagnostics/DiagnosticsUI.h
// DeskBuddy Phase 12 — Compact, Readable 128x64 OLED Diagnostics Interface.
//
// Strictly OLED-only using existing GPIO4 Touch + GPIO5 Button:
//   - Page 1: Overall Health, Uptime, Boot/Reset, OLED & NVS status
//   - Page 2: Memory & Flash (Free Heap, Min Free, Max Block, Sketch KB)
//   - Page 3: Connectivity & Battery ADC (Wi-Fi/BLE + Raw/Filtered V / Uncal)
//   - Page 4: Hardware Self-Tests (HOLD G4 to run OLED/I2C/Buzzer/Batt/NVS!)
//   - Page 5: Bounded Recent Error History
//
// Zero heap allocations and zero NVS writes inside render()!
// ============================================================================

namespace DiagMod {

class DiagnosticsUI {
public:
  static constexpr uint8_t PAGE_COUNT = 5;

  void begin(DiagnosticsModule* mod, SoundEngine* sfx) {
    mod_ = mod;
    sfx_ = sfx;
  }

  void enter() {
    page_ = 0;
  }

  // Returns true to exit back to Settings Menu
  bool updateAndDraw(Adafruit_SSD1306& oled, const TouchEvents& ev,
                     const ButtonEvents& btn, uint32_t nowMs) {
    if (!mod_) return true;

    if (ev.exitHold || btn.shortPress) {
      if (sfx_) sfx_->play(SFX_MENU_BACK);
      return true;
    }

    if (ev.tap) {
      page_ = (page_ + 1) % PAGE_COUNT;
      if (sfx_) sfx_->play(SFX_MENU_TICK);
    }

    if (ev.selectHold && page_ == 3) {
      mod_->runSafeSelfTestSuite(nowMs, false);
    }

    render(oled, ev, nowMs);
    return false;
  }

private:
  void render(Adafruit_SSD1306& oled, const TouchEvents& ev, uint32_t nowMs) {
    const DiagSnapshot& s = mod_->snapshot();

    // Brief 1.2s non-blocking OLED pixel/border self-test visual verification!
    if (mod_->isOledPatternActive(nowMs)) {
      oled.clearDisplay();
      oled.drawRect(0, 0, 128, 64, SSD1306_WHITE);
      oled.drawRect(2, 2, 124, 60, SSD1306_WHITE);
      for (int16_t x = 8; x < 120; x += 8) {
        oled.fillRect(x, 8, 4, 4, SSD1306_WHITE);
        oled.fillRect(x + 4, 52, 4, 4, SSD1306_WHITE);
      }
      oled.setTextSize(1);
      oled.setTextColor(SSD1306_WHITE);
      oled.setCursor(16, 22); oled.print(F("OLED I2C TEST"));
      oled.setCursor(16, 34); oled.printf("0x%02X ACK:%s", (unsigned)s.oledAddr, s.oledI2cAck ? "OK" : "FAIL");
      oled.display();
      return;
    }

    oled.clearDisplay();
    oled.setTextSize(1);
    oled.setTextColor(SSD1306_WHITE);

    static const char* const TITLES[PAGE_COUNT] = {
      "DIAG: HEALTH", "DIAG: MEMORY", "DIAG: NET/BATT", "DIAG: HW TEST", "DIAG: ERRORS"
    };
    oled.setCursor(2, 1);   oled.print(TITLES[page_]);
    oled.setCursor(108, 1); oled.printf("%u/%u", (unsigned)(page_ + 1), (unsigned)PAGE_COUNT);
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    if (page_ == 0) {
      // Overall status + uptime + boot/reset + OLED/NVS
      oled.setCursor(2, 13); oled.printf("Status: %s", healthStatusName(s.overall));
      oled.setCursor(2, 23); oled.printf("Up:%lus Boot:#%lu", (unsigned long)s.uptimeSec, (unsigned long)s.bootCount);
      oled.setCursor(2, 33); oled.printf("Rst:%s Abn:%u", resetReasonName(s.resetReason), (unsigned)s.abnormalResets);
      oled.setCursor(2, 43); oled.printf("OLED:%s NVS:%s", s.oledI2cAck ? "OK" : "ERR", s.nvsInitOk ? "OK" : "ERR");
    } else if (page_ == 1) {
      // Real ESP32-C3 Heap & Flash usage
      oled.setCursor(2, 13); oled.printf("Mem : %s", healthStatusName(s.memHealth));
      oled.setCursor(2, 23); oled.printf("Free: %lu B", (unsigned long)s.freeHeap);
      oled.setCursor(2, 33); oled.printf("Min:%lu Blk:%lu", (unsigned long)s.minFreeHeap, (unsigned long)s.maxAllocBlock);
      oled.setCursor(2, 43); oled.printf("App:%luK Free:%luK",
                                         (unsigned long)(s.sketchBytes / 1024UL),
                                         (unsigned long)(s.freeSketchBytes / 1024UL));
    } else if (page_ == 2) {
      // Connectivity (no credentials!) & Battery ADC
      oled.setCursor(2, 13); oled.printf("WiFi: %s", WifiMod::stateName((WifiMod::WifiState)s.wifiState));
      oled.setCursor(2, 23); oled.printf("RSSI:%ddB BLE:%s", (int)s.wifiRssi, s.bleConnected ? "ON" : "ADV");
      oled.setCursor(2, 33); oled.printf("ADC0:%s", s.battSensorValid ? "LIVE" : "USB/UNCAL");
      oled.setCursor(2, 43); oled.printf("Raw:%.2fV Flt:%.2fV", s.battRawV, s.battFiltV);
    } else if (page_ == 3) {
      // Hardware Self-Tests (HOLD G4 to run!)
      oled.setCursor(2, 13); oled.printf("OLED:%-4s NVS:%s", selfTestName(s.testOled), selfTestName(s.testNvs));
      oled.setCursor(2, 23); oled.printf("G4:%-4s(%u) G5:%-4s(%u)",
                                         selfTestName(s.testTouch), (unsigned)(s.touchHits > 99 ? 99 : s.touchHits),
                                         selfTestName(s.testBtn), (unsigned)(s.btnHits > 99 ? 99 : s.btnHits));
      oled.setCursor(2, 33); oled.printf("Buz G3:%-4s ADC:%s", selfTestName(s.testBuzzer), selfTestName(s.testBatt));
      oled.setCursor(2, 43); oled.print(F("HOLD G4: Run Tests"));
    } else {
      // Bounded Error History (up to 4 latest shown cleanly on 128x64)
      const DiagErrorLog& log = mod_->errorLog();
      if (log.count == 0) {
        oled.setCursor(2, 22); oled.print(F("No errors recorded"));
        oled.setCursor(2, 34); oled.print(F("All systems nominal"));
      } else {
        uint8_t show = (log.count < 4) ? log.count : 4;
        for (uint8_t i = 0; i < show; i++) {
          const DiagErrorEntry* e = log.recent(i);
          if (!e) break;
          oled.setCursor(2, 13 + i * 10);
          oled.printf("%lus %-11.11s x%u", (unsigned long)e->uptimeSec, e->note, (unsigned)e->count);
        }
      }
    }

    oled.drawFastHLine(0, 53, 128, SSD1306_WHITE);
    oled.setCursor(2, 55);
    oled.print(page_ == 3 ? F("TAP:Pg HOLD:Run G5:Bk") : F("G4:Next Pg   G5:Back"));

    if (ev.down && ev.heldMs > 520) {
      float p = constrain((float)(ev.heldMs - 520) / (float)(TOUCH_EXIT_HOLD_MS - 520), 0.0f, 1.0f);
      oled.fillRect(0, 0, 128, 3, SSD1306_BLACK);
      oled.fillRect(2, 1, (int16_t)(p * 124.0f), 2, SSD1306_WHITE);
    }
    oled.display();
  }

  DiagnosticsModule* mod_  = nullptr;
  SoundEngine*       sfx_  = nullptr;
  uint8_t            page_ = 0;
};

} // namespace DiagMod
