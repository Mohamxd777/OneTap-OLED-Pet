#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>
#include "LegacyTypes.h"
#include "LegacyModule.h"
#include "../animals/AnimalSprites.h"
#include "../input.h"
#include "../sound.h"

// ============================================================================
// legacy/LegacyUI.h
// Clean, High-Readability 128x64 OLED Interface for Living Legacy + Resonance:
//   - View 0 (HUB)   : Choose Bond / Museum / Story (shows Bond Lv + Resonance)
//   - View 1 (BOND)  : Bond Level + Resonance Rank (when Legendary+) + Synergy
//   - View 2 (MUSEUM): Browse 18 exhibits w/ crisp pixel icons, rarity & status
//   - View 3 (STORY) : Browse 5 connected Living World Story Chapters
//
// Zero heap allocations; zero NVS writes; standard readable TextSize(1).
// ============================================================================

namespace LegacyMod {

class LegacyUI {
public:
  enum View : uint8_t { VIEW_HUB = 0, VIEW_BOND, VIEW_MUSEUM, VIEW_STORY };

  void begin(LegacyModule* mod, SoundEngine* sfx) {
    mod_ = mod;
    sfx_ = sfx;
  }

  void enter(View v = VIEW_HUB) {
    view_     = v;
    hubSel_   = 0;
    exhIdx_   = 0;
    storyIdx_ = 0;
  }

  // Returns true to exit back to Main Menu
  bool updateAndDraw(Adafruit_SSD1306& oled, const TouchEvents& ev, const ButtonEvents& btn, uint32_t nowMs) {
    if (!mod_) return true;

    if (btn.shortPress || ev.exitHold) {
      if (sfx_) sfx_->play(SFX_MENU_BACK);
      if (view_ != VIEW_HUB) { view_ = VIEW_HUB; return false; }
      return true;
    }

    if (view_ == VIEW_HUB) {
      if (ev.tap) { hubSel_ = (hubSel_ + 1) % 3; if (sfx_) sfx_->play(SFX_MENU_TICK); }
      if (ev.selectHold) {
        if (sfx_) sfx_->play(SFX_MENU_SELECT);
        view_ = (hubSel_ == 0) ? VIEW_BOND : ((hubSel_ == 1) ? VIEW_MUSEUM : VIEW_STORY);
      }
      renderHub(oled, ev);
    } else if (view_ == VIEW_BOND) {
      if (ev.tap) { view_ = VIEW_MUSEUM; if (sfx_) sfx_->play(SFX_MENU_TICK); }
      renderBond(oled, ev, nowMs);
    } else if (view_ == VIEW_MUSEUM) {
      if (ev.tap) { exhIdx_ = (exhIdx_ + 1) % EXH_COUNT; if (sfx_) sfx_->play(SFX_MENU_TICK); }
      renderMuseum(oled, ev, nowMs);
    } else {
      if (ev.tap) { storyIdx_ = (storyIdx_ + 1) % STORY_CHAPTER_COUNT; if (sfx_) sfx_->play(SFX_MENU_TICK); }
      renderStory(oled, ev, nowMs);
    }
    return false;
  }

  static void drawMainMenuIcon(Adafruit_SSD1306& oled, int16_t cx, int16_t cy,
                               uint8_t exhibits, uint32_t nowMs) {
    int16_t bob = (int16_t)roundf(sinf(nowMs * 0.004f) * 1.5f);
    oled.drawFastHLine(cx - 10, cy + 9, 21, SSD1306_WHITE);
    oled.drawFastHLine(cx - 8, cy + 6, 17, SSD1306_WHITE);
    oled.drawRect(cx - 6, cy + 6, 13, 3, SSD1306_WHITE);
    int16_t y = cy - 3 + bob;
    oled.drawCircle(cx, y, 6, SSD1306_WHITE);
    if (exhibits > 0) oled.fillCircle(cx, y, 3, SSD1306_WHITE);
    if (((nowMs / 260) & 1) == 0) {
      oled.drawPixel(cx - 10, y - 5, SSD1306_WHITE);
      oled.drawPixel(cx + 10, y - 5, SSD1306_WHITE);
    }
  }

private:
  void renderHub(Adafruit_SSD1306& oled, const TouchEvents& ev) const {
    LegacySnapshot s = mod_->snapshot();
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(2, 1); oled.print(F("LIVING LEGACY"));
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    const char* labels[3] = { "Bond & Resonance", "Museum Gallery", "Story Chapters" };
    char right[3][10];
    if (s.resonanceRank > RES_NONE) snprintf(right[0], sizeof(right[0]), "%s", resonanceShort(s.resonanceRank));
    else                            snprintf(right[0], sizeof(right[0]), "Lv%u", (unsigned)(s.bondLevel + 1));
    snprintf(right[1], sizeof(right[1]), "%u/%u", (unsigned)s.exhibitsUnlocked, (unsigned)EXH_COUNT);
    snprintf(right[2], sizeof(right[2]), "%u/%u", (unsigned)s.storiesUnlocked, (unsigned)STORY_CHAPTER_COUNT);

    for (uint8_t i = 0; i < 3; i++) {
      int16_t y = 14 + i * 13;
      bool sel = (i == hubSel_);
      if (sel) {
        oled.fillRoundRect(2, y - 1, 124, 11, 2, SSD1306_WHITE);
        oled.setTextColor(SSD1306_BLACK);
      } else {
        oled.setTextColor(SSD1306_WHITE);
      }
      oled.setCursor(5, y + 1);  oled.print(labels[i]);
      oled.setCursor(98, y + 1); oled.print(right[i]);
    }
    oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(2, 56); oled.print(F("TAP:Nxt HLD:Open G5:Bk"));
    drawExitBar(oled, ev);
    oled.display();
  }

  void renderBond(Adafruit_SSD1306& oled, const TouchEvents& ev, uint32_t nowMs) const {
    LegacySnapshot s = mod_->snapshot();
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(2, 1);
    if (s.bondLevel >= BOND_LEGENDARY) {
      oled.print(F("BOND RESONANCE"));
      oled.setCursor(108, 1); oled.print(resonanceShort(s.resonanceRank));
    } else {
      oled.print(F("DESKBUDDY BOND"));
      oled.setCursor(96, 1); oled.printf("Lv%u/5", (unsigned)(s.bondLevel + 1));
    }
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    // Beating heart icon + Resonance ring when Legendary+
    int16_t r = ((nowMs / 360) & 1) ? 4 : 3;
    oled.fillCircle(10, 20, r, SSD1306_WHITE);
    oled.fillCircle(15, 20, r, SSD1306_WHITE);
    oled.fillTriangle(6, 21, 19, 21, 12, 28, SSD1306_WHITE);
    if (s.resonanceRank >= RES_CONNECTED && ((nowMs / 450) & 1) == 0) {
      oled.drawPixel(3, 15, SSD1306_WHITE);
      oled.drawPixel(21, 15, SSD1306_WHITE);
    }

    if (s.bondLevel >= BOND_LEGENDARY) {
      oled.setCursor(24, 15); oled.print(resonanceName(s.resonanceRank));
      oled.setCursor(24, 25); oled.printf("Src:%u/16 Syn:%u/4", (unsigned)s.resSources, (unsigned)s.synergyCount);

      oled.drawRect(4, 36, 120, 7, SSD1306_WHITE);
      int16_t fw = (int16_t)((116UL * (uint32_t)s.resSources) / (uint32_t)RES_SOURCE_COUNT);
      if (fw > 0) oled.fillRect(6, 38, fw, 3, SSD1306_WHITE);

      oled.setCursor(4, 46); oled.printf("Pts:%u (Legendary)", (unsigned)s.bondPoints);
    } else {
      oled.setCursor(24, 16); oled.print(bondLevelName(s.bondLevel));
      oled.setCursor(24, 26); oled.printf("%u / %u pts", (unsigned)s.bondPoints, (unsigned)s.nextBondPoints);

      oled.drawRect(4, 36, 120, 7, SSD1306_WHITE);
      int16_t fw = (int16_t)((116UL * (uint32_t)s.bondPct) / 100UL);
      if (fw > 0) oled.fillRect(6, 38, fw, 3, SSD1306_WHITE);

      oled.setCursor(4, 46); oled.print(BOND_LEVELS[(uint8_t)s.bondLevel].perk);
    }

    oled.setCursor(2, 56); oled.print(F("TAP:Museum   G5:Back"));
    drawExitBar(oled, ev);
    oled.display();
  }

  void renderMuseum(Adafruit_SSD1306& oled, const TouchEvents& ev, uint32_t nowMs) const {
    const ExhibitDef& d = MUSEUM_EXHIBITS[exhIdx_];
    bool unl = mod_->isExhibitUnlocked(d.id);

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(2, 1);  oled.print(F("MUSEUM"));
    oled.setCursor(92, 1); oled.printf("%2u/%2u", (unsigned)mod_->exhibitsUnlockedCount(), (unsigned)EXH_COUNT);
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    oled.drawRoundRect(3, 15, 26, 26, 3, SSD1306_WHITE);
    if (unl) {
      drawExhibitIcon(oled, d.id, 16, 28, nowMs);
    } else {
      oled.setCursor(13, 24); oled.print(F("?"));
    }

    oled.setCursor(33, 15); oled.print(d.name);
    oled.drawRect(33, 25, 30, 9, SSD1306_WHITE);
    oled.setCursor(36, 26); oled.print(rarityShort(d.rarity));
    oled.setCursor(68, 26); oled.print(unl ? F("OWNED") : F("LOCKED"));
    oled.setCursor(33, 37); oled.print(d.shortHint);

    if (unl && d.rarity >= RAR_EPIC && ((nowMs / 250) & 1) == 0) {
      oled.drawPixel(122, 16, SSD1306_WHITE);
      oled.drawPixel(121, 17, SSD1306_WHITE);
      oled.drawPixel(123, 17, SSD1306_WHITE);
      oled.drawPixel(122, 18, SSD1306_WHITE);
    }

    oled.setCursor(2, 56);
    oled.printf("%2u/%2u TAP:Next G5:Bk", (unsigned)(exhIdx_ + 1), (unsigned)EXH_COUNT);
    drawExitBar(oled, ev);
    oled.display();
  }

  void renderStory(Adafruit_SSD1306& oled, const TouchEvents& ev, uint32_t nowMs) const {
    const StoryChapterDef& c = STORY_CHAPTERS[storyIdx_];
    bool unl = mod_->isStoryUnlocked(storyIdx_);

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(2, 1);  oled.printf("STORY CH.%u", (unsigned)(storyIdx_ + 1));
    oled.setCursor(98, 1); oled.printf("%u/%u", (unsigned)mod_->storiesUnlockedCount(), (unsigned)STORY_CHAPTER_COUNT);
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    oled.drawRoundRect(2, 13, 124, 39, 3, SSD1306_WHITE);
    oled.setCursor(6, 16); oled.print(c.title);

    if (unl) {
      oled.setCursor(6, 26); oled.print(c.oledLine1);
      oled.setCursor(6, 35); oled.print(c.oledLine2);
      oled.setCursor(6, 43); oled.printf("+%s", c.worldEffect);
    } else {
      oled.setCursor(6, 28); oled.print(F("LOCKED CHAPTER"));
      oled.setCursor(6, 39); oled.printf("Area:%s", c.areaName);
    }

    oled.setCursor(2, 56);
    oled.printf("%u/%u  TAP:Next G5:Bk", (unsigned)(storyIdx_ + 1), (unsigned)STORY_CHAPTER_COUNT);
    drawExitBar(oled, ev);
    oled.display();
    (void)nowMs;
  }

  static void drawExhibitIcon(Adafruit_SSD1306& oled, ExhibitId id, int16_t cx, int16_t cy, uint32_t nowMs) {
    bool f = ((nowMs / 350) & 1) == 0;
    switch (id) {
      case EXH_BRONZE_CREST:
      case EXH_SILVER_MEDAL:
      case EXH_GOLD_CHALICE:
      case EXH_CHAMPION_CUP:
        oled.drawLine(cx - 5, cy - 6, cx + 5, cy - 6, SSD1306_WHITE);
        oled.drawLine(cx - 5, cy - 6, cx - 3, cy + 1, SSD1306_WHITE);
        oled.drawLine(cx + 5, cy - 6, cx + 3, cy + 1, SSD1306_WHITE);
        oled.drawFastHLine(cx - 3, cy + 1, 7, SSD1306_WHITE);
        oled.drawFastVLine(cx, cy + 2, 4, SSD1306_WHITE);
        oled.drawFastHLine(cx - 4, cy + 6, 9, SSD1306_WHITE);
        break;
      case EXH_PLATINUM_RELIC:
      case EXH_EVOLUTION_PRISM:
      case EXH_RESONANCE_CRYSTAL:
        oled.drawTriangle(cx, cy - 7, cx - 6, cy + 1, cx + 6, cy + 1, SSD1306_WHITE);
        oled.drawTriangle(cx, cy + 7, cx - 6, cy - 1, cx + 6, cy - 1, SSD1306_WHITE);
        if (id == EXH_RESONANCE_CRYSTAL && f) oled.fillCircle(cx, cy, 2, SSD1306_WHITE);
        break;
      case EXH_ASCENSION_CORE:
        oled.drawCircle(cx, cy, 7, SSD1306_WHITE);
        oled.drawCircle(cx, cy, 4, SSD1306_WHITE);
        if (f) oled.fillCircle(cx, cy, 2, SSD1306_WHITE);
        break;
      case EXH_PATH_CREST:
        oled.drawFastHLine(cx - 7, cy, 15, SSD1306_WHITE);
        oled.drawFastVLine(cx, cy - 7, 15, SSD1306_WHITE);
        oled.drawCircle(cx, cy, 4, SSD1306_WHITE);
        break;
      case EXH_ETERNAL_RELIC:
        oled.fillTriangle(cx - 6, cy + 2, cx - 4, cy - 5, cx - 1, cy + 2, SSD1306_WHITE);
        oled.fillTriangle(cx - 2, cy + 2, cx, cy - 7, cx + 2, cy + 2, SSD1306_WHITE);
        oled.fillTriangle(cx + 1, cy + 2, cx + 4, cy - 5, cx + 6, cy + 2, SSD1306_WHITE);
        oled.drawFastHLine(cx - 6, cy + 4, 13, SSD1306_WHITE);
        oled.drawPixel(cx, cy + 6, SSD1306_WHITE);
        break;
      case EXH_COZY_SCARF:
        AnimalMod::drawSpriteP(oled, cx - 6, cy - 7, f ? AnimalMod::SPR_PENGUIN_WAVE : AnimalMod::SPR_PENGUIN_WALK_A, 12, 14, false);
        break;
      case EXH_GLACIER_HEART:
        AnimalMod::drawSpriteP(oled, cx - 2, cy - 2, AnimalMod::SPR_SNOWFLAKE, 5, 5, false);
        oled.drawCircle(cx, cy, 7, SSD1306_WHITE);
        break;
      case EXH_BASS_CROWN:
        oled.fillTriangle(cx - 6, cy + 3, cx - 4, cy - 4, cx - 1, cy + 3, SSD1306_WHITE);
        oled.fillTriangle(cx - 2, cy + 3, cx, cy - 6, cx + 2, cy + 3, SSD1306_WHITE);
        oled.fillTriangle(cx + 1, cy + 3, cx + 4, cy - 4, cx + 6, cy + 3, SSD1306_WHITE);
        oled.fillRect(cx - 6, cy + 3, 13, 3, SSD1306_WHITE);
        break;
      case EXH_COMPANION_LOCKET:
        oled.fillCircle(cx - 3, cy - 2, 3, SSD1306_WHITE);
        oled.fillCircle(cx + 3, cy - 2, 3, SSD1306_WHITE);
        oled.fillTriangle(cx - 6, cy - 1, cx + 6, cy - 1, cx, cy + 6, SSD1306_WHITE);
        break;
      default:
        oled.drawRoundRect(cx - 6, cy - 6, 13, 13, 2, SSD1306_WHITE);
        if (f) oled.fillCircle(cx, cy, 2, SSD1306_WHITE);
        else   oled.drawCircle(cx, cy, 3, SSD1306_WHITE);
        break;
    }
  }

  static void drawExitBar(Adafruit_SSD1306& oled, const TouchEvents& ev) {
    if (ev.down && ev.heldMs > 520) {
      float p = constrain((float)(ev.heldMs - 520) / (float)(TOUCH_EXIT_HOLD_MS - 520), 0.0f, 1.0f);
      oled.fillRect(0, 0, 128, 3, SSD1306_BLACK);
      oled.fillRect(2, 1, (int16_t)(p * 124.0f), 2, SSD1306_WHITE);
    }
  }

  LegacyModule* mod_      = nullptr;
  SoundEngine*  sfx_      = nullptr;
  View          view_     = VIEW_HUB;
  uint8_t       hubSel_   = 0;
  uint8_t       exhIdx_   = 0;
  uint8_t       storyIdx_ = 0;
};

} // namespace LegacyMod
