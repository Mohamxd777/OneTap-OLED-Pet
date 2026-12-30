#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>
#include "ConstellationTypes.h"
#include "ConstellationModule.h"
#include "../input.h"
#include "../sound.h"

// ============================================================================
// constellation/ConstellationUI.h
// Compact 128x64 Monochrome OLED Star-Map & Build Selector (100% offline!).
//
// Controls (GPIO4 Touch + GPIO5 Push Button):
//   - G4 Tap        : Cycle through all 12 stars on the connected star map
//   - G4 Hold       : If selected star is a Choice Pair (5/6 or 7/8) & unlocked,
//                     activate it as your current build focus!
//   - G4 Triple-Tap : Reset active branch build choices (cooldown-protected;
//                     NEVER erases permanent unlocked stars or claims!)
//   - G5 Short / G4 Exit-Hold : Return to Main Menu
// ============================================================================

namespace ConstellationMod {

class ConstellationUI {
public:
  void begin(ConstellationModule* mod, SoundEngine* sfx) {
    mod_ = mod;
    sfx_ = sfx;
  }

  void enter() { sel_ = 0; }

  bool updateAndDraw(Adafruit_SSD1306& oled, const TouchEvents& ev, const ButtonEvents& btn, uint32_t nowMs) {
    if (!mod_) return true;

    if (btn.shortPress || ev.exitHold) {
      if (sfx_) sfx_->play(SFX_MENU_BACK);
      return true;
    }

    if (ev.tripleTap) {
      mod_->resetBuild(nowMs, false);
    } else if (ev.tap) {
      sel_ = (uint8_t)((sel_ + 1U) % CONST_NODE_COUNT);
      if (sfx_) sfx_->play(SFX_MENU_TICK);
    }

    if (ev.selectHold) {
      const ConstellationNodeDef& d = CONSTELLATION_NODES[sel_];
      if (d.choiceGroup == 1) {
        mod_->selectBranch(0, (sel_ == STAR_TACTICIAN) ? 1 : 2, nowMs);
      } else if (d.choiceGroup == 2) {
        mod_->selectBranch(1, (sel_ == STAR_HARMONIC_SOUL) ? 1 : 2, nowMs);
      } else {
        mod_->evaluateNow(nowMs, true);
      }
    }

    render(oled, ev, nowMs);
    return false;
  }

  static void drawMainMenuIcon(Adafruit_SSD1306& oled, int16_t cx, int16_t cy,
                               uint8_t litStars, uint32_t nowMs) {
    // 4-star mini connected constellation icon
    int16_t x0 = cx - 9, y0 = cy + 4;
    int16_t x1 = cx - 2, y1 = cy - 6;
    int16_t x2 = cx + 6, y2 = cy + 2;
    int16_t x3 = cx + 10, y3 = cy - 5;
    oled.drawLine(x0, y0, x1, y1, SSD1306_WHITE);
    oled.drawLine(x1, y1, x2, y2, SSD1306_WHITE);
    oled.drawLine(x2, y2, x3, y3, SSD1306_WHITE);
    oled.fillCircle(x0, y0, 2, SSD1306_WHITE);
    oled.fillCircle(x1, y1, 2, SSD1306_WHITE);
    oled.fillCircle(x2, y2, 2, SSD1306_WHITE);
    if (litStars >= 6 && ((nowMs / 280) & 1) == 0) oled.fillCircle(x3, y3, 2, SSD1306_WHITE);
    else                                          oled.drawCircle(x3, y3, 2, SSD1306_WHITE);
  }

private:
  void render(Adafruit_SSD1306& oled, const TouchEvents& ev, uint32_t nowMs) const {
    ConstellationSnapshot s = mod_->snapshot();
    const ConstellationNodeDef& d = CONSTELLATION_NODES[sel_];
    bool unl = mod_->isUnlocked(d.id);
    bool isChosen = (sel_ == STAR_TACTICIAN && s.choiceAction == 1) ||
                    (sel_ == STAR_RIFT_VOYAGER && s.choiceAction == 2) ||
                    (sel_ == STAR_HARMONIC_SOUL && s.choiceSpirit == 1) ||
                    (sel_ == STAR_ASCENDANT_CORE && s.choiceSpirit == 2);

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(2, 1);  oled.print(F("CONSTELLATION"));
    oled.setCursor(92, 1); oled.printf("%2u/12", (unsigned)s.unlockedCount);
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    // Draw prerequisite constellation lines for unlocked edges
    for (uint8_t i = 0; i < CONST_NODE_COUNT; i++) {
      const ConstellationNodeDef& n = CONSTELLATION_NODES[i];
      bool nLit = ((s.unlockedMask & (1U << i)) != 0);
      if (n.prereqA < CONST_NODE_COUNT && (nLit || (s.unlockedMask & (1U << n.prereqA)))) {
        oled.drawLine(CONSTELLATION_NODES[n.prereqA].sx, CONSTELLATION_NODES[n.prereqA].sy,
                      n.sx, n.sy, SSD1306_WHITE);
      }
      if (n.prereqB < CONST_NODE_COUNT && nLit) {
        oled.drawLine(CONSTELLATION_NODES[n.prereqB].sx, CONSTELLATION_NODES[n.prereqB].sy,
                      n.sx, n.sy, SSD1306_WHITE);
      }
    }

    // Draw 12 stars
    for (uint8_t i = 0; i < CONST_NODE_COUNT; i++) {
      const ConstellationNodeDef& n = CONSTELLATION_NODES[i];
      bool lit = ((s.unlockedMask & (1U << i)) != 0);
      if (i == sel_) {
        int16_t r = ((nowMs / 240) & 1) ? 4 : 3;
        oled.drawCircle(n.sx, n.sy, r, SSD1306_WHITE);
      }
      if (lit) oled.fillCircle(n.sx, n.sy, 2, SSD1306_WHITE);
      else     oled.drawPixel(n.sx, n.sy, SSD1306_WHITE);
    }

    // Selected Star Info Strip (y=43..63)
    oled.drawFastHLine(0, 42, 128, SSD1306_WHITE);
    oled.setCursor(2, 44);
    oled.printf("%s%s", d.name, isChosen ? " [ACT]" : (unl ? " [LIT]" : ""));
    oled.setCursor(2, 54);
    oled.print(unl ? d.rewardLabel : d.desc);

    if (ev.down && ev.heldMs > 520) {
      int16_t w = (int16_t)constrain((long)(ev.heldMs - 520) * 124L / 850L, 0L, 124L);
      oled.fillRect(2, 62, w, 2, SSD1306_WHITE);
    }
    oled.display();
  }

  ConstellationModule* mod_ = nullptr;
  SoundEngine*         sfx_ = nullptr;
  uint8_t              sel_ = 0;
};

} // namespace ConstellationMod
