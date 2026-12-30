#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "SmartDeskTypes.h"
#include "SmartDeskModule.h"
#include "../input.h"
#include "../sound.h"

// ============================================================================
// smartdesk/SmartDeskUI.h
// DeskBuddy Phase 13 — Compact, Readable 128x64 OLED Smart Desk Interface.
//
// Uses existing GPIO4 Touch + GPIO5 Push Button only:
//   - TAP G4  : Next action
//   - HOLD G4 : Execute / Cycle profile / Send BLE Consumer Control key / Open utility
//   - BTN G5  : Back cleanly (or long-hold G4)
// Zero heap allocations and zero NVS writes inside render()!
// ============================================================================

namespace SmartDeskMod {

class SmartDeskUI {
public:
  static constexpr uint8_t ROW_COUNT = 12;

  void begin(SmartDeskModule* mod, SoundEngine* sfx) {
    mod_ = mod;
    sfx_ = sfx;
  }

  void enter() {
    sel_ = 0;
    top_ = 0;
  }

  DeskLaunchRequest updateAndDraw(Adafruit_SSD1306& oled, const TouchEvents& ev,
                                  const ButtonEvents& btn, uint32_t nowMs,
                                  bool& dimFlag, bool& autoMoodFlag, bool& applyContrastNeeded) {
    applyContrastNeeded = false;
    if (!mod_) return DLAUNCH_EXIT;

    if (ev.exitHold || btn.shortPress) {
      if (sfx_) sfx_->play(SFX_MENU_BACK);
      return DLAUNCH_EXIT;
    }

    if (ev.tap) {
      sel_ = (sel_ + 1) % ROW_COUNT;
      if (sfx_) sfx_->play(SFX_MENU_TICK);
    }

    DeskLaunchRequest req = DLAUNCH_NONE;
    if (ev.selectHold) {
      switch (sel_) {
        case 0:
          mod_->cycleProfile(nowMs, dimFlag, autoMoodFlag);
          applyContrastNeeded = true;
          if (sfx_) sfx_->play(SFX_MENU_SELECT);
          break;
        case 1: mod_->sendMediaAction(DMEDIA_PLAY_PAUSE, nowMs); break;
        case 2: mod_->sendMediaAction(DMEDIA_NEXT, nowMs);       break;
        case 3: mod_->sendMediaAction(DMEDIA_PREV, nowMs);       break;
        case 4: mod_->sendMediaAction(DMEDIA_VOL_UP, nowMs);     break;
        case 5: mod_->sendMediaAction(DMEDIA_VOL_DOWN, nowMs);   break;
        case 6: mod_->sendMediaAction(DMEDIA_MUTE, nowMs);       break;
        case 7: if (sfx_) sfx_->play(SFX_MENU_SELECT); req = DLAUNCH_POMODORO;  break;
        case 8: if (sfx_) sfx_->play(SFX_MENU_SELECT); req = DLAUNCH_CLOCK;     break;
        case 9: if (sfx_) sfx_->play(SFX_MENU_SELECT); req = DLAUNCH_STOPWATCH; break;
        case 10:if (sfx_) sfx_->play(SFX_MENU_SELECT); req = DLAUNCH_MUSIC;     break;
        case 11:if (sfx_) sfx_->play(SFX_MENU_SELECT); req = DLAUNCH_ARCADE;    break;
        default: break;
      }
      if (req != DLAUNCH_NONE) return req;
    }

    render(oled, ev, nowMs);
    return DLAUNCH_NONE;
  }

private:
  void render(Adafruit_SSD1306& oled, const TouchEvents& ev, uint32_t nowMs) {
    if (sel_ < top_) top_ = sel_;
    if (sel_ >= top_ + 4) top_ = sel_ - 3;

    oled.clearDisplay();
    oled.setTextSize(1);
    oled.setTextColor(SSD1306_WHITE);

    // Compact header: Active profile + live BLE & Wi-Fi state
    oled.setCursor(2, 1);
    oled.printf("DESK:%-6.6s", deskProfileName(mod_->activeProfile()));
    oled.setCursor(74, 1);
    oled.printf("BT:%s W:%s", mod_->isBleConnected() ? "ON" : "--",
                mod_->isWifiOnline() ? "OK" : "--");
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    for (uint8_t row = 0; row < 4; row++) {
      uint8_t idx = top_ + row;
      if (idx >= ROW_COUNT) break;
      int16_t y = 13 + row * 10;
      bool isSel = (idx == sel_);

      if (isSel) {
        oled.fillRoundRect(1, y - 1, 121, 9, 2, SSD1306_WHITE);
        oled.setTextColor(SSD1306_BLACK);
      } else {
        oled.setTextColor(SSD1306_WHITE);
      }

      oled.setCursor(4, y);
      switch (idx) {
        case 0:  oled.printf("Profile: %s", deskProfileName(mod_->activeProfile())); break;
        case 1:  oled.print(F("BLE: Play / Pause")); break;
        case 2:  oled.print(F("BLE: Next Track"));   break;
        case 3:  oled.print(F("BLE: Prev Track"));   break;
        case 4:  oled.print(F("BLE: Volume +"));     break;
        case 5:  oled.print(F("BLE: Volume -"));     break;
        case 6:  oled.print(F("BLE: Mute Toggle"));  break;
        case 7:  oled.print(F("Open: Pomodoro"));    break;
        case 8:  oled.print(F("Open: Desk Clock"));  break;
        case 9:  oled.print(F("Open: Stopwatch"));   break;
        case 10: oled.print(F("Open: Music Deck"));  break;
        case 11: oled.print(F("Open: Arcade Hub"));  break;
      }

      if (isSel && ev.down && ev.heldMs > 60 && ev.heldMs < TOUCH_SELECT_HOLD_MS) {
        float p = (float)ev.heldMs / (float)TOUCH_SELECT_HOLD_MS;
        oled.drawFastHLine(3, y + 7, (int16_t)(p * 117.0f), SSD1306_BLACK);
      }
    }

    oled.setTextColor(SSD1306_WHITE);
    int16_t trackH = 40;
    int16_t thumbH = 10;
    int16_t thumbY = 12 + ((trackH - thumbH) * sel_) / (ROW_COUNT - 1);
    oled.drawFastVLine(125, 12, trackH, SSD1306_WHITE);
    oled.fillRect(124, thumbY, 3, thumbH, SSD1306_WHITE);

    oled.drawFastHLine(0, 53, 128, SSD1306_WHITE);
    oled.setCursor(2, 55);
    if (mod_->lastMediaMs() != 0 && (uint32_t)(nowMs - mod_->lastMediaMs()) < 2200UL) {
      oled.print(mod_->lastMediaText());
    } else {
      oled.printf("H:%luK TAP:Nx HOLD:Go", (unsigned long)(ESP.getFreeHeap() / 1024UL));
    }

    if (ev.down && ev.heldMs > 520) {
      float p = constrain((float)(ev.heldMs - 520) / (float)(TOUCH_EXIT_HOLD_MS - 520), 0.0f, 1.0f);
      oled.fillRect(0, 0, 128, 3, SSD1306_BLACK);
      oled.fillRect(2, 1, (int16_t)(p * 124.0f), 2, SSD1306_WHITE);
    }
    oled.display();
  }

  SmartDeskModule* mod_ = nullptr;
  SoundEngine*     sfx_ = nullptr;
  uint8_t          sel_ = 0;
  uint8_t          top_ = 0;
};

} // namespace SmartDeskMod
