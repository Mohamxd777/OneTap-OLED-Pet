#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>
#include "EvolutionTypes.h"
#include "EvolutionModule.h"
#include "../input.h"
#include "../sound.h"

// ============================================================================
// evolution/EvolutionUI.h
// 60 FPS Zero-Heap Evolution OLED Screen & Main Menu Icon.
//
// Guarantees:
//   - ZERO heap allocations inside render().
//   - ZERO Preferences/NVS writes inside render() or updateAndDraw().
//   - Distinct animated avatar per stage: Baby Bot -> Buddy Bot -> Elite Bot.
// ============================================================================

namespace EvolutionMod {

class EvolutionUI {
public:
  void begin(EvolutionModule* mod, SoundEngine* sfx) {
    mod_ = mod;
    sfx_ = sfx;
  }

  bool updateAndDraw(Adafruit_SSD1306& oled, const TouchEvents& ev, uint32_t nowMs) {
    if (!mod_) return true;

    if (ev.exitHold) {
      if (sfx_) sfx_->play(SFX_MENU_BACK);
      return true;
    }

    if (ev.tap) {
      cheerUntilMs_ = nowMs + 700;
      if (sfx_) sfx_->play(SFX_HAPPY);
    }

    render(oled, mod_->snapshot(), ev, nowMs);
    return false;
  }

  void render(Adafruit_SSD1306& oled, const EvolutionSnapshot& s,
              const TouchEvents& ev, uint32_t nowMs) const {
    float t = nowMs * 0.001f;
    bool cheering = (nowMs < cheerUntilMs_);

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);

    oled.setCursor(2, 1);  oled.print(F("EVOLUTION"));
    oled.setCursor(82, 1); oled.printf("LVL %2u", (unsigned)s.level);
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    drawStageAvatar(oled, 22, 34, s.stage, t, nowMs, cheering);

    oled.setCursor(48, 14);
    oled.print(stageName(s.stage));

    oled.setCursor(48, 25);
    oled.printf("XP:%lu/%lu", (unsigned long)s.xpIntoLevel, (unsigned long)s.xpForNextLevel);

    oled.drawRoundRect(48, 36, 76, 9, 2, SSD1306_WHITE);
    int16_t fillW = (int16_t)((s.progressPct * 72U) / 100U);
    if (fillW > 0) oled.fillRect(50, 38, fillW, 5, SSD1306_WHITE);

    oled.setCursor(48, 47);
    oled.printf("TOT:%lu %u%%", (unsigned long)s.totalXp, (unsigned)s.progressPct);

    oled.setCursor(2, 56);
    oled.print(F("TAP:Cheer  G5:Back"));

    if (ev.down && ev.heldMs > 520) {
      float p = constrain((float)(ev.heldMs - 520) / (float)(TOUCH_EXIT_HOLD_MS - 520), 0.0f, 1.0f);
      oled.fillRect(0, 0, 128, 3, SSD1306_BLACK);
      oled.fillRect(2, 1, (int16_t)(p * 124.0f), 2, SSD1306_WHITE);
    }

    oled.display();
  }

  static void drawMainMenuIcon(Adafruit_SSD1306& oled, int16_t cx, int16_t cy,
                               EvolutionStage st, uint32_t nowMs) {
    int16_t bob = (int16_t)roundf(sinf(nowMs * 0.006f) * 2.0f);
    int16_t y = cy + bob;
    if (st == EVO_BABY) {
      oled.drawRoundRect(cx - 8, y - 4, 16, 12, 4, SSD1306_WHITE);
      oled.drawFastVLine(cx, y - 9, 5, SSD1306_WHITE);
      oled.fillCircle(cx - 2, y - 9, 1, SSD1306_WHITE);
      oled.fillCircle(cx + 2, y - 9, 1, SSD1306_WHITE);
      oled.fillCircle(cx - 3, y + 1, 2, SSD1306_WHITE);
      oled.fillCircle(cx + 3, y + 1, 2, SSD1306_WHITE);
    } else if (st == EVO_BUDDY) {
      oled.drawRoundRect(cx - 9, y - 6, 18, 13, 4, SSD1306_WHITE);
      oled.fillRect(cx - 12, y - 2, 3, 6, SSD1306_WHITE);
      oled.fillRect(cx + 9,  y - 2, 3, 6, SSD1306_WHITE);
      oled.fillCircle(cx - 4, y - 1, 2, SSD1306_WHITE);
      oled.fillCircle(cx + 4, y - 1, 2, SSD1306_WHITE);
      oled.drawFastHLine(cx - 2, y + 3, 5, SSD1306_WHITE);
    } else {
      oled.drawRoundRect(cx - 9, y - 4, 18, 12, 3, SSD1306_WHITE);
      oled.fillTriangle(cx - 6, y - 5, cx - 4, y - 10, cx - 1, y - 5, SSD1306_WHITE);
      oled.fillTriangle(cx - 2, y - 5, cx,     y - 11, cx + 2, y - 5, SSD1306_WHITE);
      oled.fillTriangle(cx + 1, y - 5, cx + 4, y - 10, cx + 6, y - 5, SSD1306_WHITE);
      oled.fillRect(cx - 6, y - 1, 12, 3, SSD1306_WHITE);
    }
  }

private:
  static void drawStageAvatar(Adafruit_SSD1306& oled, int16_t cx, int16_t cy,
                              EvolutionStage st, float t, uint32_t nowMs, bool cheering) {
    int16_t bob = -(int16_t)roundf(fabsf(sinf(t * (cheering ? 12.0f : 4.5f))) * (cheering ? 4.0f : 2.0f));
    int16_t hy  = cy + bob;
    bool blink  = !cheering && ((nowMs % 3400) < 120);

    if (st == EVO_BABY) {
      oled.drawFastVLine(cx, hy - 14, 6, SSD1306_WHITE);
      oled.drawLine(cx, hy - 14, cx - 4, hy - 17, SSD1306_WHITE);
      oled.drawLine(cx, hy - 14, cx + 4, hy - 17, SSD1306_WHITE);
      oled.drawRoundRect(cx - 10, hy - 8, 21, 16, 6, SSD1306_WHITE);
      if (blink) {
        oled.drawFastHLine(cx - 6, hy - 1, 4, SSD1306_WHITE);
        oled.drawFastHLine(cx + 3, hy - 1, 4, SSD1306_WHITE);
      } else {
        oled.fillCircle(cx - 4, hy - 1, 3, SSD1306_WHITE);
        oled.drawPixel(cx - 5, hy - 2, SSD1306_BLACK);
        oled.fillCircle(cx + 4, hy - 1, 3, SSD1306_WHITE);
        oled.drawPixel(cx + 3, hy - 2, SSD1306_BLACK);
      }
      oled.drawFastHLine(cx - 2, hy + 4, 5, SSD1306_WHITE);
    } else if (st == EVO_BUDDY) {
      oled.drawCircle(cx, hy - 2, 13, SSD1306_WHITE);
      oled.fillRect(cx - 14, hy, 29, 15, SSD1306_BLACK);
      oled.fillRoundRect(cx - 15, hy - 5, 4, 9, 1, SSD1306_WHITE);
      oled.fillRoundRect(cx + 12, hy - 5, 4, 9, 1, SSD1306_WHITE);
      oled.fillRoundRect(cx - 11, hy - 8, 23, 16, 4, SSD1306_BLACK);
      oled.drawRoundRect(cx - 11, hy - 8, 23, 16, 4, SSD1306_WHITE);
      if (cheering) {
        oled.drawLine(cx - 7, hy, cx - 5, hy - 3, SSD1306_WHITE);
        oled.drawLine(cx - 5, hy - 3, cx - 3, hy, SSD1306_WHITE);
        oled.drawLine(cx + 3, hy, cx + 5, hy - 3, SSD1306_WHITE);
        oled.drawLine(cx + 5, hy - 3, cx + 7, hy, SSD1306_WHITE);
      } else if (blink) {
        oled.drawFastHLine(cx - 7, hy - 1, 5, SSD1306_WHITE);
        oled.drawFastHLine(cx + 3, hy - 1, 5, SSD1306_WHITE);
      } else {
        oled.fillCircle(cx - 5, hy - 1, 3, SSD1306_WHITE);
        oled.drawPixel(cx - 6, hy - 2, SSD1306_BLACK);
        oled.fillCircle(cx + 5, hy - 1, 3, SSD1306_WHITE);
        oled.drawPixel(cx + 4, hy - 2, SSD1306_BLACK);
      }
      oled.drawFastHLine(cx - 3, hy + 4, 7, SSD1306_WHITE);
    } else {
      oled.fillTriangle(cx - 9, hy - 9, cx - 6, hy - 16, cx - 2, hy - 9, SSD1306_WHITE);
      oled.fillTriangle(cx - 3, hy - 9, cx,     hy - 18, cx + 3, hy - 9, SSD1306_WHITE);
      oled.fillTriangle(cx + 2, hy - 9, cx + 6, hy - 16, cx + 9, hy - 9, SSD1306_WHITE);
      oled.drawRoundRect(cx - 12, hy - 8, 25, 17, 4, SSD1306_WHITE);
      oled.fillRoundRect(cx - 9, hy - 4, 8, 5, 1, SSD1306_WHITE);
      oled.fillRoundRect(cx + 2, hy - 4, 8, 5, 1, SSD1306_WHITE);
      oled.drawFastHLine(cx - 1, hy - 2, 3, SSD1306_WHITE);
      oled.drawFastHLine(cx - 3, hy + 4, 7, SSD1306_WHITE);
      float a = t * 3.0f;
      oled.fillCircle(cx + (int16_t)(cosf(a) * 16), hy + (int16_t)(sinf(a) * 12), 1, SSD1306_WHITE);
      oled.fillCircle(cx - (int16_t)(cosf(a) * 16), hy - (int16_t)(sinf(a) * 12), 1, SSD1306_WHITE);
    }

    oled.drawFastHLine(cx - 10, cy + 15, 21, SSD1306_WHITE);
    for (uint8_t i = 0; i <= (uint8_t)st; i++) {
      oled.fillCircle(cx - 6 + i * 6, cy + 18, 1, SSD1306_WHITE);
    }
  }

  EvolutionModule* mod_          = nullptr;
  SoundEngine*     sfx_          = nullptr;
  uint32_t         cheerUntilMs_ = 0;
};

} // namespace EvolutionMod
