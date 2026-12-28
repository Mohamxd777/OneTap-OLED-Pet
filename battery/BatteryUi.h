#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>
#include "BatteryTypes.h"
#include "BatteryModule.h"
#include "../input.h"
#include "../sound.h"

// ============================================================================
// battery/BatteryUi.h
// Bar-Based Battery Meter & Expressive Non-Blocking DeskBuddy DJ Animations!
//
// Design Guarantees:
//   - Primary display is a crisp segmented equalizer/VU bar meter (never a
//     plain raw percentage number!).
//   - Expressive, non-blocking animations cohesive with DeskBuddy DJ:
//       * CHARGING          : Chasing equalizer / rising VU power wave across
//                             the bar meter + hyped hands-up DJ DeskBuddy!
//       * FULL              : Peak-glow bar meter with diagonal shimmer + cool
//                             shades DJ head nod!
//       * LOW_WARNING       : Drooping/stuttering EQ segments + frantic
//                             beat-drop heartbeat pulse + urgent DJ bot!
//       * CRITICAL_SHUTDOWN : Turntable power-down fade + sleepy power-save
//                             DJ bot while heavy radios/visualizer pause!
//   - ZERO heap allocations and ZERO delay() inside render().
// ============================================================================

namespace BatteryMod {

class BatteryUi {
public:
  void begin(BatteryModule* mod, SoundEngine* sfx) {
    mod_ = mod;
    sfx_ = sfx;
  }

  // --- 1. Compact Segmented Mini-Bar Widget (18x7 px) for Pet/Menu Headers ---
  static void drawMiniBar(Adafruit_SSD1306& oled, int16_t x, int16_t y,
                          const BatteryTelemetry& tel, uint32_t nowMs) {
    // Battery shell (16x7) + positive terminal nub (2x3)
    oled.fillRect(x - 1, y - 1, 20, 9, SSD1306_BLACK);
    bool flashBorder = (tel.state == BATT_LOW_WARNING && ((nowMs / 240) % 2 == 0)) ||
                       (tel.state == BATT_CRITICAL_SHUTDOWN && ((nowMs / 150) % 2 == 0));
    if (!flashBorder || tel.state != BATT_CRITICAL_SHUTDOWN) {
      oled.drawRect(x, y, 16, 7, SSD1306_WHITE);
      oled.fillRect(x + 16, y + 2, 2, 3, SSD1306_WHITE);
    }

    // 5 crisp segmented bars inside (2px wide + 1px gap = 14px inner width)
    uint8_t baseBars = (tel.segments + 1) / 2; // 0..5
    if (baseBars > 5) baseBars = 5;

    if (tel.state == BATT_CHARGING) {
      // Energetic chasing VU equalizer fill!
      uint8_t wave = (uint8_t)((nowMs / 170) % 6); // 0..5
      for (uint8_t i = 0; i < 5; i++) {
        int16_t bx = x + 2 + i * 3;
        int16_t h  = (i < wave) ? 3 : ((i == wave) ? 2 : 0);
        if (h > 0) oled.fillRect(bx, y + 5 - h, 2, h, SSD1306_WHITE);
      }
    } else if (tel.state == BATT_LOW_WARNING) {
      // Stuttering drooping left segment with urgent beat-drop pulse
      uint8_t stutter = (uint8_t)((nowMs / 130) % 4);
      int16_t h = (stutter == 0) ? 3 : ((stutter == 1) ? 1 : ((stutter == 2) ? 2 : 0));
      if (h > 0) oled.fillRect(x + 2, y + 5 - h, 2, h, SSD1306_WHITE);
    } else if (tel.state == BATT_CRITICAL_SHUTDOWN) {
      // Single frantic blink pixel
      if ((nowMs / 120) % 2 == 0) oled.fillRect(x + 2, y + 4, 2, 1, SSD1306_WHITE);
    } else if (tel.state == BATT_FULL) {
      // Full solid bar with moving sparkle notch
      uint8_t shimmer = (uint8_t)((nowMs / 260) % 7);
      for (uint8_t i = 0; i < 5; i++) {
        int16_t bx = x + 2 + i * 3;
        if (i != shimmer) oled.fillRect(bx, y + 2, 2, 3, SSD1306_WHITE);
        else              oled.drawFastVLine(bx, y + 2, 3, SSD1306_WHITE);
      }
    } else {
      for (uint8_t i = 0; i < baseBars; i++) {
        oled.fillRect(x + 2 + i * 3, y + 2, 2, 3, SSD1306_WHITE);
      }
    }
  }

  // --- 2. Non-Blocking Low-Battery Pulse Pill (for Pet / Lyrics Screens) ---
  static void drawLowOverlayIfNeeded(Adafruit_SSD1306& oled, const BatteryTelemetry& tel, uint32_t nowMs) {
    if (tel.state != BATT_LOW_WARNING) return;
    // Subtle pulsing equalizer alert pill at bottom-left without stalling 60 FPS loop
    if ((nowMs / 360) % 2 == 0) {
      oled.fillRoundRect(1, 53, 52, 10, 2, SSD1306_BLACK);
      oled.drawRoundRect(1, 53, 52, 10, 2, SSD1306_WHITE);
      oled.setTextSize(1);
      oled.setTextColor(SSD1306_WHITE);
      oled.setCursor(5, 55);
      oled.print(F("LOW BATT"));
    }
  }

  // --- 3. Interactive Full-Screen Battery & DJ Equalizer View ---
  // Returns true to exit back to Main Menu
  bool updateAndDraw(Adafruit_SSD1306& oled, const TouchEvents& ev, uint32_t nowMs) {
    if (!mod_) return true;

    if (ev.exitHold) {
      if (sfx_) sfx_->play(SFX_MENU_BACK);
      // If user exits while in simulated CRITICAL_SHUTDOWN, return to live mode cleanly
      if (mod_->isMock() && mod_->state() == BATT_CRITICAL_SHUTDOWN) mod_->clearMock();
      return true;
    }

    if (ev.tap) {
      // Tap cycles interactive DJ animation previews: Charging -> Full -> Low -> Critical -> Normal -> Live
      mod_->cycleDemoState();
      if (sfx_) sfx_->play(SFX_MENU_TICK);
    }

    if (ev.selectHold) {
      // Hold restores live hardware ADC sensing
      mod_->clearMock();
      if (sfx_) sfx_->play(SFX_MENU_SELECT);
    }

    renderScreen(oled, mod_->telemetry(), nowMs, ev);
    return false;
  }

  // Standalone zero-heap full-screen renderer (also usable for Main Screen showcase & CRITICAL_SHUTDOWN!)
  static void renderScreen(Adafruit_SSD1306& oled, const BatteryTelemetry& tel,
                           uint32_t nowMs, const TouchEvents& ev, bool flush = true) {
    float t = nowMs * 0.001f;
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);

    // Header: State badge + source tag (LIVE / USB / DEMO)
    oled.setCursor(2, 1);
    switch (tel.state) {
      case BATT_CHARGING:          oled.print(F("DJ CHARGE BOOST")); break;
      case BATT_FULL:              oled.print(F("POWER MAXED!"));    break;
      case BATT_LOW_WARNING:       oled.print(F("LOW POWER DROP!")); break;
      case BATT_CRITICAL_SHUTDOWN: oled.print(F("POWERING DOWN"));   break;
      default:                     oled.print(F("BATTERY DECK"));    break;
    }
    oled.setCursor(100, 1);
    if (tel.mockActive)        oled.print(F("DEMO"));
    else if (tel.sensorValid)  oled.print(F("LIVE"));
    else                       oled.print(F("USB"));
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    // Left Stage (x = 0..42): Expressive DeskBuddy DJ Character!
    drawDjBatteryCharacter(oled, 21, 34, tel.state, t, nowMs);

    // Right Stage (x = 46..126): Large 10-Segment DJ Equalizer Battery Meter!
    drawSegmentedEqBatteryMeter(oled, 47, 17, tel, t, nowMs);

    // Secondary compact status caption under meter (no raw big % number!)
    oled.setCursor(48, 44);
    if (tel.state == BATT_CHARGING) {
      oled.print(F("VU WAVE CHARGING"));
    } else if (tel.state == BATT_FULL) {
      oled.print(F("DECK READY 100%"));
    } else if (tel.state == BATT_LOW_WARNING) {
      oled.print(F("PLUG CHARGER IN!"));
    } else if (tel.state == BATT_CRITICAL_SHUTDOWN) {
      oled.print(F("RADIOS PAUSED..."));
    } else {
      oled.printf("%.2fV  %u/10 BARS", tel.filteredVolts, tel.segments);
    }

    // Bottom hint bar
    oled.setCursor(2, 56);
    if (tel.state == BATT_CRITICAL_SHUTDOWN && !tel.mockActive) {
      oled.print(F("CONNECT USB POWER"));
    } else {
      oled.print(F("TAP:Demo  HOLD:Live"));
    }

    // Exit progress bar when holding long
    if (ev.down && ev.heldMs > 520) {
      float p = constrain((float)(ev.heldMs - 520) / (float)(TOUCH_EXIT_HOLD_MS - 520), 0.0f, 1.0f);
      oled.fillRect(0, 0, 128, 3, SSD1306_BLACK);
      oled.fillRect(2, 1, (int16_t)(p * 124.0f), 2, SSD1306_WHITE);
    }

    if (flush) oled.display();
  }

  // Animated 24x24 icon for Main Menu Carousel!
  static void drawMainMenuIcon(Adafruit_SSD1306& oled, int16_t cx, int16_t cy,
                               const BatteryTelemetry& tel, uint32_t nowMs) {
    // Stylized battery housing centered at (cx, cy)
    oled.drawRoundRect(cx - 11, cy - 6, 20, 12, 2, SSD1306_WHITE);
    oled.fillRect(cx + 9, cy - 3, 3, 6, SSD1306_WHITE);

    if (tel.state == BATT_CHARGING) {
      uint8_t step = (uint8_t)((nowMs / 160) % 5);
      for (uint8_t i = 0; i < 4; i++) {
        int16_t bx = cx - 9 + i * 4;
        int16_t bh = (i < step) ? 8 : ((i == step) ? 4 : 1);
        oled.fillRect(bx, cy + 4 - bh, 3, bh, SSD1306_WHITE);
      }
    } else if (tel.state == BATT_LOW_WARNING || tel.state == BATT_CRITICAL_SHUTDOWN) {
      int16_t drop = (int16_t)(fabsf(sinf(nowMs * 0.015f)) * 6.0f);
      oled.fillRect(cx - 9, cy + 4 - drop, 3, drop, SSD1306_WHITE);
    } else {
      uint8_t bars = (uint8_t)constrain((tel.segments + 2) / 3, 1, 4);
      for (uint8_t i = 0; i < bars; i++) {
        int16_t eq = 5 + (int16_t)(fabsf(sinf(nowMs * 0.007f + i * 1.1f)) * 3.0f);
        oled.fillRect(cx - 9 + i * 4, cy + 4 - eq, 3, eq, SSD1306_WHITE);
      }
    }
  }

private:
  // Large 10-segment EQ-style battery meter (x=47..125, y=17..40)
  static void drawSegmentedEqBatteryMeter(Adafruit_SSD1306& oled, int16_t x, int16_t y,
                                          const BatteryTelemetry& tel, float t, uint32_t nowMs) {
    const int16_t boxW = 73;
    const int16_t boxH = 22;
    const int16_t maxBarH = 16;

    // Slight beat-drop shake when LOW_WARNING!
    int16_t shakeX = 0, shakeY = 0;
    if (tel.state == BATT_LOW_WARNING) {
      float pulse = powf(0.5f + 0.5f * sinf(t * 14.0f), 4.0f);
      if (pulse > 0.65f) { shakeX = ((nowMs / 45) % 2) ? 1 : -1; shakeY = 1; }
    }

    int16_t bx = x + shakeX;
    int16_t by = y + shakeY;

    // Outer battery body + terminal cap
    bool hideShell = (tel.state == BATT_CRITICAL_SHUTDOWN && ((nowMs / 180) % 2 == 1));
    if (!hideShell) {
      oled.drawRoundRect(bx, by, boxW, boxH, 3, SSD1306_WHITE);
      oled.fillRect(bx + boxW, by + 6, 4, 10, SSD1306_WHITE);
    }

    // 10 segmented EQ bars (5px wide + 2px gap = 68px inside 73px shell)
    for (uint8_t i = 0; i < 10; i++) {
      int16_t sx = bx + 3 + i * 7;
      int16_t barH = 0;

      if (tel.state == BATT_CHARGING) {
        // Energetic chasing VU wave sweeping left-to-right + bouncing EQ crests!
        float wavePos = fmodf(t * 7.5f, 13.0f);
        float dist    = fabsf((float)i - wavePos);
        bool  baseLit = (i < tel.segments);
        float boost   = (dist < 2.2f) ? (1.0f - dist / 2.2f) : 0.0f;
        float eqDance = 0.55f + 0.45f * fabsf(sinf(t * 9.0f - i * 0.65f));

        if (baseLit) {
          barH = (int16_t)roundf(maxBarH * constrain(0.62f + 0.38f * eqDance, 0.35f, 1.0f));
        } else if (boost > 0.05f) {
          barH = (int16_t)roundf(maxBarH * boost);
        }
        // Tiny rising energy spark above the wave crest
        if (dist < 0.7f && by > 12) {
          oled.drawPixel(sx + 2, by - 2 - (int16_t)(boost * 2.0f), SSD1306_WHITE);
        }
      } else if (tel.state == BATT_FULL) {
        // Solid peak EQ bars with subtle shimmering sweep
        uint8_t shimmer = (uint8_t)((nowMs / 140) % 14);
        barH = (i == shimmer) ? (maxBarH - 3) : maxBarH;
      } else if (tel.state == BATT_LOW_WARNING) {
        // Urgent drooping/stuttering EQ segments + frantic beat-drop pulse!
        uint8_t activeSegs = max<uint8_t>(1, min<uint8_t>(2, tel.segments));
        if (i < activeSegs) {
          float beat = powf(0.5f + 0.5f * sinf(t * 13.5f + i * 0.9f), 2.5f);
          bool glitchDrop = (((nowMs / 95) + i * 3) % 7 == 0);
          barH = glitchDrop ? 3 : (int16_t)roundf(4.0f + beat * 11.0f);
        } else if (i == activeSegs && ((nowMs / 210) % 3 == 0)) {
          // Ghost stutter bar trying to stay alive!
          barH = 2;
        }
      } else if (tel.state == BATT_CRITICAL_SHUTDOWN) {
        // Dying power-down flicker on leftmost bar only
        if (i == 0) {
          uint8_t flick = (uint8_t)((nowMs / 110) % 4);
          barH = (flick == 0) ? 6 : ((flick == 1) ? 2 : 0);
        }
      } else {
        // NORMAL: Smooth breathing EQ-styled segmented bar meter
        if (i < tel.segments) {
          float breath = 0.84f + 0.16f * sinf(t * 3.8f + i * 0.5f);
          barH = (int16_t)roundf(maxBarH * breath);
        }
      }

      if (barH > 0) {
        int16_t topY = by + boxH - 3 - barH;
        // Draw segmented horizontal slice look (4px blocks with 1px gap for classic VU meter feel!)
        for (int16_t py = by + boxH - 4; py >= topY; py--) {
          if (((by + boxH - 4 - py) % 4) != 3) {
            oled.drawFastHLine(sx, py, 5, SSD1306_WHITE);
          }
        }
      } else if (tel.state != BATT_CRITICAL_SHUTDOWN) {
        // Subtle floor tick for unlit segments
        oled.drawFastHLine(sx + 1, by + boxH - 4, 3, SSD1306_WHITE);
      }
    }
  }

  // Expressive DeskBuddy DJ Character synced with battery state!
  static void drawDjBatteryCharacter(Adafruit_SSD1306& oled, int16_t cx, int16_t cy,
                                     BatteryState st, float t, uint32_t nowMs) {
    int16_t bobY  = 0;
    int16_t swayX = 0;

    if (st == BATT_CHARGING) {
      bobY = -(int16_t)roundf(fabsf(sinf(t * 9.0f)) * 3.5f);
    } else if (st == BATT_FULL) {
      bobY  = -(int16_t)roundf(fabsf(sinf(t * 4.5f)) * 2.0f);
      swayX = (int16_t)roundf(sinf(t * 3.5f) * 1.5f);
    } else if (st == BATT_LOW_WARNING) {
      // Frantic jittery shiver + droop
      swayX = ((nowMs / 75) % 2 == 0) ? -1 : 1;
      bobY  = 2 + (int16_t)roundf(sinf(t * 14.0f) * 1.0f);
    } else if (st == BATT_CRITICAL_SHUTDOWN) {
      // Slow sleepy droop down onto turntable
      bobY = 5 + (int16_t)roundf(sinf(t * 1.8f) * 1.0f);
    } else {
      bobY = -(int16_t)roundf(fabsf(sinf(t * 5.0f)) * 1.8f);
    }

    int16_t hx = cx + swayX;
    int16_t hy = cy - 3 + bobY;

    // Over-ear DJ Headphones
    oled.drawCircle(hx, hy, 11, SSD1306_WHITE);
    oled.drawCircle(hx, hy, 10, SSD1306_WHITE);
    oled.fillRect(hx - 12, hy + 1, 25, 13, SSD1306_BLACK);
    oled.fillRoundRect(hx - 13, hy - 3, 4, 8, 1, SSD1306_WHITE);
    oled.fillRoundRect(hx + 10, hy - 3, 4, 8, 1, SSD1306_WHITE);

    // DeskBuddy Face Screen
    oled.fillRoundRect(hx - 9, hy - 5, 19, 13, 3, SSD1306_BLACK);
    oled.drawRoundRect(hx - 9, hy - 5, 19, 13, 3, SSD1306_WHITE);

    // State-specific expressive eyes & mouth
    bool blink = ((nowMs % 3200) < 120);
    if (st == BATT_CHARGING) {
      // Hyped ^ ^ ecstatic eyes + big smile + pumping hands + lightning spark!
      oled.drawLine(hx - 6, hy + 1, hx - 4, hy - 2, SSD1306_WHITE);
      oled.drawLine(hx - 4, hy - 2, hx - 2, hy + 1, SSD1306_WHITE);
      oled.drawLine(hx + 2, hy + 1, hx + 4, hy - 2, SSD1306_WHITE);
      oled.drawLine(hx + 4, hy - 2, hx + 6, hy + 1, SSD1306_WHITE);
      oled.drawFastHLine(hx - 2, hy + 4, 5, SSD1306_WHITE);
      // Pumping DJ arms up!
      int16_t pump = (int16_t)roundf(fabsf(sinf(t * 9.0f)) * 4.0f);
      oled.drawLine(hx - 9, hy + 6, hx - 15, hy - 2 - pump, SSD1306_WHITE);
      oled.drawLine(hx + 9, hy + 6, hx + 15, hy - 2 - pump, SSD1306_WHITE);
      // Animated tiny charge bolt above headphones
      if ((nowMs / 180) % 2 == 0 && hy - 15 > 10) {
        oled.drawLine(hx + 1, hy - 16, hx - 2, hy - 13, SSD1306_WHITE);
        oled.drawLine(hx - 2, hy - 13, hx + 2, hy - 13, SSD1306_WHITE);
        oled.drawLine(hx + 2, hy - 13, hx - 1, hy - 10, SSD1306_WHITE);
      }
    } else if (st == BATT_FULL) {
      // Cool DJ shades + confident grin
      oled.fillRect(hx - 7, hy - 2, 6, 4, SSD1306_WHITE);
      oled.fillRect(hx + 2, hy - 2, 6, 4, SSD1306_WHITE);
      oled.drawFastHLine(hx - 1, hy - 1, 3, SSD1306_WHITE);
      oled.drawFastHLine(hx - 2, hy + 4, 5, SSD1306_WHITE);
      // DJ wave hands
      int16_t w = (int16_t)roundf(sinf(t * 7.0f) * 3.0f);
      oled.drawLine(hx - 9, hy + 6, hx - 14, hy + 3 + w, SSD1306_WHITE);
      oled.drawLine(hx + 9, hy + 6, hx + 14, hy + 3 - w, SSD1306_WHITE);
    } else if (st == BATT_LOW_WARNING) {
      // Urgent dizzy/worried O_o eyes + wavy mouth + sweat drop!
      oled.drawCircle(hx - 4, hy, 2, SSD1306_WHITE);
      oled.fillCircle(hx + 4, hy, 2, SSD1306_WHITE);
      oled.drawPixel(hx + 4, hy, SSD1306_BLACK);
      oled.drawPixel(hx - 2, hy + 5, SSD1306_WHITE);
      oled.drawPixel(hx - 1, hy + 4, SSD1306_WHITE);
      oled.drawPixel(hx,     hy + 5, SSD1306_WHITE);
      oled.drawPixel(hx + 1, hy + 4, SSD1306_WHITE);
      oled.drawPixel(hx + 2, hy + 5, SSD1306_WHITE);
      // Falling animated sweat drop
      int16_t sy = (int16_t)((nowMs / 90) % 6);
      oled.fillRect(hx + 12, hy - 6 + sy, 2, 3, SSD1306_WHITE);
    } else if (st == BATT_CRITICAL_SHUTDOWN) {
      // Power-save X_X / -_- eyes + floating "z"
      oled.drawFastHLine(hx - 6, hy, 4, SSD1306_WHITE);
      oled.drawFastHLine(hx + 3, hy, 4, SSD1306_WHITE);
      oled.drawCircle(hx, hy + 4, 1, SSD1306_WHITE);
      if ((nowMs / 450) % 2 == 0) {
        oled.setCursor(hx + 11, hy - 10);
        oled.print('z');
      }
    } else {
      // NORMAL: Classic cute mini DeskBuddy eyes + smile
      if (blink) {
        oled.drawFastHLine(hx - 6, hy, 4, SSD1306_WHITE);
        oled.drawFastHLine(hx + 3, hy, 4, SSD1306_WHITE);
      } else {
        oled.fillCircle(hx - 4, hy, 2, SSD1306_WHITE);
        oled.drawPixel(hx - 5, hy - 1, SSD1306_BLACK);
        oled.fillCircle(hx + 4, hy, 2, SSD1306_WHITE);
        oled.drawPixel(hx + 3, hy - 1, SSD1306_BLACK);
      }
      oled.drawFastHLine(hx - 2, hy + 4, 5, SSD1306_WHITE);
    }

    // Mini DJ Deck pedestal underneath
    oled.fillRect(cx - 12, cy + 12, 25, 5, SSD1306_WHITE);
    oled.drawFastHLine(cx - 10, cy + 13, 6, SSD1306_BLACK);
    oled.drawFastHLine(cx + 5,  cy + 13, 6, SSD1306_BLACK);
  }

  BatteryModule* mod_ = nullptr;
  SoundEngine*   sfx_ = nullptr;
};

} // namespace BatteryMod
