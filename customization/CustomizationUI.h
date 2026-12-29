#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "CustomizationTypes.h"
#include "CustomizationModule.h"
#include "../animals/AnimalSprites.h"
#include "../input.h"
#include "../sound.h"

// ============================================================================
// customization/CustomizationUI.h
// 60 FPS Zero-Heap OLED Customization Menu + Main Menu Icons.
//
// Guarantees:
//   - ZERO heap allocations inside render().
//   - ZERO Preferences/NVS writes inside render() or updateAndDraw().
// ============================================================================

namespace CustomMod {

class CustomizationUI {
public:
  static constexpr uint8_t ROW_COUNT = 7;

  void begin(CustomizationModule* mod, SoundEngine* sfx) {
    mod_ = mod;
    sfx_ = sfx;
  }

  void enter() {
    sel_ = 0;
    top_ = 0;
  }

  // Returns true to exit back to Main Menu
  bool updateAndDraw(Adafruit_SSD1306& oled, const TouchEvents& ev, uint32_t nowMs) {
    if (!mod_) return true;

    if (ev.exitHold) {
      if (sfx_) sfx_->play(SFX_MENU_BACK);
      return true;
    }

    if (ev.tap) {
      sel_ = (sel_ + 1) % ROW_COUNT;
      if (sfx_) sfx_->play(SFX_MENU_TICK);
    }

    if (ev.selectHold) {
      // Only sets dirty flag in RAM — ZERO NVS writes inside render/UI loop!
      switch (sel_) {
        case 0: mod_->cycleTheme(nowMs); break;
        case 1: mod_->cycleAccessory(nowMs); break;
        case 2: mod_->cycleEyeStyle(nowMs); break;
        case 3: mod_->setAnimalsEnabled(!mod_->animalsEnabled(), nowMs); break;
        case 4: mod_->setSecretEventsEnabled(!mod_->secretEventsEnabled(), nowMs); break;
        case 5: mod_->cycleIdleCategory(nowMs); break;
        case 6: mod_->cycleAnimFreq(nowMs); break;
        default: break;
      }
      if (sfx_) sfx_->play(SFX_MENU_SELECT);
    }

    render(oled, ev);
    return false;
  }

  // Animated Main Menu Icons (zero heap)
  static void drawAnimalsIcon(Adafruit_SSD1306& oled, int16_t cx, int16_t cy, uint32_t nowMs) {
    bool wave = ((nowMs / 320) & 1) == 0;
    AnimalMod::drawSpriteP(oled, cx - 6, cy - 7,
                           wave ? AnimalMod::SPR_PENGUIN_WAVE : AnimalMod::SPR_PENGUIN_WALK_A,
                           12, 14, false);
    if (wave) oled.drawPixel(cx + 9, cy - 8, SSD1306_WHITE);
    else      oled.drawPixel(cx - 9, cy - 6, SSD1306_WHITE);
  }

  static void drawCustomizeIcon(Adafruit_SSD1306& oled, int16_t cx, int16_t cy, uint32_t nowMs) {
    // Cozy winter beanie + sparkles!
    int16_t bob = ((nowMs / 360) & 1) ? -1 : 0;
    oled.drawRoundRect(cx - 9, cy - 3 + bob, 18, 10, 4, SSD1306_WHITE);
    oled.fillRect(cx - 10, cy + 4 + bob, 20, 3, SSD1306_WHITE);
    oled.fillCircle(cx, cy - 6 + bob, 3, SSD1306_WHITE);
    if ((nowMs / 260) & 1) oled.drawPixel(cx + 10, cy - 7, SSD1306_WHITE);
  }

private:
  void render(Adafruit_SSD1306& oled, const TouchEvents& ev) {
    if (sel_ < top_) top_ = sel_;
    if (sel_ >= top_ + 4) top_ = sel_ - 3;

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);

    oled.setCursor(2, 1);  oled.print(F("CUSTOMIZE"));
    oled.setCursor(98, 1); oled.printf("%u/%u", (unsigned)(sel_ + 1), (unsigned)ROW_COUNT);
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    for (uint8_t row = 0; row < 4; row++) {
      uint8_t idx = top_ + row;
      if (idx >= ROW_COUNT) break;
      int16_t y = 13 + row * 11;
      bool isSel = (idx == sel_);

      if (isSel) {
        oled.fillRoundRect(1, y - 1, 121, 10, 2, SSD1306_WHITE);
        oled.setTextColor(SSD1306_BLACK);
      } else {
        oled.setTextColor(SSD1306_WHITE);
      }

      oled.setCursor(4, y);
      switch (idx) {
        case 0: oled.print(F("Thm: ")); oled.print(themeName(mod_->theme())); break;
        case 1: oled.print(F("Acc: ")); oled.print(accessoryName(mod_->accessory())); break;
        case 2: oled.print(F("Eye: ")); oled.print(eyeStyleName(mod_->eyeStyle())); break;
        case 3: oled.print(F("Animals: ")); oled.print(mod_->animalsEnabled() ? F("ON") : F("OFF")); break;
        case 4: oled.print(F("Secrets: ")); oled.print(mod_->secretEventsEnabled() ? F("ON") : F("OFF")); break;
        case 5: oled.print(F("Idle: ")); oled.print(idleCategoryName(mod_->idleCategory())); break;
        case 6: oled.print(F("Freq: ")); oled.print(animFreqName(mod_->animFreq())); break;
      }

      if (isSel && ev.down && ev.heldMs > 60 && ev.heldMs < TOUCH_SELECT_HOLD_MS) {
        float p = (float)ev.heldMs / (float)TOUCH_SELECT_HOLD_MS;
        oled.drawFastHLine(3, y + 8, (int16_t)(p * 117.0f), SSD1306_BLACK);
      }
    }

    oled.setTextColor(SSD1306_WHITE);
    int16_t trackH = 42;
    int16_t thumbH = 14;
    int16_t thumbY = 12 + ((trackH - thumbH) * sel_) / (ROW_COUNT - 1);
    oled.drawFastVLine(125, 12, trackH, SSD1306_WHITE);
    oled.fillRect(124, thumbY, 3, thumbH, SSD1306_WHITE);

    oled.setCursor(2, 56);
    oled.print(F("TAP:Next  HOLD:Change"));

    if (ev.down && ev.heldMs > 520) {
      float p = constrain((float)(ev.heldMs - 520) / (float)(TOUCH_EXIT_HOLD_MS - 520), 0.0f, 1.0f);
      oled.fillRect(0, 0, 128, 3, SSD1306_BLACK);
      oled.fillRect(2, 1, (int16_t)(p * 124.0f), 2, SSD1306_WHITE);
    }

    oled.display();
  }

  CustomizationModule* mod_ = nullptr;
  SoundEngine*         sfx_ = nullptr;
  uint8_t              sel_ = 0;
  uint8_t              top_ = 0;
};

} // namespace CustomMod
