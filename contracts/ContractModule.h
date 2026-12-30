#pragma once
#include <Arduino.h>
#include <stdarg.h>
#include <time.h>
#include "ContractTypes.h"
#include "ContractStorage.h"
#include "../evolution/EvolutionModule.h"
#include "../timeline/TimelineModule.h"
#include "../sound.h"

// ============================================================================
// contracts/ContractModule.h
// DeskBuddy Evolution Phase 18 — Arcade Challenge Contracts Manager.
//
// Connects cleanly to existing GameSuite callbacks (onGame1PStart/Result),
// EvolutionModule (balanced XP only), and Phase 15 TimelineModule without
// duplicating Tournaments, Boss Battles, Modifiers, or Achievements!
// ============================================================================

namespace ContractMod {

class ContractModule {
public:
  void begin(EvolutionMod::EvolutionModule* evo,
             TimelineMod::TimelineModule* timeline,
             SoundEngine* sfx) {
    evo_      = evo;
    timeline_ = timeline;
    sfx_      = sfx;

    bool migrated = false;
    bool loaded   = storage_.load(data_, &migrated);
    if (!loaded || !boardInitialized()) {
      uint32_t seed = (uint32_t)ESP.getEfuseMac() ^ micros() ^ 0xC047A123UL;
      generateContractBoardInBlob(data_, readLocalDayKey(), seed);
      storage_.markChanged(data_, millis(), false);
    }

    Serial.printf("[CONTRACTS] Loaded v%u: done=%lu master=%u nextId=%lu slots=[#%lu:%s, #%lu:%s, #%lu:%s]%s\n",
                  (unsigned)data_.version, (unsigned long)data_.totalCompleted,
                  (unsigned)data_.masterCleared, (unsigned long)data_.nextContractId,
                  (unsigned long)data_.slots[0].contractId, contractGameName(data_.slots[0].gameId),
                  (unsigned long)data_.slots[1].contractId, contractGameName(data_.slots[1].gameId),
                  (unsigned long)data_.slots[2].contractId, contractGameName(data_.slots[2].gameId),
                  migrated ? " [MIGRATED]" : "");
  }

  void service(uint32_t nowMs)      { storage_.service(nowMs); }
  bool flushIfDirty(uint32_t nowMs) { return storage_.flushIfDirty(nowMs); }

  // Called directly from existing onGame1PStart() callback (tracks valid session & attempts!)
  void onGameStarted(uint8_t gameId, uint8_t activeMod, uint32_t nowMs) {
    if (onSessionStartInBlob(data_, session_, gameId, activeMod, nowMs)) {
      storage_.markChanged(data_, nowMs, false);
    }
  }

  // Called directly from existing onGame1PResult() callback (strict validation & exact-once XP!)
  ContractEvalResult onGameFinished(uint8_t gameId, int score, bool won, uint8_t usedMod, uint32_t nowMs) {
    ContractEvalResult res = onSessionFinishInBlob(data_, session_, gameId, score, won, usedMod, nowMs);
    if (res.blobChanged) {
      storage_.markChanged(data_, nowMs, res.completedCount > 0);
    }
    if (res.completedCount > 0) {
      if (evo_ && res.xpAwarded > 0) {
        evo_->awardXp(res.xpAwarded, "ArcadeContract", nowMs);
      }
      if (timeline_) {
        timeline_->onContractCompleted(res.masterCleared, nowMs);
      }
      if (sfx_) sfx_->play(SFX_WIN);
      Serial.printf("[CONTRACTS] COMPLETED %u contract(s)! +%u XP (total=%lu, master=%u)\n",
                    (unsigned)res.completedCount, (unsigned)res.xpAwarded,
                    (unsigned long)data_.totalCompleted, (unsigned)data_.masterCleared);
    }
    return res;
  }

  // Refresh the 3-slot board (only allowed if at least 1 slot is completed/expired, OR forced by user)
  bool refreshBoard(uint32_t nowMs, bool force = false) {
    if (!force && !hasFinishedOrExpiredSlot()) return false;
    uint32_t entropy = micros() ^ nowMs ^ (data_.totalCompleted * 97UL);
    generateContractBoardInBlob(data_, readLocalDayKey(), entropy);
    storage_.markChanged(data_, nowMs, true);
    if (sfx_) sfx_->play(SFX_MENU_SELECT);
    Serial.printf("[CONTRACTS] New board: #%lu(%s), #%lu(%s), #%lu(%s)\n",
                  (unsigned long)data_.slots[0].contractId, contractGameName(data_.slots[0].gameId),
                  (unsigned long)data_.slots[1].contractId, contractGameName(data_.slots[1].gameId),
                  (unsigned long)data_.slots[2].contractId, contractGameName(data_.slots[2].gameId));
    return true;
  }

  const ChallengeContract& slot(uint8_t idx) const {
    return data_.slots[idx % CONTRACT_SLOTS];
  }

  bool hasFinishedOrExpiredSlot() const {
    for (uint8_t i = 0; i < CONTRACT_SLOTS; i++) {
      if (data_.slots[i].state != CSTATE_ACTIVE) return true;
    }
    return false;
  }

  ContractSnapshot snapshot() const {
    ContractSnapshot s;
    for (uint8_t i = 0; i < CONTRACT_SLOTS; i++) {
      if      (data_.slots[i].state == CSTATE_ACTIVE)    s.activeCount++;
      else if (data_.slots[i].state == CSTATE_COMPLETED) s.completedInBoard++;
      else                                               s.expiredInBoard++;
    }
    s.totalCompleted = data_.totalCompleted;
    s.masterCleared  = data_.masterCleared;
    s.nextContractId = data_.nextContractId;
    s.dirty          = storage_.isDirty();
    s.nvsWriteCount  = storage_.writeCount();
    return s;
  }

  const ContractBlob& rawData() const { return data_; }

  // Fixed-buffer JSON prepared for Phase 23 GET /api/contracts (zero heap!)
  int formatContractsJson(char* buf, size_t cap) const {
    ContractSnapshot s = snapshot();
    size_t pos = 0;
    auto app = [&](const char* fmt, ...) {
      if (pos >= cap) return;
      va_list ap;
      va_start(ap, fmt);
      int w = vsnprintf(buf + pos, cap - pos, fmt, ap);
      va_end(ap);
      if (w > 0) pos += (size_t)w;
    };

    app("{\"v\":%u,\"done\":%lu,\"mst\":%u,\"act\":%u,\"slots\":[",
        (unsigned)data_.version, (unsigned long)s.totalCompleted,
        (unsigned)s.masterCleared, (unsigned)s.activeCount);

    for (uint8_t i = 0; i < CONTRACT_SLOTS; i++) {
      const ChallengeContract& c = data_.slots[i];
      app("%s{\"id\":%lu,\"g\":%u,\"gName\":\"%s\",\"obj\":%u,\"oName\":\"%s\","
          "\"diff\":%u,\"dName\":\"%s\",\"mod\":%u,\"mName\":\"%s\","
          "\"tgt\":%u,\"best\":%u,\"xp\":%u,\"att\":%u,\"maxA\":%u,\"st\":\"%s\"}",
          (i > 0) ? "," : "",
          (unsigned long)c.contractId, (unsigned)c.gameId, contractGameName(c.gameId),
          (unsigned)c.objective, objectiveName((ContractObjective)c.objective),
          (unsigned)c.difficulty, difficultyName((ContractDifficulty)c.difficulty),
          (unsigned)c.requiredMod, contractModName(c.requiredMod),
          (unsigned)c.targetVal, (unsigned)c.bestProgress, (unsigned)c.rewardXp,
          (unsigned)c.attemptsUsed, (unsigned)c.maxAttempts,
          stateName((ContractState)c.state));
    }
    app("]}");
    return (int)pos;
  }

private:
  bool boardInitialized() const {
    for (uint8_t i = 0; i < CONTRACT_SLOTS; i++) {
      if (!validateContract(data_.slots[i])) return false;
    }
    return true;
  }

  static uint32_t readLocalDayKey() {
    struct tm ti;
    if (!getLocalTime(&ti, 0)) return 0;
    int y = ti.tm_year + 1900, m = ti.tm_mon + 1, d = ti.tm_mday;
    if (y < 2024 || y > 2099 || m < 1 || m > 12 || d < 1 || d > 31) return 0;
    return (uint32_t)y * 10000UL + (uint32_t)m * 100UL + (uint32_t)d;
  }

  EvolutionMod::EvolutionModule* evo_      = nullptr;
  TimelineMod::TimelineModule*   timeline_ = nullptr;
  SoundEngine*                   sfx_      = nullptr;
  ContractStorage                storage_;
  ContractBlob                   data_;
  ActiveGameSession              session_;
};

} // namespace ContractMod
