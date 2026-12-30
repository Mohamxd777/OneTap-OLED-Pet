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
// 60 FPS Zero-Heap Evolution + Phase 8 Ascension & Path Selector OLED Screen.
//
// Controls (Existing GPIO4 + GPIO5 Only):
//   - View 0 (Ascension Overview):
//       TAP GPIO4        -> Switch to Path Selector (when unlocked) or Cheer
//       HOLD GPIO4 ~450m -> Cheer animation
//       GPIO5 / ExitHold -> Back to Main Menu
//   - View 1 (Evolution Path Selector):
//       TAP GPIO4        -> Cycle Guardian / Explorer / Champion / Dreamer / Back
//       HOLD GPIO4 ~450m -> Attune selected Path (never resets Evolution!)
//       GPIO5 / ExitHold -> Return to Overview
//
// Guarantees:
//   - ZERO heap allocations inside render().
//   - ZERO Preferences/NVS writes inside render() (only marks dirty via service).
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
      if (view_ == 1) { view_ = 0; return false; }
      return true;
    }

    EvolutionSnapshot s = mod_->snapshot();
    if (view_ == 0) {
      if (ev.tap) {
        if (mod_->isPathUnlocked()) {
          view_ = 1;
          pathCursor_ = (s.path == PATH_NONE) ? 1 : (uint8_t)s.path;
          if (sfx_) sfx_->play(SFX_MENU_TICK);
        } else {
          cheerUntilMs_ = nowMs + 700;
          if (sfx_) sfx_->play(SFX_HAPPY);
        }
      } else if (ev.selectHold) {
        cheerUntilMs_ = nowMs + 700;
        if (sfx_) sfx_->play(SFX_HAPPY);
      }
      renderOverview(oled, s, ev, nowMs);
    } else {
      if (ev.tap) {
        pathCursor_ = (uint8_t)((pathCursor_ % 5U) + 1U); // 1..4 = Paths, 5 = Back to Overview
        if (sfx_) sfx_->play(SFX_MENU_TICK);
      } else if (ev.selectHold) {
        if (pathCursor_ >= 1 && pathCursor_ <= 4) {
          if (mod_->setPathStrict(pathCursor_, nowMs)) {
            if (sfx_) sfx_->play(SFX_WIN);
            view_ = 0;
            cheerUntilMs_ = nowMs + 900;
          } else {
            if (sfx_) sfx_->play(SFX_SAD); // 10s switch cooldown
          }
        } else {
          view_ = 0;
          if (sfx_) sfx_->play(SFX_MENU_BACK);
        }
      }
      renderPathPicker(oled, mod_->snapshot(), ev);
    }
    return false;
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
  void renderOverview(Adafruit_SSD1306& oled, const EvolutionSnapshot& s,
                      const TouchEvents& ev, uint32_t nowMs) const {
    float t = nowMs * 0.001f;
    bool cheering = (nowMs < cheerUntilMs_);

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);

    oled.setCursor(2, 1);  oled.print(s.ascension > ASC_NONE ? F("ASCENSION") : F("EVOLUTION"));
    oled.setCursor(82, 1); oled.printf("LVL %2u", (unsigned)s.level);
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    drawStageAvatar(oled, 21, 33, s.stage, s.ascension, s.path, t, nowMs, cheering);

    oled.setCursor(45, 13);
    oled.print(s.ascension > ASC_NONE ? ascensionName(s.ascension) : stageName(s.stage));

    oled.setCursor(45, 23);
    if (s.ascension > ASC_NONE) {
      oled.printf("Path:%s", pathName(s.path));
    } else {
      oled.printf("XP:%lu/%lu", (unsigned long)s.xpIntoLevel, (unsigned long)s.xpForNextLevel);
    }

    oled.drawRoundRect(45, 34, 79, 8, 2, SSD1306_WHITE);
    uint8_t barPct = (s.ascension > ASC_NONE)
      ? (uint8_t)((s.ascMilestones * 100U) / ASC_MILESTONE_COUNT)
      : s.progressPct;
    int16_t fillW = (int16_t)((barPct * 75U) / 100U);
    if (fillW > 0) oled.fillRect(47, 36, fillW, 4, SSD1306_WHITE);

    oled.setCursor(45, 45);
    if (s.ascension > ASC_NONE) {
      oled.printf("M:%u/%u XP:%lu", (unsigned)s.ascMilestones, (unsigned)ASC_MILESTONE_COUNT, (unsigned long)s.totalXp);
    } else {
      oled.printf("TOT:%lu %u%%", (unsigned long)s.totalXp, (unsigned)s.progressPct);
    }

    oled.setCursor(2, 56);
    oled.print(mod_->isPathUnlocked() ? F("TAP:Path   G5:Back") : F("TAP:Cheer  G5:Back"));

    drawExitBar(oled, ev);
    oled.display();
  }

  void renderPathPicker(Adafruit_SSD1306& oled, const EvolutionSnapshot& s,
                        const TouchEvents& ev) const {
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(2, 1);  oled.print(F("EVOLUTION PATH"));
    oled.setCursor(98, 1); oled.print(ascensionShort(s.ascension));
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    for (uint8_t i = 0; i < 4; i++) {
      uint8_t pid = i + 1;
      int16_t y   = 13 + i * 10;
      bool sel    = (pathCursor_ == pid);
      bool act    = ((uint8_t)s.path == pid);
      if (sel) {
        oled.fillRect(2, y, 124, 9, SSD1306_WHITE);
        oled.setTextColor(SSD1306_BLACK);
      } else {
        oled.setTextColor(SSD1306_WHITE);
      }
      oled.setCursor(5, y + 1);
      oled.printf("%c%s", act ? '*' : ' ', EVOLUTION_PATHS[pid].name);
      oled.setCursor(74, y + 1);
      oled.print(EVOLUTION_PATHS[pid].oledTag);
    }

    oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(2, 56);
    if (pathCursor_ == 5) oled.print(F(">BACK  HLD:Return"));
    else                  oled.print(F("TAP:Nxt HLD:Set G5:Bk"));
    drawExitBar(oled, ev);
    oled.display();
  }

  static void drawExitBar(Adafruit_SSD1306& oled, const TouchEvents& ev) {
    if (ev.down && ev.heldMs > 520) {
      float p = constrain((float)(ev.heldMs - 520) / (float)(TOUCH_EXIT_HOLD_MS - 520), 0.0f, 1.0f);
      oled.fillRect(0, 0, 128, 3, SSD1306_BLACK);
      oled.fillRect(2, 1, (int16_t)(p * 124.0f), 2, SSD1306_WHITE);
    }
  }

  static void drawStageAvatar(Adafruit_SSD1306& oled, int16_t cx, int16_t cy,
                              EvolutionStage st, AscensionRank asc, EvolutionPath path,
                              float t, uint32_t nowMs, bool cheering) {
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
      if (blink) {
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
      // Crown + optional Ascension halo / wings / orbital stars!
      oled.fillTriangle(cx - 9, hy - 9, cx - 6, hy - 15, cx - 2, hy - 9, SSD1306_WHITE);
      oled.fillTriangle(cx - 3, hy - 9, cx,     hy - 17, cx + 3, hy - 9, SSD1306_WHITE);
      oled.fillTriangle(cx + 2, hy - 9, cx + 6, hy - 15, cx + 9, hy - 9, SSD1306_WHITE);
      oled.drawRoundRect(cx - 12, hy - 8, 25, 17, 4, SSD1306_WHITE);
      oled.fillRoundRect(cx - 9, hy - 4, 8, 5, 1, SSD1306_WHITE);
      oled.fillRoundRect(cx + 2, hy - 4, 8, 5, 1, SSD1306_WHITE);
      oled.drawFastHLine(cx - 1, hy - 2, 3, SSD1306_WHITE);
      oled.drawFastHLine(cx - 3, hy + 4, 7, SSD1306_WHITE);

      if (asc >= ASC_AWAKENED) {
        float a = t * (2.6f + 0.5f * (float)asc);
        uint8_t orbs = (asc >= ASC_CELESTIAL) ? 3 : 2;
        for (uint8_t k = 0; k < orbs; k++) {
          float ang = a + k * (6.283f / (float)orbs);
          oled.fillCircle(cx + (int16_t)(cosf(ang) * 16), hy + (int16_t)(sinf(ang) * 11), 1, SSD1306_WHITE);
        }
      }
      if (path == PATH_CHAMPION || asc >= ASC_ETERNAL) {
        oled.drawLine(cx - 14, hy - 4, cx - 18, hy - 8, SSD1306_WHITE);
        oled.drawLine(cx + 14, hy - 4, cx + 18, hy - 8, SSD1306_WHITE);
      } else if (path == PATH_GUARDIAN) {
        oled.drawPixel(cx, hy - 19, SSD1306_WHITE);
      } else if (path == PATH_DREAMER) {
        oled.drawCircle(cx + 15, hy - 11, 2, SSD1306_WHITE);
      }
    }

    oled.drawFastHLine(cx - 10, cy + 15, 21, SSD1306_WHITE);
    uint8_t dots = (asc > ASC_NONE) ? (uint8_t)asc : ((uint8_t)st + 1U);
    int16_t startX = cx - (int16_t)((dots - 1) * 2);
    for (uint8_t i = 0; i < dots && i < 5; i++) {
      oled.fillCircle(startX + i * 4, cy + 18, 1, SSD1306_WHITE);
    }
  }

  EvolutionModule* mod_          = nullptr;
  SoundEngine*     sfx_          = nullptr;
  uint8_t          view_         = 0;
  uint8_t          pathCursor_   = 1;
  uint32_t         cheerUntilMs_ = 0;
};

} // namespace EvolutionMod
