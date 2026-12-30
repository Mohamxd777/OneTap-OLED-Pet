#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>
#include "TimelineTypes.h"
#include "TimelineModule.h"
#include "../input.h"
#include "../sound.h"

// ============================================================================
// timeline/TimelineUI.h
// Compact, High-Readability 128x64 OLED Interface for Memory Timeline &
// Digital Postcards (100% offline Device-First on GPIO4 + GPIO5!).
//
// Views:
//   - VIEW_HUB       : Choose Memory Timeline (chronological/filtered) or
//                      Digital Postcards (collectible visual souvenirs)
//   - VIEW_TIMELINE  : Browse memories chronologically; Hold G4 cycles filter
//                      (All / First-Time / Rare+ / Permanent / Categories)
//   - VIEW_POSTCARDS : Browse 12 collectible visual Postcard souvenirs with
//                      procedural postal stamp frame, motif icon & unlock date
//
// Zero heap allocations; zero NVS writes; standard readable TextSize(1).
// ============================================================================

namespace TimelineMod {

class TimelineUI {
public:
  enum View : uint8_t { VIEW_HUB = 0, VIEW_TIMELINE, VIEW_POSTCARDS };

  void begin(TimelineModule* mod, SoundEngine* sfx) {
    mod_ = mod;
    sfx_ = sfx;
  }

  void enter(View v = VIEW_HUB) {
    view_     = v;
    hubSel_   = 0;
    memPos_   = 0;
    cardIdx_  = 0;
    filter_   = FILTER_ALL;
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
      if (ev.tap) { hubSel_ = (hubSel_ + 1) % 2; if (sfx_) sfx_->play(SFX_MENU_TICK); }
      if (ev.selectHold) {
        if (sfx_) sfx_->play(SFX_MENU_SELECT);
        view_ = (hubSel_ == 0) ? VIEW_TIMELINE : VIEW_POSTCARDS;
        memPos_ = 0;
      }
      renderHub(oled, ev);
    } else if (view_ == VIEW_TIMELINE) {
      uint8_t idxBuf[TIMELINE_CAPACITY];
      uint8_t matchCnt = mod_->queryFiltered(filter_, idxBuf, TIMELINE_CAPACITY, true);
      if (ev.tap && matchCnt > 0) {
        memPos_ = (uint8_t)((memPos_ + 1U) % matchCnt);
        if (sfx_) sfx_->play(SFX_MENU_TICK);
      }
      if (ev.selectHold) {
        filter_ = (MemoryFilter)(((uint8_t)filter_ + 1U) % (uint8_t)FILTER_COUNT);
        memPos_ = 0;
        if (sfx_) sfx_->play(SFX_MENU_SELECT);
        matchCnt = mod_->queryFiltered(filter_, idxBuf, TIMELINE_CAPACITY, true);
      }
      if (memPos_ >= matchCnt) memPos_ = 0;
      renderTimeline(oled, ev, idxBuf, matchCnt);
    } else {
      if (ev.tap) {
        cardIdx_ = (uint8_t)((cardIdx_ + 1U) % POSTCARD_COUNT);
        if (sfx_) sfx_->play(SFX_MENU_TICK);
      }
      renderPostcard(oled, ev, nowMs);
    }
    return false;
  }

  static void drawMainMenuIcon(Adafruit_SSD1306& oled, int16_t cx, int16_t cy,
                               uint8_t postcards, uint32_t nowMs) {
    int16_t bob = (int16_t)roundf(sinf(nowMs * 0.0045f) * 1.5f);
    // Stylized postcard envelope + stamp + sparkle
    oled.drawRoundRect(cx - 12, cy - 8 + bob, 24, 16, 2, SSD1306_WHITE);
    oled.drawRect(cx + 4, cy - 5 + bob, 5, 5, SSD1306_WHITE);
    oled.drawFastHLine(cx - 9, cy - 3 + bob, 10, SSD1306_WHITE);
    oled.drawFastHLine(cx - 9, cy + 1 + bob, 12, SSD1306_WHITE);
    oled.drawFastHLine(cx - 9, cy + 4 + bob, 8, SSD1306_WHITE);
    if (postcards > 0 && ((nowMs / 280) & 1) == 0) {
      oled.drawPixel(cx - 13, cy - 10 + bob, SSD1306_WHITE);
      oled.drawPixel(cx + 12, cy - 10 + bob, SSD1306_WHITE);
    }
  }

private:
  static void drawMotif(Adafruit_SSD1306& oled, MemoryVisualId vis, int16_t cx, int16_t cy, uint32_t nowMs) {
    switch (vis) {
      case MVIS_SWORD:
        oled.drawLine(cx - 5, cy + 5, cx + 5, cy - 5, SSD1306_WHITE);
        oled.drawLine(cx - 3, cy + 1, cx + 1, cy + 5, SSD1306_WHITE);
        break;
      case MVIS_CROWN:
        oled.drawFastHLine(cx - 6, cy + 4, 13, SSD1306_WHITE);
        oled.drawLine(cx - 6, cy + 4, cx - 6, cy - 2, SSD1306_WHITE);
        oled.drawLine(cx - 6, cy - 2, cx - 2, cy + 1, SSD1306_WHITE);
        oled.drawLine(cx - 2, cy + 1, cx,     cy - 4, SSD1306_WHITE);
        oled.drawLine(cx,     cy - 4, cx + 2, cy + 1, SSD1306_WHITE);
        oled.drawLine(cx + 2, cy + 1, cx + 6, cy - 2, SSD1306_WHITE);
        oled.drawLine(cx + 6, cy - 2, cx + 6, cy + 4, SSD1306_WHITE);
        break;
      case MVIS_GLOBE:
        oled.drawCircle(cx, cy, 6, SSD1306_WHITE);
        oled.drawFastHLine(cx - 6, cy, 13, SSD1306_WHITE);
        oled.drawFastVLine(cx, cy - 6, 13, SSD1306_WHITE);
        break;
      case MVIS_HEART:
        oled.fillCircle(cx - 3, cy - 2, 3, SSD1306_WHITE);
        oled.fillCircle(cx + 3, cy - 2, 3, SSD1306_WHITE);
        oled.fillTriangle(cx - 6, cy - 1, cx + 6, cy - 1, cx, cy + 6, SSD1306_WHITE);
        break;
      case MVIS_SNOW:
        oled.drawFastHLine(cx - 6, cy, 13, SSD1306_WHITE);
        oled.drawFastVLine(cx, cy - 6, 13, SSD1306_WHITE);
        oled.drawLine(cx - 4, cy - 4, cx + 4, cy + 4, SSD1306_WHITE);
        oled.drawLine(cx + 4, cy - 4, cx - 4, cy + 4, SSD1306_WHITE);
        break;
      case MVIS_PORTAL:
        oled.drawCircle(cx, cy, 6, SSD1306_WHITE);
        oled.drawCircle(cx, cy, ((nowMs / 250) & 1) ? 3 : 2, SSD1306_WHITE);
        break;
      case MVIS_TROPHY:
        oled.drawRect(cx - 4, cy - 5, 9, 6, SSD1306_WHITE);
        oled.drawFastVLine(cx, cy + 1, 4, SSD1306_WHITE);
        oled.drawFastHLine(cx - 4, cy + 5, 9, SSD1306_WHITE);
        break;
      default: // MVIS_SPARK / STAR / FLAME / BOOK / GHOST
        oled.drawFastHLine(cx - 6, cy, 13, SSD1306_WHITE);
        oled.drawFastVLine(cx, cy - 6, 13, SSD1306_WHITE);
        oled.fillCircle(cx, cy, 2, SSD1306_WHITE);
        break;
    }
  }

  static void printDayKey(Adafruit_SSD1306& oled, uint32_t dk) {
    if (dk >= 20240101UL) {
      uint16_t y = (uint16_t)(dk / 10000UL);
      uint8_t  m = (uint8_t)((dk / 100UL) % 100UL);
      uint8_t  d = (uint8_t)(dk % 100UL);
      oled.printf("%04u-%02u-%02u", (unsigned)y, (unsigned)m, (unsigned)d);
    } else {
      oled.print(F("Offline"));
    }
  }

  void renderHub(Adafruit_SSD1306& oled, const TouchEvents& ev) const {
    TimelineSnapshot s = mod_->snapshot();
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(2, 1); oled.print(F("MEMORY TIMELINE"));
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    const char* labels[2] = { "Timeline History", "Digital Postcards" };
    char right[2][10];
    snprintf(right[0], sizeof(right[0]), "%u/%u", (unsigned)s.memoryCount, (unsigned)TIMELINE_CAPACITY);
    snprintf(right[1], sizeof(right[1]), "%u/%u", (unsigned)s.postcardCount, (unsigned)POSTCARD_COUNT);

    for (uint8_t i = 0; i < 2; i++) {
      int16_t y = 16 + i * 14;
      if (i == hubSel_) {
        oled.fillRoundRect(2, y - 1, 124, 11, 2, SSD1306_WHITE);
        oled.setTextColor(SSD1306_BLACK);
      } else {
        oled.setTextColor(SSD1306_WHITE);
      }
      oled.setCursor(5, y + 1);  oled.print(labels[i]);
      oled.setCursor(98, y + 1); oled.print(right[i]);
    }
    oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(4, 46);
    oled.printf("Perm:%u  Total:%lu", (unsigned)s.permanentCount, (unsigned long)s.totalRecorded);
    oled.setCursor(2, 56); oled.print(F("TAP:Nxt HLD:Open G5:Bk"));
    drawExitBar(oled, ev);
    oled.display();
  }

  void renderTimeline(Adafruit_SSD1306& oled, const TouchEvents& ev,
                      const uint8_t* idxBuf, uint8_t matchCnt) const {
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(2, 1);  oled.printf("TL:%s", filterName(filter_));
    oled.setCursor(96, 1);
    if (matchCnt > 0) oled.printf("%2u/%2u", (unsigned)(memPos_ + 1), (unsigned)matchCnt);
    else              oled.print(F("0/0"));
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    if (matchCnt == 0) {
      oled.setCursor(10, 24); oled.print(F("No memories yet"));
      oled.setCursor(10, 35); oled.print(F("Play & explore!"));
    } else {
      const MemoryRecord& r = mod_->rawData().records[idxBuf[memPos_]];
      oled.setCursor(2, 13); oled.print(memoryTitleFor(r));
      oled.setCursor(2, 24);
      oled.printf("%s | %s", categoryName((MemoryCategory)r.category),
                  rarityShort((MemoryRarity)r.rarity));
      if ((r.flags & MFLAG_PERMANENT) != 0) {
        oled.setCursor(104, 24); oled.print(F("PRM"));
      }
      oled.setCursor(2, 35);
      oled.printf("#%lu ", (unsigned long)r.seq);
      printDayKey(oled, r.dayKey);
      oled.setCursor(2, 45);
      oled.printf("Sys:%s", systemName((MemorySystem)r.system));
    }
    oled.setCursor(2, 56); oled.print(F("TAP:Nxt HLD:Flt G5:Bk"));
    drawExitBar(oled, ev);
    oled.display();
  }

  void renderPostcard(Adafruit_SSD1306& oled, const TouchEvents& ev, uint32_t nowMs) const {
    const PostcardDef& d = POSTCARD_DEFS[cardIdx_];
    bool unl = mod_->hasPostcard(d.id);

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(2, 1);  oled.printf("POSTCARD %s", d.code);
    oled.setCursor(92, 1); oled.printf("%2u/%2u", (unsigned)(cardIdx_ + 1), (unsigned)POSTCARD_COUNT);
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    // Postcard border + miniature visual art box + postal stamp
    oled.drawRoundRect(2, 13, 124, 40, 3, SSD1306_WHITE);
    oled.drawRect(5, 16, 26, 26, SSD1306_WHITE);
    if (unl) {
      drawMotif(oled, d.visualId, 18, 29, nowMs);
    } else {
      oled.setCursor(15, 25); oled.print(F("?"));
    }

    oled.setCursor(35, 16); oled.print(d.title);
    oled.setCursor(35, 26); oled.printf("[%s] %s", rarityShort(d.rarity), d.stampCode);
    oled.setCursor(35, 36);
    if (unl) {
      printDayKey(oled, mod_->postcardDate(d.id));
    } else {
      oled.print(F("LOCKED"));
    }
    oled.setCursor(5, 44);
    if (unl) oled.print(F("COLLECTED SOUVENIR"));
    else     oled.print(d.unlockCond);

    oled.setCursor(2, 56); oled.print(F("TAP:Next Card  G5:Bk"));
    drawExitBar(oled, ev);
    oled.display();
  }

  static void drawExitBar(Adafruit_SSD1306& oled, const TouchEvents& ev) {
    if (ev.down && ev.heldMs > 520) {
      int16_t w = (int16_t)constrain((long)(ev.heldMs - 520) * 124L / 850L, 0L, 124L);
      oled.fillRect(2, 62, w, 2, SSD1306_WHITE);
    }
  }

  TimelineModule* mod_     = nullptr;
  SoundEngine*    sfx_     = nullptr;
  View            view_    = VIEW_HUB;
  uint8_t         hubSel_  = 0;
  uint8_t         memPos_  = 0;
  uint8_t         cardIdx_ = 0;
  MemoryFilter    filter_  = FILTER_ALL;
};

} // namespace TimelineMod
