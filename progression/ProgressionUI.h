#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>
#include "ProgressionTypes.h"
#include "ProgressionModule.h"
#include "../input.h"
#include "../sound.h"

// ============================================================================
// progression/ProgressionUI.h
// 60 FPS Zero-Heap OLED Screens for Achievements & Daily Missions + Toast.
//
// Phase 5 OLED Readability Update:
//   - Keeps the normal, clean, high-readability Achievements screen on OLED
//     (name + unlocked/locked status + simple indicator bar).
//   - Removes the crowded Achievement Mastery / B-S-G-P tier explanation view
//     from the 128x64 OLED while keeping the complete 4-tier Mastery engine,
//     56-tier NVS v5 records, rewards, and WebUI Mastery gallery 100% intact.
//
// Guarantees:
//   - Standard readable TextSize(1), zero crowded text.
//   - ZERO heap allocations inside render().
//   - ZERO Preferences/NVS writes inside render() or updateAndDraw().
// ============================================================================

namespace ProgressionMod {

class ProgressionUI {
public:
  void begin(ProgressionModule* mod, SoundEngine* sfx) {
    mod_ = mod;
    sfx_ = sfx;
  }

  void enterAchievements() { achIdx_ = 0; }
  void enterMissions()     { msnIdx_ = 0; }

  // --- Normal Readable Achievements Screen (returns true to exit to Main Menu) ---
  bool updateAndDrawAchievements(Adafruit_SSD1306& oled, const TouchEvents& ev, uint32_t nowMs) {
    if (!mod_) return true;
    if (ev.exitHold) {
      if (sfx_) sfx_->play(SFX_MENU_BACK);
      return true;
    }
    if (ev.tap) {
      achIdx_ = (achIdx_ + 1) % ACH_COUNT;
      if (sfx_) sfx_->play(SFX_MENU_TICK);
    }
    renderAchievements(oled, ev, nowMs);
    return false;
  }

  // --- Daily Missions Screen (returns true to exit to Main Menu) ---
  bool updateAndDrawMissions(Adafruit_SSD1306& oled, const TouchEvents& ev, uint32_t nowMs) {
    if (!mod_) return true;
    if (ev.exitHold) {
      if (sfx_) sfx_->play(SFX_MENU_BACK);
      return true;
    }
    if (ev.tap) {
      msnIdx_ = (msnIdx_ + 1) % DAILY_MISSION_SLOTS;
      if (sfx_) sfx_->play(SFX_MENU_TICK);
    }
    renderMissions(oled, ev, nowMs);
    return false;
  }

  // Non-blocking celebration toast overlay (drawn ONLY on Home — never interrupts games!)
  void drawToastIfActive(Adafruit_SSD1306& oled, uint32_t nowMs) const {
    if (!mod_ || !mod_->hasActiveToast(nowMs)) return;
    oled.fillRect(0, 44, 128, 20, SSD1306_BLACK);
    oled.drawRoundRect(1, 44, 126, 20, 3, SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(5, 46); oled.print(mod_->toastTitle());
    oled.setCursor(5, 55); oled.print(mod_->toastSub());
  }

  // Animated Main Menu Icons (zero heap)
  static void drawAchievementsIcon(Adafruit_SSD1306& oled, int16_t cx, int16_t cy,
                                   uint8_t unlocked, uint32_t nowMs) {
    int16_t bob = (int16_t)roundf(sinf(nowMs * 0.005f) * 1.5f);
    int16_t y   = cy + bob;
    oled.drawCircle(cx, y - 2, 8, SSD1306_WHITE);
    if (unlocked > 0) oled.fillCircle(cx, y - 2, 4, SSD1306_WHITE);
    else              oled.drawCircle(cx, y - 2, 3, SSD1306_WHITE);
    oled.drawLine(cx - 4, y + 6, cx - 6, y + 12, SSD1306_WHITE);
    oled.drawLine(cx - 1, y + 6, cx - 3, y + 12, SSD1306_WHITE);
    oled.drawLine(cx + 1, y + 6, cx + 3, y + 12, SSD1306_WHITE);
    oled.drawLine(cx + 4, y + 6, cx + 6, y + 12, SSD1306_WHITE);
  }

  static void drawMissionsIcon(Adafruit_SSD1306& oled, int16_t cx, int16_t cy,
                               uint8_t doneCount, uint32_t nowMs) {
    (void)nowMs;
    oled.drawRoundRect(cx - 9, cy - 10, 18, 22, 2, SSD1306_WHITE);
    oled.fillRect(cx - 4, cy - 12, 8, 3, SSD1306_WHITE);
    for (uint8_t r = 0; r < 3; r++) {
      int16_t ry = cy - 4 + r * 5;
      if (r < doneCount) oled.fillRect(cx - 6, ry, 3, 3, SSD1306_WHITE);
      else               oled.drawRect(cx - 6, ry, 3, 3, SSD1306_WHITE);
      oled.drawFastHLine(cx - 1, ry + 1, 7, SSD1306_WHITE);
    }
  }

private:
  // Clean, uncluttered normal OLED Achievements card (no Mastery/tier explanations)
  void renderAchievements(Adafruit_SSD1306& oled, const TouchEvents& ev, uint32_t nowMs) const {
    const AchievementDef& def = ACHIEVEMENT_DEFS[achIdx_];
    bool unlocked = mod_->isUnlocked((AchievementId)achIdx_);
    uint32_t dt   = mod_->unlockDate((AchievementId)achIdx_);

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);

    // Header
    oled.setCursor(2, 1);  oled.print(F("ACHIEVEMENTS"));
    oled.setCursor(96, 1); oled.printf("%u/%u", (unsigned)mod_->unlockedCount(), (unsigned)ACH_COUNT);
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    // Spacious readable card: Status badge + Name + Simple Unlocked/Locked line
    oled.drawRoundRect(2, 14, 124, 30, 3, SSD1306_WHITE);
    if (unlocked) {
      oled.fillRect(6, 18, 15, 9, SSD1306_WHITE);
      oled.setTextColor(SSD1306_BLACK);
      oled.setCursor(8, 19); oled.print(F("OK"));
      oled.setTextColor(SSD1306_WHITE);
    } else {
      oled.drawRect(6, 18, 15, 9, SSD1306_WHITE);
      oled.setCursor(11, 19); oled.print(F("-"));
    }

    oled.setCursor(25, 19);
    oled.print(def.name);

    oled.setCursor(8, 32);
    if (unlocked) {
      if (dt >= 20240101UL) oled.printf("UNLOCKED  %lu", (unsigned long)dt);
      else                  oled.print(F("UNLOCKED"));
    } else {
      oled.print(F("LOCKED"));
    }

    // Simple 14-slot indicator dots (fits cleanly inside 128px)
    for (uint8_t i = 0; i < ACH_COUNT; i++) {
      int16_t x = 9 + i * 8;
      bool u = mod_->isUnlocked((AchievementId)i);
      if (i == achIdx_) {
        oled.drawRect(x - 1, 47, 7, 6, SSD1306_WHITE);
        if (u) oled.fillRect(x + 1, 49, 3, 2, SSD1306_WHITE);
      } else if (u) {
        oled.fillRect(x + 1, 49, 3, 3, SSD1306_WHITE);
      } else {
        oled.drawPixel(x + 2, 50, SSD1306_WHITE);
      }
    }

    oled.setCursor(2, 56);
    oled.printf("%2u/%2u TAP:Next G5:Bk", (unsigned)(achIdx_ + 1), (unsigned)ACH_COUNT);

    drawExitBar(oled, ev);
    oled.display();
    (void)nowMs;
  }

  void renderMissions(Adafruit_SSD1306& oled, const TouchEvents& ev, uint32_t nowMs) const {
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);

    oled.setCursor(2, 1);   oled.print(F("DAILY MISSIONS"));
    oled.setCursor(104, 1); oled.printf("%u/%u", (unsigned)mod_->missionsCompletedCount(), (unsigned)DAILY_MISSION_SLOTS);
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    for (uint8_t i = 0; i < DAILY_MISSION_SLOTS; i++) {
      const ActiveMission& m = mod_->missionSlot(i);
      const MissionDef&    d = ProgressionModule::missionDefFor(m.templateId);
      int16_t y = 13 + i * 14;
      bool sel = (i == msnIdx_);

      if (sel) {
        oled.fillRoundRect(1, y - 1, 126, 13, 2, SSD1306_WHITE);
        oled.setTextColor(SSD1306_BLACK);
      } else {
        oled.setTextColor(SSD1306_WHITE);
      }

      oled.setCursor(4, y);
      oled.print(m.completed ? "[X]" : "[ ]");
      oled.print(' ');
      for (uint8_t k = 0; k < 10 && d.title[k]; k++) oled.print(d.title[k]);

      oled.setCursor(86, y);
      if (m.completed) oled.printf("+%uXP", (unsigned)d.xpReward);
      else             oled.printf("%u/%u+%u", (unsigned)m.progress, (unsigned)d.target, (unsigned)d.xpReward);

      int16_t barW = 118;
      int16_t fill = (d.target > 0) ? (int16_t)((m.progress * barW) / d.target) : 0;
      uint16_t fg  = sel ? SSD1306_BLACK : SSD1306_WHITE;
      oled.drawFastHLine(5, y + 9, fill, fg);
    }

    const ActiveMission& cur = mod_->missionSlot(msnIdx_);
    const MissionDef&    cd  = ProgressionModule::missionDefFor(cur.templateId);
    oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(2, 56);
    oled.print(cd.desc);

    drawExitBar(oled, ev);
    oled.display();
    (void)nowMs;
  }

  static void drawExitBar(Adafruit_SSD1306& oled, const TouchEvents& ev) {
    if (ev.down && ev.heldMs > 520) {
      float p = constrain((float)(ev.heldMs - 520) / (float)(TOUCH_EXIT_HOLD_MS - 520), 0.0f, 1.0f);
      oled.fillRect(0, 0, 128, 3, SSD1306_BLACK);
      oled.fillRect(2, 1, (int16_t)(p * 124.0f), 2, SSD1306_WHITE);
    }
  }

  ProgressionModule* mod_    = nullptr;
  SoundEngine*       sfx_    = nullptr;
  uint8_t            achIdx_ = 0;
  uint8_t            msnIdx_ = 0;
};

} // namespace ProgressionMod
