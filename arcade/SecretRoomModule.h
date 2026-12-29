#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>
#include "ArcadeModule.h"
#include "../animals/AnimalSprites.h"
#include "../eyes.h"

// ============================================================================
// arcade/SecretRoomModule.h
// DeskBuddy Evolution Phase 2 — The Hidden Developer Vault (100% Non-Destructive!)
//
// Unlocked ONLY via legitimate progression or Easter-egg discovery.
// Contains 5 interactive zero-heap OLED rooms (GPIO4 + GPIO5 ONLY):
//   Page 0: Vault Telemetry (read-only ESP32-C3 stats, heap, uptime, totals)
//   Page 1: History-Aware Dev Letter (dynamic lines based on YOUR actual stats!)
//   Page 2: Rare Dev Easter Egg Animation (Shades DeskBuddy + Penguin & Glitch!)
//   Page 3: Hidden Dev Challenge (Clear any modified game -> +75 XP once!)
//   Page 4: Secret Dev Core Interaction (Hold G4 -> unlocks rare reaction & egg!)
//
// SECURITY & SAFETY: Zero destructive reset/erase/format functions!
// ============================================================================

namespace ArcadeMod {

class SecretRoomModule {
public:
  static constexpr uint8_t PAGE_COUNT = 5;

  void begin(ArcadeModule* arcade, SoundEngine* sfx,
             EvolutionMod::EvolutionModule* evo,
             PersonalityMod::PersonalityModule* pers,
             ProgressionMod::ProgressionModule* prog,
             BossMod::BossModule* boss,
             WorldMod::WorldModule* world) {
    arcade_ = arcade;
    sfx_    = sfx;
    evo_    = evo;
    pers_   = pers;
    prog_   = prog;
    boss_   = boss;
    world_  = world;
  }

  void enter(uint32_t nowMs) {
    page_          = 0;
    actionMsg_[0]  = '\0';
    actionUntilMs_ = 0;
    if (arcade_) arcade_->recordSecretDiscovery(0, nowMs); // First entry Easter egg!
  }

  // Returns true to exit back to Championship Hub / Arcade Center
  bool updateAndDraw(Adafruit_SSD1306& oled, const TouchEvents& ev, const ButtonEvents& btn,
                     uint32_t cuddles, uint32_t nowMs) {
    if (ev.exitHold || btn.shortPress) {
      if (sfx_) sfx_->play(SFX_MENU_BACK);
      return true;
    }
    if (ev.tap) {
      page_ = (page_ + 1) % PAGE_COUNT;
      if (sfx_) sfx_->play(SFX_MENU_TICK);
    }
    if (ev.selectHold) {
      handlePageAction(nowMs);
    }

    render(oled, cuddles, nowMs);
    return false;
  }

private:
  void handlePageAction(uint32_t nowMs) {
    if (page_ == 2 && arcade_) {
      bool fresh = arcade_->recordSecretDiscovery(1, nowMs);
      snprintf(actionMsg_, sizeof(actionMsg_), fresh ? "EGG FOUND +25XP!" : "DEV DANCE MODE!");
      actionUntilMs_ = nowMs + 2200UL;
      if (sfx_) sfx_->play(SFX_SONG_ARCADE);
    } else if (page_ == 3 && arcade_) {
      if (arcade_->claimHiddenModChallenge(nowMs)) {
        snprintf(actionMsg_, sizeof(actionMsg_), "CLAIMED +75 XP!");
      } else if (arcade_->snapshot().challengeDone) {
        snprintf(actionMsg_, sizeof(actionMsg_), "ALREADY CLAIMED");
      } else {
        snprintf(actionMsg_, sizeof(actionMsg_), "PLAY A MOD FIRST!");
        if (sfx_) sfx_->play(SFX_ANNOYED);
      }
      actionUntilMs_ = nowMs + 2200UL;
    } else if (page_ == 4 && arcade_) {
      bool fresh = arcade_->recordSecretDiscovery(2, nowMs);
      if (pers_) {
        pers_->setCaption("0xDE5KBUDDY <3", nowMs, 3500UL);
      }
      snprintf(actionMsg_, sizeof(actionMsg_), fresh ? "CORE PET +25XP!" : "0xDE5KBUDDY <3");
      actionUntilMs_ = nowMs + 2400UL;
      if (sfx_) sfx_->play(SFX_LOVE_PURR);
    }
  }

  void render(Adafruit_SSD1306& oled, uint32_t cuddles, uint32_t nowMs) const {
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);

    oled.fillRect(0, 0, 128, 10, SSD1306_WHITE);
    oled.setTextColor(SSD1306_BLACK);
    oled.setCursor(2, 1);
    oled.print(F("SECRET DEV VAULT"));
    oled.setCursor(108, 1);
    oled.printf("%u/%u", (unsigned)(page_ + 1), (unsigned)PAGE_COUNT);
    oled.setTextColor(SSD1306_WHITE);

    if (page_ == 0) {
      // Advanced Read-Only Device Telemetry (Zero Destructive Actions!)
      uint32_t upMin = nowMs / 60000UL;
      oled.setCursor(2, 13); oled.printf("ESP32-C3 Up:%lum", (unsigned long)upMin);
      oled.setCursor(2, 23); oled.printf("Heap:%luB B:%lu", (unsigned long)ESP.getFreeHeap(), (unsigned long)ESP.getMaxAllocHeap());
      oled.setCursor(2, 33); oled.printf("Cuddles:%lu G:%u", (unsigned long)cuddles, prog_ ? (unsigned)prog_->rawData().gamesCompleted : 0U);
      oled.setCursor(2, 43); oled.printf("Boss:%u/3 World:%u/5",
                                         boss_ ? (unsigned)boss_->snapshot().clearedCount : 0U,
                                         world_ ? (unsigned)world_->snapshot().discoveryCount : 0U);
    } else if (page_ == 1) {
      // Dynamic Dev Message Based on Actual Device History!
      EvolutionMod::EvolutionSnapshot es = evo_ ? evo_->snapshot() : EvolutionMod::EvolutionSnapshot{};
      ArcadeSnapshot as = arcade_ ? arcade_->snapshot() : ArcadeSnapshot{};
      oled.setCursor(2, 13); oled.print(F("> HI FROM THE DEVS!"));
      oled.setCursor(2, 23); oled.printf("%s Lvl %u!", EvolutionMod::stageName(es.stage), (unsigned)es.level);
      oled.setCursor(2, 33);
      if (boss_ && boss_->snapshot().clearedCount >= 3) oled.print(F("U beat all 3 Bosses!"));
      else oled.printf("Cups won: %u", (unsigned)as.cupsCompleted);
      oled.setCursor(2, 43); oled.printf("Trait: %s", pers_ ? PersonalityMod::patternName(pers_->pattern()) : "Balanced");
    } else if (page_ == 2) {
      // Rare Easter Egg Animation: Cool Dev DeskBuddy + Dancing Penguin + Sparkles!
      int16_t bob = (int16_t)(sinf(nowMs * 0.009f) * 2.5f);
      EyeEngine::drawMiniEyes(oled, 64, 24 + bob, nowMs, true);
      // Pixel Dev Glasses
      oled.drawRect(49, 20 + bob, 12, 7, SSD1306_WHITE);
      oled.drawRect(67, 20 + bob, 12, 7, SSD1306_WHITE);
      oled.drawFastHLine(61, 23 + bob, 6, SSD1306_WHITE);
      bool f = ((nowMs / 200) & 1) == 0;
      AnimalMod::drawSpriteP(oled, 16, 36 - (f ? 2 : 0), AnimalMod::SPR_PENGUIN_WAVE, 12, 14, false);
      AnimalMod::drawSpriteP(oled, 98, 36 - (f ? 0 : 2), AnimalMod::SPR_CAT_A, 14, 12, true);
      oled.drawFastHLine(0, 51, 128, SSD1306_WHITE);
    } else if (page_ == 3) {
      // Hidden Dev Challenge (Idempotent +75 XP!)
      ArcadeSnapshot as = arcade_ ? arcade_->snapshot() : ArcadeSnapshot{};
      oled.setCursor(2, 13); oled.print(F("HIDDEN CHALLENGE:"));
      oled.setCursor(2, 23); oled.print(F("Clear any Modified"));
      oled.setCursor(2, 32); oled.print(F("game (+75 XP once!)"));
      oled.setCursor(2, 43);
      if (as.challengeDone)           oled.print(F("Status: [CLAIMED]"));
      else if (as.modClearedMask > 0) oled.print(F("READY! Hold G4 Claim"));
      else                            oled.print(F("Status: Locked"));
    } else {
      // Secret Dev Core Interaction
      int16_t r = 7 + (int16_t)(fabsf(sinf(nowMs * 0.006f)) * 4.0f);
      oled.drawCircle(64, 30, r, SSD1306_WHITE);
      oled.fillCircle(64, 30, 3, SSD1306_WHITE);
      oled.setCursor(16, 44);
      oled.print(F("HOLD G4: Pet Core"));
    }

    oled.fillRect(0, 54, 128, 10, SSD1306_BLACK);
    oled.drawFastHLine(0, 53, 128, SSD1306_WHITE);
    oled.setCursor(2, 55);
    if (actionMsg_[0] && (int32_t)(actionUntilMs_ - nowMs) > 0) {
      oled.print(actionMsg_);
    } else {
      oled.print(F("G4:Page HOLD:Act G5:Bk"));
    }
    oled.display();
  }

  ArcadeModule*                      arcade_        = nullptr;
  SoundEngine*                       sfx_           = nullptr;
  EvolutionMod::EvolutionModule*     evo_           = nullptr;
  PersonalityMod::PersonalityModule* pers_          = nullptr;
  ProgressionMod::ProgressionModule* prog_          = nullptr;
  BossMod::BossModule*               boss_          = nullptr;
  WorldMod::WorldModule*             world_         = nullptr;
  uint8_t                            page_          = 0;
  char                               actionMsg_[24] = "";
  uint32_t                           actionUntilMs_ = 0;
};

} // namespace ArcadeMod
