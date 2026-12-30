#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>
#include "DimensionTypes.h"
#include "DimensionModule.h"
#include "../input.h"
#include "../sound.h"

// ============================================================================
// dimensions/DimensionUI.h
// Compact, High-Contrast 128x64 Monochrome OLED Interface for Secret Dimensions:
//   - VIEW_PORTAL  : Browse 4 Secret Dimensions (discovered show name/progress;
//                    locked show subtle cryptic anomaly clue without spoiling rules)
//   - VIEW_EXPLORE : Live 60 FPS procedural monochrome atmosphere with 3 unique
//                    discovery points (G4 Tap) + Special Interaction (G4 Hold)
//
// Zero heap allocations; zero NVS writes inside render; 100% offline GPIO4/5!
// ============================================================================

namespace DimensionMod {

class DimensionUI {
public:
  enum View : uint8_t { VIEW_PORTAL = 0, VIEW_EXPLORE };

  void begin(DimensionModule* mod, SoundEngine* sfx) {
    mod_ = mod;
    sfx_ = sfx;
  }

  void enter(View v = VIEW_PORTAL, uint8_t dimIdx = 0) {
    view_         = v;
    sel_          = dimIdx % DIM_COUNT;
    pointCursor_  = 0;
    bannerText_   = nullptr;
    bannerUntilMs_= 0;
  }

  // Returns true to exit back to Main Menu / Living World
  bool updateAndDraw(Adafruit_SSD1306& oled, const TouchEvents& ev, const ButtonEvents& btn, uint32_t nowMs) {
    if (!mod_) return true;

    if (btn.shortPress || ev.exitHold) {
      if (sfx_) sfx_->play(SFX_MENU_BACK);
      if (view_ == VIEW_EXPLORE) { view_ = VIEW_PORTAL; return false; }
      return true;
    }

    if (view_ == VIEW_PORTAL) {
      if (ev.tap) {
        sel_ = (uint8_t)((sel_ + 1U) % DIM_COUNT);
        if (sfx_) sfx_->play(SFX_MENU_TICK);
      }
      if (ev.selectHold) {
        if (mod_->enterDimension(sel_, nowMs)) {
          view_          = VIEW_EXPLORE;
          pointCursor_   = 0;
          bannerText_    = DIMENSION_DEFS[sel_].name;
          bannerUntilMs_ = nowMs + 1800UL;
        }
      }
      renderPortal(oled, ev, nowMs);
    } else {
      DimensionId id = (DimensionId)(sel_ % DIM_COUNT);
      if (ev.tap) {
        bool newlyFound = mod_->inspectDiscoveryPoint(id, pointCursor_, nowMs);
        bannerText_    = DIMENSION_DEFS[(uint8_t)id].points[pointCursor_];
        bannerUntilMs_ = nowMs + 2000UL;
        pointCursor_   = (uint8_t)((pointCursor_ + 1U) % DIM_POINTS_PER_DIM);
        if (!newlyFound && sfx_) sfx_->play(SFX_MENU_TICK);
      }
      if (ev.selectHold) {
        bool changed = mod_->performSpecialInteraction(id, nowMs);
        bannerText_    = mod_->isCompleted(id) ? DIMENSION_DEFS[(uint8_t)id].discoveryEvent
                                               : DIMENSION_DEFS[(uint8_t)id].specialAction;
        bannerUntilMs_ = nowMs + 2400UL;
        if (!changed && sfx_) sfx_->play(SFX_HAPPY);
      }
      renderDimension(oled, ev, id, nowMs);
    }
    return false;
  }

  static void drawMainMenuIcon(Adafruit_SSD1306& oled, int16_t cx, int16_t cy,
                               uint8_t discCount, uint32_t nowMs) {
    float a = nowMs * 0.004f;
    // Swirling dimensional rift vortex (two rotating rings + inner diamond)
    oled.drawCircle(cx, cy, 10, SSD1306_WHITE);
    int16_t r2 = 5 + (int16_t)(((nowMs / 240) & 1) ? 1 : 0);
    oled.drawCircle(cx, cy, r2, SSD1306_WHITE);
    oled.drawLine(cx - 4, cy, cx, cy - 4, SSD1306_WHITE);
    oled.drawLine(cx, cy - 4, cx + 4, cy, SSD1306_WHITE);
    oled.drawLine(cx + 4, cy, cx, cy + 4, SSD1306_WHITE);
    oled.drawLine(cx, cy + 4, cx - 4, cy, SSD1306_WHITE);
    if (discCount > 0) {
      oled.fillCircle(cx + (int16_t)(cosf(a) * 12), cy + (int16_t)(sinf(a) * 12), 1, SSD1306_WHITE);
    }
  }

private:
  void renderPortal(Adafruit_SSD1306& oled, const TouchEvents& ev, uint32_t nowMs) const {
    DimensionSnapshot s = mod_->snapshot();
    const DimensionDef& d = DIMENSION_DEFS[sel_];
    bool disc = mod_->isDiscovered(d.id);
    bool comp = mod_->isCompleted(d.id);
    bool elig = ((s.eligibleMask & (1U << sel_)) != 0);

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(2, 1);  oled.print(F("SECRET DIMENSIONS"));
    oled.setCursor(108, 1); oled.printf("%u/%u", (unsigned)s.discoveredCount, (unsigned)DIM_COUNT);
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    // 4 Rift Orbs across top strip
    for (uint8_t i = 0; i < DIM_COUNT; i++) {
      int16_t ox = 18 + i * 30;
      int16_t oy = 21;
      bool iDisc = ((s.discoveredMask & (1U << i)) != 0);
      bool iElig = ((s.eligibleMask & (1U << i)) != 0);
      if (i == sel_) {
        int16_t rr = ((nowMs / 220) & 1) ? 7 : 6;
        oled.drawCircle(ox, oy, rr, SSD1306_WHITE);
      }
      if (iDisc)      oled.fillCircle(ox, oy, 3, SSD1306_WHITE);
      else if (iElig) oled.drawCircle(ox, oy, 3, SSD1306_WHITE);
      else            oled.drawPixel(ox, oy, SSD1306_WHITE);
    }

    oled.drawFastHLine(0, 31, 128, SSD1306_WHITE);
    oled.setCursor(2, 34);
    if (disc) {
      oled.printf("%s [%u/3]", d.name, (unsigned)popcount8Dim(mod_->pointsMask(d.id)));
    } else if (elig) {
      oled.print(F("RIFT READY! Hold G4"));
    } else {
      oled.printf("Anomaly #%u (Sealed)", (unsigned)(sel_ + 1));
    }

    oled.setCursor(2, 44);
    if (comp)      oled.printf("Relic: %s", d.collectible);
    else if (disc) oled.printf("Act: %s", d.specialAction);
    else           oled.print(d.subtleClue);

    oled.setCursor(2, 56);
    oled.print((disc || elig) ? F("TAP:Nxt HLD:Enter G5:B") : F("TAP:Next Clue   G5:Bk"));
    drawExitBar(oled, ev);
    oled.display();
  }

  void renderDimension(Adafruit_SSD1306& oled, const TouchEvents& ev, DimensionId id, uint32_t nowMs) const {
    const DimensionDef& d = DIMENSION_DEFS[(uint8_t)id];
    uint8_t pMask = mod_->pointsMask(id);
    bool spc = mod_->isSpecialDone(id);
    bool comp = mod_->isCompleted(id);
    float t = nowMs * 0.0025f;

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(2, 1); oled.print(d.name);
    oled.setCursor(102, 1);
    oled.printf("%u/3%c", (unsigned)popcount8Dim(pMask), spc ? '*' : '.');
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    // Distinct 60 FPS Monochrome Atmosphere per Dimension (zero heap!)
    if (d.atmosphere == DATM_CLOCKWORK) {
      // Astral Clockwork: Concentric rotating gear-rings + swinging pendulum
      oled.drawCircle(64, 30, 16, SSD1306_WHITE);
      oled.drawCircle(64, 30, 9, SSD1306_WHITE);
      for (uint8_t k = 0; k < 6; k++) {
        float a = t + k * 1.047f;
        oled.fillCircle(64 + (int16_t)(cosf(a) * 16), 30 + (int16_t)(sinf(a) * 16), 1, SSD1306_WHITE);
      }
      int16_t px = 64 + (int16_t)(sinf(t * 2.2f) * 12.0f);
      oled.drawLine(64, 30, px, 44, SSD1306_WHITE);
      oled.fillCircle(px, 44, 2, SSD1306_WHITE);
    } else if (d.atmosphere == DATM_MIRROR) {
      // Glacier Mirror: Symmetric twin ice crystals & horizon reflection line
      oled.drawFastHLine(6, 32, 116, SSD1306_WHITE);
      int16_t bob = (int16_t)(sinf(t * 2.0f) * 2.0f);
      oled.drawTriangle(64, 15 + bob, 48, 30, 80, 30, SSD1306_WHITE);
      oled.drawTriangle(64, 49 - bob, 48, 34, 80, 34, SSD1306_WHITE);
      for (uint8_t k = 0; k < 5; k++) {
        int16_t sx = 14 + k * 25;
        int16_t sy = 14 + (int16_t)((nowMs / 80 + k * 7) % 16);
        oled.drawPixel(sx, sy, SSD1306_WHITE);
        oled.drawPixel(sx, 64 - sy, SSD1306_WHITE);
      }
    } else if (d.atmosphere == DATM_NULLSPACE) {
      // Nullspace Arcade: Wireframe perspective grid + glitch scanlines
      for (int16_t gx = 16; gx <= 112; gx += 24) {
        oled.drawLine(64, 14, gx, 46, SSD1306_WHITE);
      }
      for (uint8_t r = 0; r < 3; r++) {
        int16_t gy = 22 + ((int16_t)((nowMs / 70 + r * 8) % 24));
        oled.drawFastHLine(8, gy, 112, SSD1306_WHITE);
      }
      int16_t gx = (int16_t)((nowMs / 40) % 90);
      oled.fillRect(16 + gx, 16, 10, 2, SSD1306_WHITE);
    } else {
      // Whisper Sanctum: Twin moons + drifting spores + sanctuary lantern
      oled.drawCircle(24, 20, 6, SSD1306_WHITE);
      oled.drawCircle(104, 22, 4, SSD1306_WHITE);
      oled.drawRoundRect(58, 22, 12, 16, 3, SSD1306_WHITE);
      if (((nowMs / 250) & 1) == 0) oled.fillCircle(64, 30, 3, SSD1306_WHITE);
      for (uint8_t k = 0; k < 6; k++) {
        int16_t fx = 16 + k * 19 + (int16_t)(sinf(t + k) * 4.0f);
        int16_t fy = 42 - (int16_t)((nowMs / 90 + k * 5) % 24);
        oled.drawPixel(fx, fy, SSD1306_WHITE);
      }
    }

    // 3 Discovery Point Indicators along bottom-right
    for (uint8_t p = 0; p < DIM_POINTS_PER_DIM; p++) {
      int16_t dx = 104 + p * 8;
      if (pMask & (1U << p)) oled.fillCircle(dx, 48, 2, SSD1306_WHITE);
      else                   oled.drawCircle(dx, 48, 2, SSD1306_WHITE);
    }

    // Live interaction banner or footer hint
    oled.fillRect(0, 54, 128, 10, SSD1306_BLACK);
    oled.setCursor(2, 56);
    if (bannerText_ && (int32_t)(bannerUntilMs_ - nowMs) > 0) {
      oled.print(bannerText_);
    } else if (comp) {
      oled.printf("* %s *", d.collectible);
    } else {
      oled.print(F("TAP:Scan HLD:Act G5:B"));
    }
    drawExitBar(oled, ev);
    oled.display();
  }

  static void drawExitBar(Adafruit_SSD1306& oled, const TouchEvents& ev) {
    if (ev.down && ev.heldMs > 520) {
      int16_t w = (int16_t)constrain((long)(ev.heldMs - 520) * 124L / 850L, 0L, 124L);
      oled.fillRect(2, 62, w, 2, SSD1306_WHITE);
    }
  }

  DimensionModule* mod_           = nullptr;
  SoundEngine*     sfx_           = nullptr;
  View             view_          = VIEW_PORTAL;
  uint8_t          sel_           = 0;
  uint8_t          pointCursor_   = 0;
  const char*      bannerText_    = nullptr;
  uint32_t         bannerUntilMs_ = 0;
};

} // namespace DimensionMod
