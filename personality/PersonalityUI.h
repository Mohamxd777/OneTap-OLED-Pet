#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>
#include "PersonalityTypes.h"
#include "PersonalityModule.h"
#include "../input.h"
#include "../sound.h"

// ============================================================================
// personality/PersonalityUI.h
// 60 FPS Zero-Heap OLED Personality Selector & Main Menu Icon.
//
// Guarantees:
//   - View all 4 personalities, see currently active one, switch live without reboot.
//   - ZERO heap allocations inside render().
//   - ZERO Preferences/NVS writes inside render() or updateAndDraw().
// ============================================================================

namespace PersonalityMod {

class PersonalityUI {
public:
  void begin(PersonalityModule* mod, SoundEngine* sfx) {
    mod_ = mod;
    sfx_ = sfx;
  }

  void enter() {
    if (mod_) cursor_ = (uint8_t)mod_->active();
    confirmUntilMs_ = 0;
  }

  // Returns true to exit back to Main Menu
  bool updateAndDraw(Adafruit_SSD1306& oled, const TouchEvents& ev, uint32_t nowMs) {
    if (!mod_) return true;

    if (ev.exitHold) {
      if (sfx_) sfx_->play(SFX_MENU_BACK);
      return true;
    }

    if (ev.tap) {
      cursor_ = (cursor_ + 1) % PERS_COUNT;
      if (sfx_) sfx_->play(SFX_MENU_TICK);
    }

    if (ev.selectHold) {
      // Switches personality live; storage_ only sets dirty flag (NO NVS write in render!)
      mod_->setPersonality((PersonalityType)cursor_, nowMs);
      confirmUntilMs_ = nowMs + 900;
      if (sfx_) sfx_->play(SFX_MENU_SELECT);
    }

    render(oled, mod_->active(), ev, nowMs);
    return false;
  }

  void render(Adafruit_SSD1306& oled, PersonalityType active,
              const TouchEvents& ev, uint32_t nowMs) const {
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);

    // Header
    oled.setCursor(2, 1); oled.print(F("PERSONALITY"));
    if (nowMs < confirmUntilMs_) {
      oled.setCursor(86, 1); oled.print(F("SAVED!"));
    } else {
      oled.setCursor(98, 1); oled.printf("%u/%u", (unsigned)(cursor_ + 1), (unsigned)PERS_COUNT);
    }
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    // Left list (4 personalities, x=0..86)
    for (uint8_t i = 0; i < PERS_COUNT; i++) {
      int16_t y = 13 + i * 10;
      bool isSel = (i == cursor_);
      bool isAct = (i == (uint8_t)active);
      if (isSel) {
        oled.fillRoundRect(1, y - 1, 84, 9, 2, SSD1306_WHITE);
        oled.setTextColor(SSD1306_BLACK);
      } else {
        oled.setTextColor(SSD1306_WHITE);
      }
      oled.setCursor(4, y);
      oled.print(isAct ? "*" : " ");
      oled.print(personalityName((PersonalityType)i));
      if (isSel && ev.down && ev.heldMs > 60 && ev.heldMs < TOUCH_SELECT_HOLD_MS) {
        float p = (float)ev.heldMs / (float)TOUCH_SELECT_HOLD_MS;
        oled.drawFastHLine(3, y + 7, (int16_t)(p * 80.0f), SSD1306_BLACK);
      }
    }
    oled.setTextColor(SSD1306_WHITE);

    // Right preview badge (x=89..126): live animated icon for highlighted personality!
    oled.drawRoundRect(89, 13, 37, 36, 4, SSD1306_WHITE);
    drawMainMenuIcon(oled, 107, 31, (PersonalityType)cursor_, nowMs);

    // Compact description & live AI behavioral trait footer (zero heap!)
    oled.setCursor(2, 55);
    if (((nowMs / 2800) % 2) == 0 || !mod_) {
      oled.print(personalityDesc((PersonalityType)cursor_));
    } else {
      oled.printf("AI:%s R:%u", patternName(mod_->pattern()), (unsigned)mod_->memory().rareCount);
    }

    // Exit hold progress bar
    if (ev.down && ev.heldMs > 520) {
      float p = constrain((float)(ev.heldMs - 520) / (float)(TOUCH_EXIT_HOLD_MS - 520), 0.0f, 1.0f);
      oled.fillRect(0, 0, 128, 3, SSD1306_BLACK);
      oled.fillRect(2, 1, (int16_t)(p * 124.0f), 2, SSD1306_WHITE);
    }

    oled.display();
  }

  // Animated 24x24 Main Menu / Preview Icon adapting to PersonalityType!
  static void drawMainMenuIcon(Adafruit_SSD1306& oled, int16_t cx, int16_t cy,
                               PersonalityType p, uint32_t nowMs) {
    float t = nowMs * 0.001f;
    if (p == PERS_PLAYFUL) {
      // Bouncing wink face + sparkle
      int16_t b = (int16_t)roundf(sinf(t * 7.5f) * 2.5f);
      oled.drawCircle(cx, cy + b, 9, SSD1306_WHITE);
      oled.fillCircle(cx - 3, cy - 2 + b, 2, SSD1306_WHITE);
      oled.drawFastHLine(cx + 1, cy - 2 + b, 4, SSD1306_WHITE);
      oled.drawLine(cx - 3, cy + 3 + b, cx, cy + 5 + b, SSD1306_WHITE);
      oled.drawLine(cx, cy + 5 + b, cx + 3, cy + 3 + b, SSD1306_WHITE);
      if (((nowMs / 250) % 2) == 0) oled.fillCircle(cx + 9, cy - 8, 1, SSD1306_WHITE);
    } else if (p == PERS_FOCUSED) {
      // Calm concentric target reticle
      oled.drawCircle(cx, cy, 9, SSD1306_WHITE);
      oled.drawCircle(cx, cy, 4, SSD1306_WHITE);
      oled.drawFastHLine(cx - 11, cy, 5, SSD1306_WHITE);
      oled.drawFastHLine(cx + 7,  cy, 5, SSD1306_WHITE);
      oled.drawFastVLine(cx, cy - 11, 5, SSD1306_WHITE);
      oled.drawFastVLine(cx, cy + 7,  5, SSD1306_WHITE);
      oled.fillCircle(cx, cy, 1, SSD1306_WHITE);
    } else if (p == PERS_SLEEPY) {
      // Cozy crescent moon + floating 'z'
      oled.fillCircle(cx - 2, cy + 1, 7, SSD1306_WHITE);
      oled.fillCircle(cx + 2, cy - 1, 6, SSD1306_BLACK);
      int16_t drift = (int16_t)((nowMs / 350) % 4);
      oled.setTextSize(1);
      oled.setCursor(cx + 4, cy - 10 - drift / 2);
      oled.print('z');
    } else {
      // Competitive trophy / crown bolt!
      int16_t pY = ((nowMs / 240) % 2 == 0) ? -1 : 0;
      oled.drawRoundRect(cx - 7, cy - 7 + pY, 14, 9, 2, SSD1306_WHITE);
      oled.drawLine(cx - 7, cy - 5 + pY, cx - 10, cy - 2 + pY, SSD1306_WHITE);
      oled.drawLine(cx + 7, cy - 5 + pY, cx + 10, cy - 2 + pY, SSD1306_WHITE);
      oled.drawFastVLine(cx, cy + 2 + pY, 5, SSD1306_WHITE);
      oled.fillRect(cx - 5, cy + 7 + pY, 11, 2, SSD1306_WHITE);
      oled.fillCircle(cx, cy - 3 + pY, 2, SSD1306_WHITE);
    }
  }

private:
  PersonalityModule* mod_            = nullptr;
  SoundEngine*       sfx_            = nullptr;
  uint8_t            cursor_         = 0;
  uint32_t           confirmUntilMs_ = 0;
};

} // namespace PersonalityMod
