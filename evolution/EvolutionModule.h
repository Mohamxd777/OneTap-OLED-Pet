#pragma once
#include <Arduino.h>
#include "EvolutionTypes.h"
#include "EvolutionStorage.h"

// ============================================================================
// evolution/EvolutionModule.h
// DeskBuddy v1.0 Phase 1 — Evolution Core Engine.
//
// Responsibilities:
//   - Deterministic XP -> Level -> Stage progression (Baby -> Buddy -> Elite)
//   - Extensible XP event API (awardEvent / awardXp)
//   - Isolated, rate-limited NVS persistence via EvolutionStorage
//   - Zero heap allocations; safe to read snapshot() at 60 FPS!
// ============================================================================

namespace EvolutionMod {

class EvolutionModule {
public:
  using LevelUpCb = void (*)(uint16_t newLevel, EvolutionStage newStage, bool stageEvolved);

  static constexpr uint16_t MAX_LEVEL    = 99;
  static constexpr uint32_t MAX_TOTAL_XP = 999999UL;

  void begin() {
    EvolutionStorage::PersistedData loaded;
    storage_.load(loaded);
    totalXp_ = min<uint32_t>(loaded.totalXp, MAX_TOTAL_XP);
    recomputeProgression();
    EvolutionStorage::PersistedData norm{totalXp_, level_, (uint8_t)stage_};
    storage_.markChanged(norm, millis());
    Serial.printf("[EVO] Loaded: stage=%s lvl=%u xp=%lu (%lu/%lu, %u%%)\n",
                  stageName(stage_), (unsigned)level_, (unsigned long)totalXp_,
                  (unsigned long)xpIntoLevel_, (unsigned long)xpForNextLevel_,
                  (unsigned)progressPct_);
  }

  void setLevelUpCallback(LevelUpCb cb) { levelUpCb_ = cb; }

  void awardEvent(XpEvent evt, uint32_t nowMs) {
    uint16_t pts = defaultXpForEvent(evt);
    if (pts > 0) awardXp(pts, xpEventName(evt), nowMs);
  }

  void awardXp(uint32_t amount, const char* source, uint32_t nowMs) {
    if (amount == 0) return;

    uint16_t       prevLvl   = level_;
    EvolutionStage prevStage = stage_;

    uint32_t nextTotal = (totalXp_ + amount > MAX_TOTAL_XP) ? MAX_TOTAL_XP : (totalXp_ + amount);
    if (nextTotal == totalXp_) return;

    totalXp_ = nextTotal;
    recomputeProgression();

    EvolutionStorage::PersistedData d{totalXp_, level_, (uint8_t)stage_};
    storage_.markChanged(d, nowMs);

    Serial.printf("[EVO] +%lu XP (%s) -> %s Lvl %u (%lu/%lu)\n",
                  (unsigned long)amount, source ? source : "Event",
                  stageName(stage_), (unsigned)level_,
                  (unsigned long)xpIntoLevel_, (unsigned long)xpForNextLevel_);

    if (level_ > prevLvl) {
      bool evolved = (stage_ != prevStage);
      Serial.printf("[EVO] LEVEL UP! Lvl %u -> %u%s\n",
                    (unsigned)prevLvl, (unsigned)level_,
                    evolved ? " [STAGE EVOLVED!]" : "");
      if (levelUpCb_) levelUpCb_(level_, stage_, evolved);
    }
  }

  bool service(uint32_t nowMs) {
    return storage_.service(nowMs);
  }

  bool flushIfDirty(uint32_t nowMs) {
    return storage_.flushIfDirty(nowMs);
  }

  EvolutionSnapshot snapshot() const {
    EvolutionSnapshot s;
    s.stage          = stage_;
    s.level          = level_;
    s.totalXp        = totalXp_;
    s.xpIntoLevel    = xpIntoLevel_;
    s.xpForNextLevel = xpForNextLevel_;
    s.progressPct    = progressPct_;
    s.dirty          = storage_.isDirty();
    s.nvsWriteCount  = storage_.writeCount();
    return s;
  }

  EvolutionStage stage() const { return stage_; }
  uint16_t       level() const { return level_; }
  uint32_t       totalXp() const { return totalXp_; }

  static uint32_t xpCostForLevel(uint16_t lvl) {
    if (lvl < 1) lvl = 1;
    return 50UL + (uint32_t)(lvl - 1) * 25UL;
  }

  static EvolutionStage stageForLevel(uint16_t lvl) {
    if (lvl >= 10) return EVO_ELITE;
    if (lvl >= 5)  return EVO_BUDDY;
    return EVO_BABY;
  }

private:
  void recomputeProgression() {
    uint32_t rem = totalXp_;
    uint16_t lvl = 1;
    while (lvl < MAX_LEVEL) {
      uint32_t cost = xpCostForLevel(lvl);
      if (rem >= cost) {
        rem -= cost;
        lvl++;
      } else {
        break;
      }
    }
    level_          = lvl;
    stage_          = stageForLevel(lvl);
    xpForNextLevel_ = xpCostForLevel(lvl);
    xpIntoLevel_    = (lvl >= MAX_LEVEL) ? xpForNextLevel_ : rem;
    progressPct_    = (xpForNextLevel_ > 0)
                        ? (uint8_t)min<uint32_t>(100UL, (xpIntoLevel_ * 100UL) / xpForNextLevel_)
                        : 100;
  }

  EvolutionStorage storage_;
  LevelUpCb        levelUpCb_      = nullptr;
  uint32_t         totalXp_        = 0;
  uint16_t         level_          = 1;
  EvolutionStage   stage_          = EVO_BABY;
  uint32_t         xpIntoLevel_    = 0;
  uint32_t         xpForNextLevel_ = 50;
  uint8_t          progressPct_    = 0;
};

} // namespace EvolutionMod
