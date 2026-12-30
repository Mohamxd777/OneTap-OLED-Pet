#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "ContractTypes.h"
#include "ContractModule.h"
#include "../input.h"
#include "../sound.h"

// ============================================================================
// contracts/ContractUI.h
// Compact, High-Readability 128x64 Monochrome OLED Interface for Arcade
// Challenge Contracts (100% offline Device-First on GPIO4 + GPIO5!).
//
// Return codes:
//   0 = stay in Contracts UI
//   1 = exit back to Arcade Center
//   2 = launch selected contract's target game with its required modifier!
// ============================================================================

namespace ContractMod {

class ContractUI {
public:
  void begin(ContractModule* mod, SoundEngine* sfx) {
    mod_ = mod;
    sfx_ = sfx;
  }

  void enter() { sel_ = 0; }

  uint8_t selectedGameId() const { return mod_ ? mod_->slot(sel_).gameId : 0; }
  uint8_t selectedModId()  const { return mod_ ? mod_->slot(sel_).requiredMod : 0; }

  uint8_t updateAndDraw(Adafruit_SSD1306& oled, const TouchEvents& ev, const ButtonEvents& btn, uint32_t nowMs) {
    if (!mod_) return 1;

    if (btn.shortPress || ev.exitHold) {
      if (sfx_) sfx_->play(SFX_MENU_BACK);
      return 1;
    }

    if (ev.tripleTap) {
      mod_->refreshBoard(nowMs, true);
      sel_ = 0;
    } else if (ev.tap) {
      sel_ = (uint8_t)((sel_ + 1U) % CONTRACT_SLOTS);
      if (sfx_) sfx_->play(SFX_MENU_TICK);
    }

    if (ev.selectHold) {
      const ChallengeContract& c = mod_->slot(sel_);
      if (c.state == CSTATE_ACTIVE) {
        if (sfx_) sfx_->play(SFX_MENU_SELECT);
        return 2; // Launch target game with required modifier!
      } else {
        mod_->refreshBoard(nowMs, true);
      }
    }

    render(oled, ev);
    return 0;
  }

private:
  void render(Adafruit_SSD1306& oled, const TouchEvents& ev) const {
    const ChallengeContract& c = mod_->slot(sel_);
    ContractSnapshot s = mod_->snapshot();

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(2, 1);  oled.printf("CONTRACT %u/%u", (unsigned)(sel_ + 1), (unsigned)CONTRACT_SLOTS);
    oled.setCursor(92, 1); oled.printf("[%s]", difficultyShort((ContractDifficulty)c.difficulty));
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    oled.setCursor(2, 13);
    oled.printf("#%lu %s", (unsigned long)c.contractId, contractGameName(c.gameId));

    oled.setCursor(2, 23);
    if (c.objective == OBJ_REACTION_UNDER) {
      oled.printf("Under %ums (%s)", (unsigned)c.targetVal, stateName((ContractState)c.state));
    } else if (c.objective == OBJ_WIN_MATCH) {
      oled.printf("Win Match (%s)", stateName((ContractState)c.state));
    } else if (c.objective == OBJ_MOD_SCORE) {
      oled.printf("Score>=%u [%s]", (unsigned)c.targetVal, contractModName(c.requiredMod));
    } else if (c.objective == OBJ_LIMITED_TRY) {
      oled.printf("%s%u (%u/%u try)", (c.gameId == CG_REACTION) ? "<=" : ">=",
                  (unsigned)c.targetVal, (unsigned)c.attemptsUsed, (unsigned)c.maxAttempts);
    } else {
      oled.printf("Score>=%u (%s)", (unsigned)c.targetVal, stateName((ContractState)c.state));
    }

    oled.setCursor(2, 34);
    oled.printf("Reward:+%uXP  Best:%u", (unsigned)c.rewardXp, (unsigned)c.bestProgress);

    oled.setCursor(2, 44);
    oled.printf("Cleared:%lu  3xTap:New", (unsigned long)s.totalCompleted);

    oled.setCursor(2, 56);
    oled.print((c.state == CSTATE_ACTIVE) ? F("TAP:Nxt HLD:Play G5:B") : F("TAP:Nxt HLD:New  G5:B"));

    if (ev.down && ev.heldMs > 520) {
      int16_t w = (int16_t)constrain((long)(ev.heldMs - 520) * 124L / 850L, 0L, 124L);
      oled.fillRect(2, 62, w, 2, SSD1306_WHITE);
    }
    oled.display();
  }

  ContractModule* mod_ = nullptr;
  SoundEngine*    sfx_ = nullptr;
  uint8_t         sel_ = 0;
};

} // namespace ContractMod
