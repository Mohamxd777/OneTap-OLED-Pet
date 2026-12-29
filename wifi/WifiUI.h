#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "WifiTypes.h"
#include "WifiManager.h"
#include "../input.h"
#include "../sound.h"

// ============================================================================
// wifi/WifiUI.h
// Dedicated 128x64 OLED Wi-Fi Management UI:
//   - Displays live state (DISCONNECTED / SCANNING / CONNECTING / CONNECTED / AP_PORTAL)
//   - Crisp 4-bar RSSI signal strength icon + active SSID + IP
//   - Interactive actions: Scan 2.4GHz, Reconnect Now, AP Setup Portal,
//     Saved Networks (with Forget option!), and < Back
//   - SECURITY: Never displays passwords on screen!
// ============================================================================

namespace WifiMod {

class WifiUI {
public:
  enum View : uint8_t {
    VIEW_OVERVIEW = 0,
    VIEW_SCAN_LIST,
    VIEW_SAVED_LIST
  };

  void begin(WifiManager* mgr, SoundEngine* sfx) {
    mgr_ = mgr;
    sfx_ = sfx;
  }

  void enter() {
    view_ = VIEW_OVERVIEW;
    sel_  = 0;
    top_  = 0;
  }

  // Reusable mini 4-bar Wi-Fi signal icon for any screen header (11x8 px)
  static void drawMiniSignalBars(Adafruit_SSD1306& oled, int16_t x, int16_t y,
                                 uint8_t bars, WifiState st, uint32_t nowMs) {
    if (st == WIFI_STATE_AP_PORTAL) {
      oled.setTextSize(1); oled.setTextColor(SSD1306_WHITE);
      oled.setCursor(x - 4, y); oled.print(F("AP"));
      return;
    }
    if (st == WIFI_STATE_FAILED || st == WIFI_STATE_DISCONNECTED || st == WIFI_STATE_DISABLED_BATT) {
      oled.drawLine(x + 2, y + 1, x + 8, y + 7, SSD1306_WHITE);
      oled.drawLine(x + 8, y + 1, x + 2, y + 7, SSD1306_WHITE);
      return;
    }
    if (st == WIFI_STATE_SCANNING || st == WIFI_STATE_CONNECTING || st == WIFI_STATE_RECONNECTING) {
      bars = ((nowMs / 220) % 4) + 1;
    }
    for (uint8_t i = 0; i < 4; i++) {
      int16_t bh = 2 + i * 2;
      int16_t bx = x + i * 3;
      int16_t by = y + (8 - bh);
      if (i < bars) oled.fillRect(bx, by, 2, bh, SSD1306_WHITE);
      else          oled.drawPixel(bx, y + 7, SSD1306_WHITE);
    }
  }

  // Returns true to exit back to Main Menu
  bool updateAndDraw(Adafruit_SSD1306& oled, const TouchEvents& ev, uint32_t nowMs, bool bleConnected = false) {
    if (!mgr_) return true;

    if (ev.exitHold) {
      sfx_->play(SFX_MENU_BACK);
      if (view_ != VIEW_OVERVIEW) { view_ = VIEW_OVERVIEW; sel_ = 0; top_ = 0; return false; }
      return true;
    }

    if (view_ == VIEW_OVERVIEW)   return runOverview(oled, ev, nowMs, bleConnected);
    if (view_ == VIEW_SCAN_LIST)  return runScanList(oled, ev, nowMs);
    return runSavedList(oled, ev, nowMs);
  }

private:
  bool runOverview(Adafruit_SSD1306& oled, const TouchEvents& ev, uint32_t nowMs, bool bleConnected) {
    static const uint8_t ACT_COUNT = 5;
    if (ev.tap) { sel_ = (sel_ + 1) % ACT_COUNT; sfx_->play(SFX_MENU_TICK); }
    if (ev.selectHold) {
      sfx_->play(SFX_MENU_SELECT);
      if (sel_ == 0) {
        mgr_->startAsyncScan(false);
        view_ = VIEW_SCAN_LIST; sel_ = 0; top_ = 0;
      } else if (sel_ == 1) {
        mgr_->startPriorityScanAndConnect();
      } else if (sel_ == 2) {
        if (mgr_->isPortalOpen()) mgr_->stopPortal();
        else                      mgr_->startPortal();
      } else if (sel_ == 3) {
        view_ = VIEW_SAVED_LIST; sel_ = 0; top_ = 0;
      } else {
        return true;
      }
    }

    WifiStatusInfo info = mgr_->getInfo();
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);

    // Header: State + compact BLE badge + live 4-bar RSSI icon
    oled.setCursor(2, 1);
    oled.print(stateName(info.state));
    oled.setCursor(78, 1);
    oled.print(bleConnected ? F("BT:ON") : F("BT:.."));
    drawMiniSignalBars(oled, 114, 1, info.signalBars, info.state, nowMs);
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    // Active SSID & IP / RSSI info card
    oled.setCursor(2, 13);
    oled.print(F("SSID:"));
    if (info.activeSsid[0]) {
      for (uint8_t i = 0; i < 15 && info.activeSsid[i]; i++) oled.print(info.activeSsid[i]);
    } else {
      oled.print(F("--"));
    }

    oled.setCursor(2, 23);
    if (info.state == WIFI_STATE_CONNECTED) {
      oled.printf("%s %ddB", info.ipStr, info.rssi);
    } else if (info.state == WIFI_STATE_AP_PORTAL) {
      oled.print(F("Open 192.168.4.1"));
    } else if (info.state == WIFI_STATE_RECONNECTING) {
      oled.printf("Retry in %lus (r#%u)", (unsigned long)((info.nextRetryInMs + 999) / 1000), info.lastDisconnectReason);
    } else if (info.lastDisconnectReason > 0) {
      oled.printf("Offline err:#%u", info.lastDisconnectReason);
    } else {
      oled.printf("Saved: %u nets", info.savedCount);
    }
    oled.drawFastHLine(0, 33, 128, SSD1306_WHITE);

    // Action selector (compact scrolling 2-row action bar)
    const char* actions[ACT_COUNT] = {
      "Scan 2.4GHz Nets",
      "Reconnect Now",
      mgr_->isPortalOpen() ? "Stop AP Portal" : "AP Setup Portal",
      "Saved / Forget",
      "< Back to Menu"
    };
    if (sel_ < top_) top_ = sel_;
    if (sel_ >= top_ + 2) top_ = sel_ - 1;

    for (uint8_t r = 0; r < 2; r++) {
      uint8_t idx = top_ + r;
      if (idx >= ACT_COUNT) break;
      int16_t y = 36 + r * 10;
      if (idx == sel_) {
        oled.fillRoundRect(1, y - 1, 124, 9, 2, SSD1306_WHITE);
        oled.setTextColor(SSD1306_BLACK);
        oled.setCursor(4, y); oled.print("> "); oled.print(actions[idx]);
        oled.setTextColor(SSD1306_WHITE);
      } else {
        oled.setCursor(6, y); oled.print(actions[idx]);
      }
    }

    oled.setCursor(2, 56); oled.print(F("TAP:Next  HOLD:Go"));
    drawExitLine(oled, ev);
    oled.display();
    return false;
  }

  bool runScanList(Adafruit_SSD1306& oled, const TouchEvents& ev, uint32_t nowMs) {
    uint8_t cnt = mgr_->scanCount() + 1;
    if (sel_ >= cnt) sel_ = 0;

    if (ev.tap) { sel_ = (sel_ + 1) % cnt; sfx_->play(SFX_MENU_TICK); }
    if (ev.selectHold) {
      if (sel_ < mgr_->scanCount()) {
        const ScannedNet* net = mgr_->scanResult(sel_);
        if (net && net->isSaved) {
          // Known network -> connect directly!
          for (uint8_t i = 0; i < mgr_->savedCount(); i++) {
            if (strcmp(mgr_->savedSlot(i)->ssid, net->ssid) == 0) {
              mgr_->connectSavedIndex(i);
              break;
            }
          }
          sfx_->play(SFX_MENU_SELECT);
          view_ = VIEW_OVERVIEW; sel_ = 0; top_ = 0;
        } else {
          // Unknown network -> launch AP portal so user can enter password on phone!
          mgr_->startPortal();
          sfx_->play(SFX_MENU_OPEN);
          view_ = VIEW_OVERVIEW; sel_ = 0; top_ = 0;
        }
      } else {
        sfx_->play(SFX_MENU_BACK);
        view_ = VIEW_OVERVIEW; sel_ = 0; top_ = 0;
      }
    }

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE); oled.setTextSize(1);
    oled.setCursor(2, 1);
    oled.print(mgr_->state() == WIFI_STATE_SCANNING ? F("SCANNING...") : F("2.4GHZ SCAN"));
    oled.setCursor(98, 1); oled.printf("%u/%u", sel_ + 1, cnt);
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    if (sel_ < top_) top_ = sel_;
    if (sel_ >= top_ + 4) top_ = sel_ - 3;

    for (uint8_t r = 0; r < 4; r++) {
      uint8_t idx = top_ + r;
      if (idx >= cnt) break;
      int16_t y = 13 + r * 10;
      bool hi = (idx == sel_);
      if (hi) { oled.fillRoundRect(1, y - 1, 124, 9, 2, SSD1306_WHITE); oled.setTextColor(SSD1306_BLACK); }
      oled.setCursor(4, y);
      if (idx < mgr_->scanCount()) {
        const ScannedNet* n = mgr_->scanResult(idx);
        if (n->isSaved) oled.print('*');
        for (uint8_t c = 0; c < 13 && n->ssid[c]; c++) oled.print(n->ssid[c]);
        oled.setCursor(96, y); oled.printf("%ddB", n->rssi);
      } else {
        oled.print(F("< Back"));
      }
      if (hi) oled.setTextColor(SSD1306_WHITE);
    }
    oled.setCursor(2, 56); oled.print(F("*=Saved  HOLD:Join"));
    drawExitLine(oled, ev);
    oled.display();
    (void)nowMs;
    return false;
  }

  bool runSavedList(Adafruit_SSD1306& oled, const TouchEvents& ev, uint32_t nowMs) {
    uint8_t cnt = mgr_->savedCount() + 1;
    if (sel_ >= cnt) sel_ = 0;

    if (ev.tap) { sel_ = (sel_ + 1) % cnt; sfx_->play(SFX_MENU_TICK); }
    if (ev.selectHold) {
      if (sel_ < mgr_->savedCount()) {
        // Hold in Saved list = Connect; Triple-tap = Forget!
        mgr_->connectSavedIndex(sel_);
        sfx_->play(SFX_MENU_SELECT);
        view_ = VIEW_OVERVIEW; sel_ = 0; top_ = 0;
      } else {
        sfx_->play(SFX_MENU_BACK);
        view_ = VIEW_OVERVIEW; sel_ = 0; top_ = 0;
      }
    }
    if (ev.tripleTap && sel_ < mgr_->savedCount()) {
      mgr_->forgetByIndex(sel_);
      sfx_->play(SFX_ANNOYED);
      if (sel_ > 0) sel_--;
    }

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE); oled.setTextSize(1);
    oled.setCursor(2, 1); oled.print(F("SAVED WIFI"));
    oled.setCursor(98, 1); oled.printf("%u/%u", sel_ + 1, cnt);
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    if (sel_ < top_) top_ = sel_;
    if (sel_ >= top_ + 4) top_ = sel_ - 3;

    for (uint8_t r = 0; r < 4; r++) {
      uint8_t idx = top_ + r;
      if (idx >= cnt) break;
      int16_t y = 13 + r * 10;
      bool hi = (idx == sel_);
      if (hi) { oled.fillRoundRect(1, y - 1, 124, 9, 2, SSD1306_WHITE); oled.setTextColor(SSD1306_BLACK); }
      oled.setCursor(4, y);
      if (idx < mgr_->savedCount()) {
        oled.printf("%u.", idx + 1);
        const char* ss = mgr_->savedSlot(idx)->ssid;
        for (uint8_t c = 0; c < 16 && ss[c]; c++) oled.print(ss[c]);
      } else {
        oled.print(F("< Back"));
      }
      if (hi) oled.setTextColor(SSD1306_WHITE);
    }
    oled.setCursor(2, 56); oled.print(F("HOLD:Use  3x:Forget"));
    drawExitLine(oled, ev);
    oled.display();
    (void)nowMs;
    return false;
  }

  static void drawExitLine(Adafruit_SSD1306& oled, const TouchEvents& ev) {
    if (ev.down && ev.heldMs > 520) {
      float p = constrain((float)(ev.heldMs - 520) / (float)(TOUCH_EXIT_HOLD_MS - 520), 0.0f, 1.0f);
      oled.fillRect(0, 0, 128, 3, SSD1306_BLACK);
      oled.fillRect(2, 1, (int16_t)(p * 124.0f), 2, SSD1306_WHITE);
    }
  }

  WifiManager* mgr_  = nullptr;
  SoundEngine* sfx_  = nullptr;
  View         view_ = VIEW_OVERVIEW;
  uint8_t      sel_  = 0;
  uint8_t      top_  = 0;
};

} // namespace WifiMod
