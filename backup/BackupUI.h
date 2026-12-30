#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "BackupTypes.h"
#include "BackupModule.h"
#include "../input.h"
#include "../sound.h"

// ============================================================================
// backup/BackupUI.h
// Physical GPIO4 / GPIO5 Restore Confirmation Screen (128x64 OLED, Zero Heap).
//
// Security Rule:
//   WebUI can NEVER apply a restore directly! The user MUST physically hold
//   GPIO4 Touch (~800ms) on DeskBuddy to confirm, or press GPIO5 to cancel.
// ============================================================================

namespace BackupMod {

class BackupUI {
public:
  void begin(BackupModule* mod, SoundEngine* sfx) {
    mod_ = mod;
    sfx_ = sfx;
  }

  // Returns true when confirmation screen should exit back to Pet Mode
  bool updateAndDraw(Adafruit_SSD1306& oled, const TouchEvents& ev, const ButtonEvents& btn, uint32_t nowMs) {
    if (!mod_ || !mod_->isAwaitingConfirm()) return true;

    if (btn.shortPress) {
      mod_->cancelRestore("Cancelled via GPIO5");
      if (sfx_) sfx_->play(SFX_MENU_BACK);
      return true;
    }

    if (ev.hold800 || ev.exitHold) {
      if (sfx_) sfx_->play(SFX_WIN);
      mod_->confirmRestore(nowMs, true);
      return true;
    }

    const BackupPreview& pv = mod_->preview();
    uint16_t rem = mod_->confirmRemainingSec(nowMs);

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(2, 1);  oled.print(F("RESTORE BACKUP?"));
    oled.setCursor(102, 1); oled.printf("%2us", (unsigned)rem);
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    oled.drawRoundRect(2, 13, 124, 34, 3, SSD1306_WHITE);
    oled.setCursor(6, 16); oled.printf("v%u %u/10 CRC:OK", (unsigned)pv.formatVer, (unsigned)pv.sectionCount);
    oled.setCursor(6, 26); oled.printf("Lvl:%u T:%u/56", (unsigned)pv.evoLvl, (unsigned)pv.tiersDone);
    oled.setCursor(6, 36); oled.printf("Bond:%u Gh:%u/9", (unsigned)pv.bondPts, (unsigned)pv.ghosts);

    // Live physical GPIO4 hold progress bar
    if (ev.down && ev.heldMs > 80) {
      float p = constrain((float)ev.heldMs / (float)GAME_HOLD_EXIT_MS, 0.0f, 1.0f);
      oled.fillRect(4, 49, 120, 5, SSD1306_BLACK);
      oled.drawRect(4, 49, 120, 5, SSD1306_WHITE);
      oled.fillRect(6, 51, (int16_t)(p * 116.0f), 1, SSD1306_WHITE);
    }

    oled.setCursor(2, 56);
    oled.print(F("HOLD G4:YES  G5:NO"));
    oled.display();
    return false;
  }

private:
  BackupModule* mod_ = nullptr;
  SoundEngine*  sfx_ = nullptr;
};

} // namespace BackupMod
