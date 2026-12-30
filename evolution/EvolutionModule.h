#pragma once
#include <Arduino.h>
#include <stdarg.h>
#include <time.h>
#include "EvolutionTypes.h"
#include "EvolutionStorage.h"

// ============================================================================
// evolution/EvolutionModule.h
// DeskBuddy Evolution Core (Phase 1) + Evolution Ascension & Paths (Phase 8).
//
// Responsibilities:
//   - Deterministic XP -> Level -> Stage progression (Baby -> Buddy -> Elite)
//   - Milestone-based Evolution Ascension (Awakened -> Overclock ->
//     Transcendent -> Celestial -> Eternal) with exact-once rank rewards
//   - Optional switchable Evolution Paths (Guardian / Explorer / Champion /
//     Dreamer) with 10s anti-spam debounce and ZERO Evolution resets
//   - Isolated, rate-limited v1->v2 NVS persistence via EvolutionStorage
//   - Zero heap allocations; safe to read snapshot() at 60 FPS!
// ============================================================================

namespace EvolutionMod {

class EvolutionModule {
public:
  using LevelUpCb    = void (*)(uint16_t newLevel, EvolutionStage newStage, bool stageEvolved);
  using AscensionCb  = void (*)(AscensionRank newRank);
  using PathSwitchCb = void (*)(EvolutionPath newPath, uint32_t nowMs);

  static constexpr uint16_t MAX_LEVEL          = 99;
  static constexpr uint32_t MAX_TOTAL_XP       = 999999UL;
  static constexpr uint32_t PATH_SWITCH_CD_MS  = 10000UL;

  void begin() {
    EvolutionStorage::PersistedData loaded;
    storage_.load(loaded);
    totalXp_          = min<uint32_t>(loaded.totalXp, MAX_TOTAL_XP);
    ascension_        = (AscensionRank)min<uint8_t>(loaded.ascension, (uint8_t)ASC_ETERNAL);
    path_             = (EvolutionPath)min<uint8_t>(loaded.path, (uint8_t)(PATH_COUNT - 1));
    ascRewardMask_    = loaded.ascRewardMask;
    pathsVisitedMask_ = loaded.pathsVisitedMask;
    ascMilestoneMask_ = loaded.ascMilestoneMask;
    pathSwitches_     = loaded.pathSwitches;
    memcpy(ascDay_, loaded.ascDay, sizeof(ascDay_));

    recomputeProgression();
    syncStorage(millis());
    Serial.printf("[EVO] Loaded: stage=%s asc=%s path=%s lvl=%u xp=%lu (%lu/%lu, %u%%)\n",
                  stageName(stage_), ascensionName(ascension_), pathName(path_),
                  (unsigned)level_, (unsigned long)totalXp_,
                  (unsigned long)xpIntoLevel_, (unsigned long)xpForNextLevel_,
                  (unsigned)progressPct_);
  }

  void setLevelUpCallback(LevelUpCb cb)       { levelUpCb_ = cb; }
  void setAscensionCallback(AscensionCb cb)   { ascensionCb_ = cb; }
  void setPathSwitchCallback(PathSwitchCb cb) { pathSwitchCb_ = cb; }

  void awardEvent(XpEvent evt, uint32_t nowMs) {
    uint16_t pts = defaultXpForEvent(evt);
    if (pts > 0) awardXp(pts, xpEventName(evt), nowMs);
  }

  void awardXp(uint32_t amount, const char* source, uint32_t nowMs) {
    if (amount == 0) return;

    uint16_t       prevLvl   = level_;
    EvolutionStage prevStage = stage_;

    uint32_t nextTotal = (totalXp_ > MAX_TOTAL_XP - amount) ? MAX_TOTAL_XP : (totalXp_ + amount);
    if (nextTotal == totalXp_) return;

    totalXp_ = nextTotal;
    recomputeProgression();
    syncStorage(nowMs);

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

  // Evaluate 10 non-farmable Ascension milestones & grant exact-once rank rewards
  void evaluateAscension(const AscensionInputs& in, uint32_t nowMs, bool allowCallback = true) {
    uint16_t nextMask = ascMilestoneMask_ | computeAscensionMilestoneMask(level_, in);
    uint8_t  mCount   = popcount16Evo(nextMask);
    AscensionRank targetRank = ascensionRankFor(level_, mCount);
    bool changed = (nextMask != ascMilestoneMask_);
    ascMilestoneMask_ = nextMask;

    uint32_t today = readLocalDayKey();
    if (targetRank > ascension_) {
      AscensionRank prev = ascension_;
      ascension_ = targetRank;
      changed    = true;
      for (uint8_t r = (uint8_t)prev + 1U; r <= (uint8_t)ascension_ && r < ASC_RANK_COUNT; r++) {
        if (today > 0 && ascDay_[r - 1] == 0) ascDay_[r - 1] = today;
      }
      Serial.printf("[EVO-ASC] ASCENDED! %s -> %s (lvl=%u, milestones=%u/%u)\n",
                    ascensionName(prev), ascensionName(ascension_),
                    (unsigned)level_, (unsigned)mCount, (unsigned)ASC_MILESTONE_COUNT);
      if (allowCallback && ascensionCb_) ascensionCb_(ascension_);
    }

    // Exact-once reward XP for each unlocked Ascension rank (bit set BEFORE XP award!)
    for (uint8_t r = 1; r <= (uint8_t)ascension_ && r < ASC_RANK_COUNT; r++) {
      uint8_t bit = (uint8_t)(1U << r);
      if ((ascRewardMask_ & bit) == 0) {
        ascRewardMask_ |= bit;
        changed = true;
        uint16_t rXp = ASCENSION_RANKS[r].rewardXp;
        if (rXp > 0) awardXp(rXp, ASCENSION_RANKS[r].name, nowMs);
      }
    }

    if (changed) syncStorage(nowMs);
  }

  // Switch Evolution Path cleanly without resetting Evolution/XP/Ascension!
  bool setPathStrict(int32_t rawPath, uint32_t nowMs, bool bypassCooldown = false) {
    if (!isValidPath(rawPath)) return false;
    // Paths unlock once Elite Bot or Awakened Form is reached (Unbound always allowed)
    if (rawPath != (int32_t)PATH_NONE && stage_ < EVO_ELITE && ascension_ < ASC_AWAKENED) {
      return false;
    }
    EvolutionPath target = (EvolutionPath)rawPath;
    if (target == path_) return true; // No-op (idempotent, zero NVS churn!)
    if (!bypassCooldown && lastPathSwitchMs_ != 0 && (uint32_t)(nowMs - lastPathSwitchMs_) < PATH_SWITCH_CD_MS) {
      return false;
    }
    path_ = target;
    lastPathSwitchMs_ = nowMs;
    if (target != PATH_NONE) {
      pathsVisitedMask_ |= (uint8_t)(1U << (uint8_t)target);
    }
    if (pathSwitches_ < 65000U) pathSwitches_++;
    syncStorage(nowMs);
    if (pathSwitchCb_ && target != PATH_NONE) pathSwitchCb_(target, nowMs);
    Serial.printf("[EVO-PATH] Switched Path -> %s (%s, switches=%u)\n",
                  pathName(path_), EVOLUTION_PATHS[(uint8_t)path_].focus, (unsigned)pathSwitches_);
    return true;
  }

  bool service(uint32_t nowMs)      { return storage_.service(nowMs); }
  bool flushIfDirty(uint32_t nowMs) { return storage_.flushIfDirty(nowMs); }

  EvolutionSnapshot snapshot() const {
    EvolutionSnapshot s;
    s.stage            = stage_;
    s.level            = level_;
    s.totalXp          = totalXp_;
    s.xpIntoLevel      = xpIntoLevel_;
    s.xpForNextLevel   = xpForNextLevel_;
    s.progressPct      = progressPct_;
    s.ascension        = ascension_;
    s.path             = path_;
    s.ascMilestoneMask = ascMilestoneMask_;
    s.ascMilestones    = popcount16Evo(ascMilestoneMask_);
    s.pathsVisitedMask = pathsVisitedMask_;
    s.pathSwitches     = pathSwitches_;
    s.dirty            = storage_.isDirty();
    s.nvsWriteCount    = storage_.writeCount();
    return s;
  }

  EvolutionStorage::PersistedData persistedData() const {
    EvolutionStorage::PersistedData d;
    d.totalXp          = totalXp_;
    d.level            = level_;
    d.stage            = (uint8_t)stage_;
    d.ascension        = (uint8_t)ascension_;
    d.path             = (uint8_t)path_;
    d.ascRewardMask    = ascRewardMask_;
    d.pathsVisitedMask = pathsVisitedMask_;
    d.ascMilestoneMask = ascMilestoneMask_;
    d.pathSwitches     = pathSwitches_;
    memcpy(d.ascDay, ascDay_, sizeof(ascDay_));
    return d;
  }

  EvolutionStage stage() const            { return stage_; }
  uint16_t       level() const            { return level_; }
  uint32_t       totalXp() const          { return totalXp_; }
  AscensionRank  ascension() const        { return ascension_; }
  EvolutionPath  path() const             { return path_; }
  bool           isPathUnlocked() const   { return stage_ >= EVO_ELITE || ascension_ >= ASC_AWAKENED; }
  uint8_t        ascMilestoneCount() const{ return popcount16Evo(ascMilestoneMask_); }
  uint32_t       ascensionDate(uint8_t rank1to5) const {
    return (rank1to5 >= 1 && rank1to5 <= 5) ? ascDay_[rank1to5 - 1] : 0;
  }

  // Compact fixed-buffer JSON for GET /api/evolution (zero heap!)
  int formatEvolutionJson(char* buf, size_t cap) const {
    EvolutionSnapshot s = snapshot();
    return snprintf(buf, cap,
      "{\"stg\":%u,\"stgName\":\"%s\",\"lvl\":%u,\"totXp\":%lu,\"xp\":%lu,\"next\":%lu,\"pct\":%u,"
      "\"asc\":%u,\"ascName\":\"%s\",\"ascTag\":\"%s\",\"ascGreet\":\"%s\","
      "\"path\":%u,\"pathName\":\"%s\",\"pathFocus\":\"%s\",\"pathPerk\":\"%s\","
      "\"pathUnl\":%s,\"pSeen\":%u,\"pSw\":%u,"
      "\"mCnt\":%u,\"mTot\":%u,\"mMask\":%u,"
      "\"aDt\":[%lu,%lu,%lu,%lu,%lu]}",
      (unsigned)s.stage, stageName(s.stage), (unsigned)s.level,
      (unsigned long)s.totalXp, (unsigned long)s.xpIntoLevel,
      (unsigned long)s.xpForNextLevel, (unsigned)s.progressPct,
      (unsigned)s.ascension, ascensionName(s.ascension), ascensionShort(s.ascension),
      ASCENSION_RANKS[(uint8_t)s.ascension].greeting,
      (unsigned)s.path, pathName(s.path),
      EVOLUTION_PATHS[(uint8_t)s.path].focus, EVOLUTION_PATHS[(uint8_t)s.path].rewardPerk,
      isPathUnlocked() ? "true" : "false", (unsigned)s.pathsVisitedMask, (unsigned)s.pathSwitches,
      (unsigned)s.ascMilestones, (unsigned)ASC_MILESTONE_COUNT, (unsigned)s.ascMilestoneMask,
      (unsigned long)ascDay_[0], (unsigned long)ascDay_[1], (unsigned long)ascDay_[2],
      (unsigned long)ascDay_[3], (unsigned long)ascDay_[4]
    );
  }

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
  static uint32_t readLocalDayKey() {
    struct tm ti;
    if (!getLocalTime(&ti, 0)) return 0;
    int y = ti.tm_year + 1900, m = ti.tm_mon + 1, d = ti.tm_mday;
    if (y < 2024 || y > 2099 || m < 1 || m > 12 || d < 1 || d > 31) return 0;
    return (uint32_t)y * 10000UL + (uint32_t)m * 100UL + (uint32_t)d;
  }

  void syncStorage(uint32_t nowMs) {
    storage_.markChanged(persistedData(), nowMs);
  }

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
  LevelUpCb        levelUpCb_        = nullptr;
  AscensionCb      ascensionCb_      = nullptr;
  PathSwitchCb     pathSwitchCb_     = nullptr;
  uint32_t         totalXp_          = 0;
  uint16_t         level_            = 1;
  EvolutionStage   stage_            = EVO_BABY;
  uint32_t         xpIntoLevel_      = 0;
  uint32_t         xpForNextLevel_   = 50;
  uint8_t          progressPct_      = 0;
  AscensionRank    ascension_        = ASC_NONE;
  EvolutionPath    path_             = PATH_NONE;
  uint8_t          ascRewardMask_    = 0;
  uint8_t          pathsVisitedMask_ = 0;
  uint16_t         ascMilestoneMask_ = 0;
  uint16_t         pathSwitches_     = 0;
  uint32_t         ascDay_[5]        = {0, 0, 0, 0, 0};
  uint32_t         lastPathSwitchMs_ = 0;
};

} // namespace EvolutionMod
