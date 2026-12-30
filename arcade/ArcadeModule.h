#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>
#include "ArcadeTypes.h"
#include "ArcadeStorage.h"
#include "../games.h"
#include "../games_2p.h"
#include "../boss/BossModule.h"
#include "../evolution/EvolutionModule.h"
#include "../personality/PersonalityModule.h"
#include "../progression/ProgressionModule.h"
#include "../world/WorldModule.h"
#include "../input.h"
#include "../sound.h"

// ============================================================================
// arcade/ArcadeModule.h
// DeskBuddy Evolution Phase 2 — Local Arcade Championship & Modifiers Engine.
//
// Reuses existing GameSuite (1P), TwoPlayerSuite (2P), and BossModule without
// duplicating ANY game physics or rendering loops!
//
// Features:
//   - 3-Round & 5-Round 1P Championships with fair cross-game normalized scoring
//   - Local 2P 3-Round Versus Cup (P1 vs P2 cup tally)
//   - Boss Rush 3-Boss Gauntlet
//   - Compatible optional Game Modifiers (separate modified records; normal
//     high scores hs0..hs10 remain 100% untouched!)
//   - Strict per-tournament single-claim reward guard (zero duplicate XP!)
//   - 100% physical GPIO4 + GPIO5 navigation & zero heap inside render()!
// ============================================================================

namespace ArcadeMod {

class ArcadeModule {
public:
  enum HubView : uint8_t {
    AVIEW_HUB = 0,
    AVIEW_MODIFIERS,
    AVIEW_RECORDS,
    AVIEW_ROUND_BRIEF,
    AVIEW_RESULTS
  };

  using CupCompleteCb = void (*)(uint8_t formatId, uint32_t nowMs);
  using SecretVaultCb = void (*)(uint32_t nowMs);

  void setTimelineCallbacks(CupCompleteCb cupCb, SecretVaultCb vaultCb) {
    cupCb_   = cupCb;
    vaultCb_ = vaultCb;
  }

  void begin(SoundEngine* sfx,
             EvolutionMod::EvolutionModule* evo,
             PersonalityMod::PersonalityModule* pers,
             ProgressionMod::ProgressionModule* prog,
             BossMod::BossModule* boss,
             WorldMod::WorldModule* world) {
    sfx_   = sfx;
    evo_   = evo;
    pers_  = pers;
    prog_  = prog;
    boss_  = boss;
    world_ = world;
    storage_.load(data_);
    Serial.printf("[ARCADE] Loaded: 3R=%u 5R=%u cups=%u mod=%s secret=%d\n",
                  (unsigned)data_.bestScore3R, (unsigned)data_.bestScore5R,
                  (unsigned)data_.cupsCompleted, modifierName(selectedModifier()),
                  data_.secretUnlocked ? 1 : 0);
  }

  void service(uint32_t nowMs)      { storage_.service(nowMs); }
  bool flushIfDirty(uint32_t nowMs) { return storage_.flushIfDirty(nowMs); }

  void enterHub() {
    view_ = AVIEW_HUB;
    sel_  = 0;
    top_  = 0;
  }

  GameModifier selectedModifier() const {
    return isValidModifier(data_.selectedMod) ? (GameModifier)data_.selectedMod : MOD_NONE;
  }

  bool setModifierStrict(int32_t rawMod, uint32_t nowMs) {
    if (!isValidModifier(rawMod)) return false;
    data_.selectedMod = (uint8_t)rawMod;
    storage_.markChanged(data_, nowMs, false);
    Serial.printf("[ARCADE] Modifier -> %s (%s)\n",
                  modifierName((GameModifier)rawMod), modifierDesc((GameModifier)rawMod));
    return true;
  }

  // Record a standalone modified-mode game run WITHOUT ever touching normal hs0..hs10!
  bool recordModifiedStandaloneScore(GameId g, int rawScore, bool won, GameModifier mod, uint32_t nowMs) {
    if (mod == MOD_NONE || g >= GAME_COUNT) return false;
    uint16_t pts = normalizeGameScore(g, rawScore, won, mod);
    bool newRec = (pts > data_.modBestScore[g]);
    if (newRec) data_.modBestScore[g] = pts;
    if (won || pts >= 60) data_.modClearedMask |= (uint8_t)(1U << (uint8_t)mod);
    storage_.markChanged(data_, nowMs, false);
    Serial.printf("[ARCADE] ModRecord %s [%s]: %u pts (best=%u, normal hs untouched)\n",
                  gameTitle(g), modifierName(mod), (unsigned)pts, (unsigned)data_.modBestScore[g]);
    return newRec;
  }

  // --- Tournament Lifecycle ---
  bool isTournamentActive() const { return activeFmt_ != TOURN_NONE; }
  TournamentFormat activeFormat() const { return activeFmt_; }
  uint8_t currentRound() const { return roundIdx_; }
  uint8_t totalRounds()  const { return roundCount_; }
  uint16_t totalCupScore() const { return cupScore_; }
  GameId currentRoundGame1P() const { return (roundIdx_ < 5) ? roster1P_[roundIdx_] : GAME_FLAPPY; }
  Game2PId currentRoundGame2P() const { return (roundIdx_ < 3) ? roster2P_[roundIdx_] : GAME2P_REFLEX; }
  uint8_t currentBossRushStage() const { return roundIdx_; }

  // Return effective modifier for a specific round game (auto-falls back to Classic if incompatible!)
  GameModifier effectiveModifierForRound(GameId g) const {
    GameModifier m = selectedModifier();
    if (m == MOD_BOSS_RUSH) return MOD_NONE;
    return isModifierCompatibleWithGame(g, m) ? m : MOD_NONE;
  }

  bool startTournament(TournamentFormat fmt, uint32_t nowMs) {
    if (fmt == TOURN_NONE) return false;
    activeFmt_         = fmt;
    roundIdx_          = 0;
    cupScore_          = 0;
    cupP1Wins_         = 0;
    cupP2Wins_         = 0;
    lastRoundPts_      = 0;
    cupRewardClaimed_  = false;
    cupXpAwarded_      = 0;
    cupNewRecord_      = false;
    cupStartMs_        = nowMs;
    cupId_++;

    // Build curated distinct roster (compatible with selected modifier if one is active!)
    GameModifier wantMod = selectedModifier();
    if (fmt == TOURN_1P_3ROUND || fmt == TOURN_1P_5ROUND) {
      roundCount_ = (fmt == TOURN_1P_5ROUND) ? 5 : 3;
      buildRoster1P(roundCount_, wantMod, nowMs);
    } else if (fmt == TOURN_2P_3ROUND) {
      roundCount_ = 3;
      static const Game2PId R2[3] = { GAME2P_REFLEX, GAME2P_PONG, GAME2P_TENNIS };
      for (uint8_t i = 0; i < 3; i++) roster2P_[i] = R2[(i + (cupId_ % 3)) % 3];
    } else {
      roundCount_ = 3; // Boss Rush: Glitch Bug -> Frost Golem -> Mega DJ Bot!
    }

    data_.cupsPlayed++;
    storage_.markChanged(data_, nowMs, false);
    view_ = AVIEW_ROUND_BRIEF;
    if (sfx_) sfx_->play(SFX_MENU_OPEN);
    Serial.printf("[CUP] Started fmt=%u (%u rounds, mod=%s, cupId=%lu)\n",
                  (unsigned)fmt, (unsigned)roundCount_, modifierName(wantMod), (unsigned long)cupId_);
    return true;
  }

  void cancelTournament() {
    activeFmt_ = TOURN_NONE;
    view_      = AVIEW_HUB;
  }

  // Called when a 1P round ends during an active 1P tournament
  void onTournament1PRoundFinished(GameId g, int rawScore, bool won, GameModifier usedMod, uint32_t nowMs) {
    if (activeFmt_ != TOURN_1P_3ROUND && activeFmt_ != TOURN_1P_5ROUND) return;
    uint16_t pts = normalizeGameScore(g, rawScore, won, usedMod);
    lastRoundPts_ = pts;
    cupScore_    += pts;
    if (usedMod != MOD_NONE) {
      recordModifiedStandaloneScore(g, rawScore, won, usedMod, nowMs);
    }
    Serial.printf("[CUP] R%u/%u %s (%s) raw=%d -> +%u pts (total=%u)\n",
                  (unsigned)(roundIdx_ + 1), (unsigned)roundCount_, gameTitle(g),
                  modifierName(usedMod), rawScore, (unsigned)pts, (unsigned)cupScore_);
    advanceRoundOrFinish(nowMs);
  }

  // Called when a 2P match finishes during an active 2P 3-Round Cup
  void onTournament2PRoundFinished(uint8_t winner, uint32_t nowMs) {
    if (activeFmt_ != TOURN_2P_3ROUND) return;
    if (winner == 1)      { cupP1Wins_++; lastRoundPts_ = 100; cupScore_ += 100; }
    else if (winner == 2) { cupP2Wins_++; lastRoundPts_ = 100; cupScore_ += 100; }
    else                  { lastRoundPts_ = 50; cupScore_ += 50; }
    Serial.printf("[CUP-2P] R%u/%u winner=P%u (P1:%u - P2:%u)\n",
                  (unsigned)(roundIdx_ + 1), (unsigned)roundCount_,
                  (unsigned)winner, (unsigned)cupP1Wins_, (unsigned)cupP2Wins_);
    advanceRoundOrFinish(nowMs);
  }

  // Called when a Boss Rush stage ends (win advances; loss ends run)
  void onBossRushStageFinished(bool won, uint32_t nowMs) {
    if (activeFmt_ != TOURN_BOSS_RUSH) return;
    if (!won) {
      lastRoundPts_ = 0;
      finishTournament(false, nowMs);
      return;
    }
    lastRoundPts_ = 160;
    cupScore_    += 160;
    advanceRoundOrFinish(nowMs);
  }

  // --- Secret Developer Room Eligibility & Unlocking ---
  bool canUnlockSecretRoom() const {
    if (data_.secretUnlocked) return true;
    uint8_t bossClr = boss_  ? boss_->snapshot().clearedCount  : 0;
    uint8_t wSec    = world_ ? world_->snapshot().discoveryCount : 0;
    bool    elite   = evo_   ? (evo_->stage() >= EvolutionMod::EVO_ELITE) : false;
    // Legitimate unlock paths: (1) Complete any Championship Cup, OR (2) Elite + 3 Bosses/3 World Secrets!
    return (data_.cupsCompleted >= 1) || (elite && (bossClr >= 3 || wSec >= 3));
  }

  bool isSecretRoomUnlocked() const { return data_.secretUnlocked != 0; }

  bool unlockSecretRoom(uint32_t nowMs) {
    if (!canUnlockSecretRoom()) return false;
    if (data_.secretUnlocked) return true;
    data_.secretUnlocked = 1;
    storage_.markChanged(data_, nowMs, true);
    if (prog_) prog_->onSecretRoomDiscovered(nowMs);
    if (vaultCb_) vaultCb_(nowMs);
    if (sfx_)  sfx_->play(SFX_WIN);
    Serial.println(F("[SECRET-ROOM] UNLOCKED via legitimate progression!"));
    return true;
  }

  bool recordSecretDiscovery(uint8_t slot, uint32_t nowMs) {
    if (slot >= 3) return false;
    uint8_t bit = (uint8_t)(1U << slot);
    if ((data_.secretDiscoverMask & bit) != 0) return false; // Idempotent!
    data_.secretDiscoverMask |= bit;
    storage_.markChanged(data_, nowMs, true);
    if (evo_) evo_->awardXp(25, "SecretEgg", nowMs);
    if (sfx_) sfx_->play(SFX_WIN);
    Serial.printf("[SECRET-ROOM] Discovery #%u unlocked (+25 XP, mask=%u)\n",
                  (unsigned)slot, (unsigned)data_.secretDiscoverMask);
    return true;
  }

  bool claimHiddenModChallenge(uint32_t nowMs) {
    if ((data_.challengeClaimMask & 1U) != 0) return false; // Already claimed!
    if (data_.modClearedMask == 0) return false;            // Must clear a modified game first!
    data_.challengeClaimMask |= 1U;
    storage_.markChanged(data_, nowMs, true);
    if (evo_) evo_->awardXp(75, "DevChallenge", nowMs);
    if (sfx_) sfx_->play(SFX_WIN);
    Serial.println(F("[SECRET-ROOM] Hidden Modifier Challenge claimed (+75 XP)!"));
    return true;
  }

  ArcadeSnapshot snapshot() const {
    ArcadeSnapshot s;
    s.selectedMod        = selectedModifier();
    s.bestScore3R        = data_.bestScore3R;
    s.bestScore5R        = data_.bestScore5R;
    s.bestBossRushSec    = data_.bestBossRushSec;
    s.cupsCompleted      = data_.cupsCompleted;
    s.p1CupWins          = data_.p1CupWins;
    s.p2CupWins          = data_.p2CupWins;
    s.modClearedMask     = data_.modClearedMask;
    s.secretUnlocked     = (data_.secretUnlocked != 0);
    s.secretDiscoverMask = data_.secretDiscoverMask;
    s.challengeDone      = (data_.challengeClaimMask & 1U) != 0;
    s.dirty              = storage_.isDirty();
    s.nvsWriteCount      = storage_.writeCount();
    return s;
  }

  uint16_t modBestScore(GameId g) const {
    return (g < GAME_COUNT) ? data_.modBestScore[g] : 0;
  }

  // Compact fixed-buffer JSON for GET /api/arcade (zero heap!)
  int formatArcadeJson(char* buf, size_t cap, int (*getHighScoreFn)(uint8_t) = nullptr) const {
    ArcadeSnapshot s = snapshot();
    uint16_t topScore = max(s.bestScore3R, s.bestScore5R);
    int n = snprintf(buf, cap,
      "{\"rank\":\"%s\",\"b3\":%u,\"b5\":%u,\"brSec\":%u,\"cups\":%u,"
      "\"p1\":%u,\"p2\":%u,\"mod\":%u,\"modName\":\"%s\",\"modDesc\":\"%s\","
      "\"modMask\":%u,\"activeFmt\":%u,\"rnd\":%u,\"rndTot\":%u,\"cupPts\":%u,"
      "\"secOpen\":%s,\"secMask\":%u,\"chalDone\":%s,\"hs\":[",
      tournamentRankTitle(topScore), (unsigned)s.bestScore3R, (unsigned)s.bestScore5R,
      (unsigned)s.bestBossRushSec, (unsigned)s.cupsCompleted,
      (unsigned)s.p1CupWins, (unsigned)s.p2CupWins,
      (unsigned)s.selectedMod, modifierName(s.selectedMod), modifierDesc(s.selectedMod),
      (unsigned)s.modClearedMask, (unsigned)activeFmt_,
      (unsigned)(roundIdx_ + (activeFmt_ ? 1 : 0)), (unsigned)roundCount_, (unsigned)cupScore_,
      s.secretUnlocked ? "true" : "false", (unsigned)s.secretDiscoverMask,
      s.challengeDone ? "true" : "false"
    );
    if (n < 0 || (size_t)n >= cap) return n;
    for (uint8_t i = 0; i < GAME_COUNT; i++) {
      int hs = getHighScoreFn ? getHighScoreFn(i) : 0;
      n += snprintf(buf + n, (size_t)n < cap ? cap - (size_t)n : 0, "%s%d", (i ? "," : ""), hs);
    }
    n += snprintf(buf + n, (size_t)n < cap ? cap - (size_t)n : 0, "],\"mhs\":[");
    for (uint8_t i = 0; i < GAME_COUNT; i++) {
      n += snprintf(buf + n, (size_t)n < cap ? cap - (size_t)n : 0, "%s%u", (i ? "," : ""), (unsigned)data_.modBestScore[i]);
    }
    n += snprintf(buf + n, (size_t)n < cap ? cap - (size_t)n : 0, "]}");
    return n;
  }

  // Return codes for My_mini_agent.ino state integration:
  //   0 = stay in Arcade UI
  //   1 = exit back to Arcade Center / Main Menu
  //   2 = launch 1P round now!
  //   3 = launch 2P round now!
  //   4 = launch Boss Rush stage now!
  //   5 = open Secret Developer Room!
  uint8_t updateAndDraw(Adafruit_SSD1306& oled, const TouchEvents& ev, const ButtonEvents& btn, uint32_t nowMs) {
    if (view_ == AVIEW_HUB)         return runHub(oled, ev, btn, nowMs);
    if (view_ == AVIEW_MODIFIERS)   return runModifiers(oled, ev, btn, nowMs);
    if (view_ == AVIEW_RECORDS)     return runRecords(oled, ev, btn);
    if (view_ == AVIEW_ROUND_BRIEF) return runRoundBrief(oled, ev, btn);
    return runResults(oled, ev, btn, nowMs);
  }

private:
  void buildRoster1P(uint8_t count, GameModifier wantMod, uint32_t seedMs) {
    // Prefer games compatible with the chosen modifier so every round feels fair & exciting!
    uint8_t pool[GAME_COUNT];
    uint8_t pLen = 0;
    for (uint8_t i = 0; i < GAME_COUNT; i++) {
      if (wantMod == MOD_NONE || wantMod == MOD_BOSS_RUSH || isModifierCompatibleWithGame((GameId)i, wantMod)) {
        pool[pLen++] = i;
      }
    }
    if (pLen < count) {
      pLen = GAME_COUNT;
      for (uint8_t i = 0; i < GAME_COUNT; i++) pool[i] = i;
    }
    uint8_t start = (uint8_t)((seedMs / 131UL + cupId_ * 3UL) % pLen);
    for (uint8_t r = 0; r < count; r++) {
      roster1P_[r] = (GameId)pool[(start + r * 2U) % pLen];
    }
  }

  void advanceRoundOrFinish(uint32_t nowMs) {
    roundIdx_++;
    if (roundIdx_ >= roundCount_) {
      finishTournament(true, nowMs);
    } else {
      view_ = AVIEW_ROUND_BRIEF;
    }
  }

  void finishTournament(bool completed, uint32_t nowMs) {
    if (cupRewardClaimed_) { view_ = AVIEW_RESULTS; return; } // Hard anti-duplicate guard!
    cupRewardClaimed_ = true;

    TournamentFormat fmt = activeFmt_;
    activeFmt_ = TOURN_NONE;
    view_      = AVIEW_RESULTS;
    cupNewRecord_ = false;
    cupXpAwarded_ = 0;

    if (completed) {
      data_.cupsCompleted++;
      if (fmt == TOURN_1P_3ROUND && cupScore_ > data_.bestScore3R) {
        data_.bestScore3R = cupScore_; cupNewRecord_ = true;
      } else if (fmt == TOURN_1P_5ROUND && cupScore_ > data_.bestScore5R) {
        data_.bestScore5R = cupScore_; cupNewRecord_ = true;
      } else if (fmt == TOURN_2P_3ROUND) {
        if (cupP1Wins_ > cupP2Wins_)      data_.p1CupWins++;
        else if (cupP2Wins_ > cupP1Wins_) data_.p2CupWins++;
      } else if (fmt == TOURN_BOSS_RUSH) {
        uint16_t sec = (uint16_t)max<uint32_t>(1UL, (nowMs - cupStartMs_) / 1000UL);
        if (data_.bestBossRushSec == 0 || sec < data_.bestBossRushSec) {
          data_.bestBossRushSec = sec; cupNewRecord_ = true;
        }
        data_.modClearedMask |= (1U << MOD_BOSS_RUSH);
      }

      // Balanced non-exploitable XP reward via centralized EvolutionModule!
      cupXpAwarded_ = (fmt == TOURN_1P_5ROUND || fmt == TOURN_BOSS_RUSH) ? 75 : 45;
      if (evo_)  evo_->awardXp(cupXpAwarded_, "ArcadeCup", nowMs);
      if (prog_) prog_->onTournamentCompleted(nowMs);
      if (cupCb_) cupCb_((uint8_t)fmt, nowMs);
      // Completing your first cup unlocks the Secret Developer Room legitimately!
      if (!data_.secretUnlocked) {
        data_.secretUnlocked = 1;
        if (prog_) prog_->onSecretRoomDiscovered(nowMs);
        if (vaultCb_) vaultCb_(nowMs);
      }
      if (pers_) {
        PersonalityMod::PersonalityReaction r =
          pers_->react(PersonalityMod::PCTX_GAME_HIGHSCORE, nowMs, false);
        pers_->queueHomeReaction(r);
      }
      storage_.markChanged(data_, nowMs, true);
      if (sfx_) sfx_->play(SFX_WIN);
      Serial.printf("[CUP] COMPLETE fmt=%u pts=%u (+%u XP, newRec=%d, rank='%s')\n",
                    (unsigned)fmt, (unsigned)cupScore_, (unsigned)cupXpAwarded_,
                    cupNewRecord_ ? 1 : 0, tournamentRankTitle(max(data_.bestScore3R, data_.bestScore5R)));
    } else {
      if (sfx_) sfx_->play(SFX_GAME_OVER);
      Serial.printf("[CUP] ENDED EARLY fmt=%u pts=%u\n", (unsigned)fmt, (unsigned)cupScore_);
    }
  }

  uint8_t runHub(Adafruit_SSD1306& oled, const TouchEvents& ev, const ButtonEvents& btn, uint32_t nowMs) {
    bool showSecret = isSecretRoomUnlocked() || canUnlockSecretRoom();
    uint8_t cnt = showSecret ? 8 : 7;
    if (sel_ >= cnt) sel_ = 0;

    if (ev.exitHold || btn.shortPress) { if (sfx_) sfx_->play(SFX_MENU_BACK); return 1; }
    if (ev.tap) { sel_ = (sel_ + 1) % cnt; if (sfx_) sfx_->play(SFX_MENU_TICK); }
    if (ev.selectHold) {
      if      (sel_ == 0) { startTournament(TOURN_1P_3ROUND, nowMs); }
      else if (sel_ == 1) { startTournament(TOURN_1P_5ROUND, nowMs); }
      else if (sel_ == 2) { startTournament(TOURN_2P_3ROUND, nowMs); }
      else if (sel_ == 3) { startTournament(TOURN_BOSS_RUSH, nowMs); }
      else if (sel_ == 4) { view_ = AVIEW_MODIFIERS; sel_ = data_.selectedMod; top_ = 0; if (sfx_) sfx_->play(SFX_MENU_SELECT); }
      else if (sel_ == 5) { view_ = AVIEW_RECORDS; if (sfx_) sfx_->play(SFX_MENU_SELECT); }
      else if (showSecret && sel_ == 6) { unlockSecretRoom(nowMs); return 5; }
      else                { if (sfx_) sfx_->play(SFX_MENU_BACK); return 1; }
    }

    if (sel_ < top_) top_ = sel_;
    if (sel_ >= top_ + 4) top_ = sel_ - 3;

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE); oled.setTextSize(1);
    oled.setCursor(2, 1);  oled.print(F("CHAMPIONSHIP"));
    oled.setCursor(86, 1); oled.printf("%u/%u", (unsigned)(sel_ + 1), (unsigned)cnt);
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    for (uint8_t r = 0; r < 4; r++) {
      uint8_t idx = top_ + r;
      if (idx >= cnt) break;
      int16_t y = 13 + r * 10;
      bool hi = (idx == sel_);
      if (hi) { oled.fillRoundRect(1, y - 1, 125, 9, 2, SSD1306_WHITE); oled.setTextColor(SSD1306_BLACK); }
      oled.setCursor(4, y);
      if      (idx == 0) oled.print(F("1P 3-Round Cup"));
      else if (idx == 1) oled.print(F("1P 5-Round GrandPrix"));
      else if (idx == 2) oled.print(F("2P 3-Round Cup"));
      else if (idx == 3) oled.print(F("Boss Rush (3 Boss)"));
      else if (idx == 4) oled.printf("Mod: %s", modifierName(selectedModifier()));
      else if (idx == 5) oled.print(F("Cup Records & Rank"));
      else if (showSecret && idx == 6) oled.print(isSecretRoomUnlocked() ? F("* Secret Dev Room *") : F("??? Hidden Door ???"));
      else oled.print(F("< Back"));
      if (hi) oled.setTextColor(SSD1306_WHITE);
    }
    oled.setCursor(2, 56); oled.print(F("G4:Next HOLD:Go G5:Bk"));
    oled.display();
    return 0;
  }

  uint8_t runModifiers(Adafruit_SSD1306& oled, const TouchEvents& ev, const ButtonEvents& btn, uint32_t nowMs) {
    if (ev.exitHold || btn.shortPress) { if (sfx_) sfx_->play(SFX_MENU_BACK); view_ = AVIEW_HUB; sel_ = 4; top_ = 0; return 0; }
    if (ev.tap) { sel_ = (sel_ + 1) % MOD_COUNT; if (sfx_) sfx_->play(SFX_MENU_TICK); }
    if (ev.selectHold) {
      setModifierStrict(sel_, nowMs);
      if (sfx_) sfx_->play(SFX_MENU_SELECT);
      view_ = AVIEW_HUB; sel_ = 4; top_ = 0;
      return 0;
    }

    if (sel_ < top_) top_ = sel_;
    if (sel_ >= top_ + 3) top_ = sel_ - 2;

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE); oled.setTextSize(1);
    oled.setCursor(2, 1); oled.print(F("GAME MODIFIERS"));
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    for (uint8_t r = 0; r < 3; r++) {
      uint8_t idx = top_ + r;
      if (idx >= MOD_COUNT) break;
      int16_t y = 13 + r * 10;
      bool hi = (idx == sel_);
      if (hi) { oled.fillRoundRect(1, y - 1, 125, 9, 2, SSD1306_WHITE); oled.setTextColor(SSD1306_BLACK); }
      oled.setCursor(4, y);
      oled.print((idx == data_.selectedMod) ? "*" : " ");
      oled.print(modifierName((GameModifier)idx));
      if (hi) oled.setTextColor(SSD1306_WHITE);
    }
    oled.drawFastHLine(0, 44, 128, SSD1306_WHITE);
    oled.setCursor(2, 46); oled.print(modifierDesc((GameModifier)sel_));
    oled.setCursor(2, 56); oled.print(F("HOLD:Select  G5:Back"));
    oled.display();
    return 0;
  }

  uint8_t runRecords(Adafruit_SSD1306& oled, const TouchEvents& ev, const ButtonEvents& btn) {
    if (ev.exitHold || btn.shortPress || ev.tap) {
      if (sfx_) sfx_->play(SFX_MENU_BACK);
      view_ = AVIEW_HUB; sel_ = 5; top_ = 0;
      return 0;
    }
    uint16_t best = max(data_.bestScore3R, data_.bestScore5R);
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE); oled.setTextSize(1);
    oled.setCursor(2, 1); oled.print(F("CUP RECORDS"));
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);
    oled.setCursor(2, 13); oled.printf("Rank: %s", tournamentRankTitle(best));
    oled.setCursor(2, 23); oled.printf("3R Best:%u  5R:%u", (unsigned)data_.bestScore3R, (unsigned)data_.bestScore5R);
    oled.setCursor(2, 33); oled.printf("2P Cup P1:%u P2:%u", (unsigned)data_.p1CupWins, (unsigned)data_.p2CupWins);
    oled.setCursor(2, 43); oled.printf("Cups:%u BossRush:%us", (unsigned)data_.cupsCompleted, (unsigned)data_.bestBossRushSec);
    oled.setCursor(2, 55); oled.print(F("TAP or G5: Back"));
    oled.display();
    return 0;
  }

  uint8_t runRoundBrief(Adafruit_SSD1306& oled, const TouchEvents& ev, const ButtonEvents& btn) {
    if (ev.exitHold || btn.shortPress) {
      if (sfx_) sfx_->play(SFX_MENU_BACK);
      cancelTournament();
      return 0;
    }
    if (ev.tap || ev.selectHold) {
      if (sfx_) sfx_->play(SFX_MENU_SELECT);
      if (activeFmt_ == TOURN_1P_3ROUND || activeFmt_ == TOURN_1P_5ROUND) return 2;
      if (activeFmt_ == TOURN_2P_3ROUND)                                  return 3;
      if (activeFmt_ == TOURN_BOSS_RUSH)                                  return 4;
    }

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE); oled.setTextSize(1);
    oled.fillRect(0, 0, 128, 11, SSD1306_WHITE);
    oled.setTextColor(SSD1306_BLACK);
    oled.setCursor(18, 2);
    oled.printf("ROUND %u OF %u", (unsigned)(roundIdx_ + 1), (unsigned)roundCount_);
    oled.setTextColor(SSD1306_WHITE);

    oled.setCursor(4, 16);
    if (activeFmt_ == TOURN_1P_3ROUND || activeFmt_ == TOURN_1P_5ROUND) {
      GameId g = currentRoundGame1P();
      GameModifier em = effectiveModifierForRound(g);
      oled.printf("Game: %s", gameTitle(g));
      oled.setCursor(4, 27);
      oled.printf("Mod : %s", modifierName(em));
      oled.setCursor(4, 38);
      oled.printf("Cup Score: %u pts", (unsigned)cupScore_);
    } else if (activeFmt_ == TOURN_2P_3ROUND) {
      oled.printf("Duel: %s", game2PTitle(currentRoundGame2P()));
      oled.setCursor(4, 28);
      oled.printf("Cup P1:%u vs P2:%u", (unsigned)cupP1Wins_, (unsigned)cupP2Wins_);
    } else {
      oled.printf("Boss: %s", BossMod::bossName((BossMod::BossId)roundIdx_));
      oled.setCursor(4, 28);
      oled.print(F("BOSS RUSH GAUNTLET"));
    }
    oled.drawFastHLine(0, 51, 128, SSD1306_WHITE);
    oled.setCursor(2, 54); oled.print(F("TAP:Start  G5:Quit"));
    oled.display();
    return 0;
  }

  uint8_t runResults(Adafruit_SSD1306& oled, const TouchEvents& ev, const ButtonEvents& btn, uint32_t nowMs) {
    if (ev.tap || ev.selectHold || btn.shortPress || ev.exitHold) {
      if (sfx_) sfx_->play(SFX_MENU_BACK);
      view_ = AVIEW_HUB; sel_ = 0; top_ = 0;
      return 0;
    }
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE); oled.setTextSize(1);
    oled.fillRect(0, 0, 128, 11, SSD1306_WHITE);
    oled.setTextColor(SSD1306_BLACK);
    oled.setCursor(16, 2);
    oled.print(cupNewRecord_ ? F("* NEW CUP RECORD! *") : F("TOURNAMENT RESULT"));
    oled.setTextColor(SSD1306_WHITE);

    oled.setCursor(4, 16); oled.printf("Total: %u pts", (unsigned)cupScore_);
    oled.setCursor(4, 26); oled.printf("Rank : %s", tournamentRankTitle(max(data_.bestScore3R, data_.bestScore5R)));
    oled.setCursor(4, 36); oled.printf("Reward: +%u XP", (unsigned)cupXpAwarded_);
    oled.drawFastHLine(0, 51, 128, SSD1306_WHITE);
    oled.setCursor(2, 54); oled.print(F("TAP or G5: Cup Hub"));
    oled.display();
    (void)nowMs;
    return 0;
  }

  SoundEngine*                       sfx_   = nullptr;
  EvolutionMod::EvolutionModule*     evo_   = nullptr;
  PersonalityMod::PersonalityModule* pers_  = nullptr;
  ProgressionMod::ProgressionModule* prog_  = nullptr;
  BossMod::BossModule*               boss_  = nullptr;
  WorldMod::WorldModule*             world_   = nullptr;
  CupCompleteCb                      cupCb_   = nullptr;
  SecretVaultCb                      vaultCb_ = nullptr;
  ArcadeStorage                      storage_;
  ArcadeBlob                         data_;

  HubView          view_             = AVIEW_HUB;
  uint8_t          sel_              = 0;
  uint8_t          top_              = 0;
  TournamentFormat activeFmt_        = TOURN_NONE;
  uint8_t          roundIdx_         = 0;
  uint8_t          roundCount_       = 0;
  GameId           roster1P_[5]      = {};
  Game2PId         roster2P_[3]      = {};
  uint16_t         cupScore_         = 0;
  uint16_t         lastRoundPts_     = 0;
  uint8_t          cupP1Wins_        = 0;
  uint8_t          cupP2Wins_        = 0;
  uint32_t         cupId_            = 0;
  uint32_t         cupStartMs_       = 0;
  bool             cupRewardClaimed_ = false;
  bool             cupNewRecord_     = false;
  uint16_t         cupXpAwarded_     = 0;
};

} // namespace ArcadeMod
