#pragma once
#include <Arduino.h>
#include <time.h>
#include "ProgressionTypes.h"
#include "ProgressionStorage.h"
#include "../evolution/EvolutionModule.h"
#include "../personality/PersonalityModule.h"

// ============================================================================
// progression/ProgressionModule.h
// DeskBuddy Evolution Phase 4 — 4-Tier Achievement Mastery & Daily Missions.
//
// Design Guarantees:
//   - All 14 achievements track 4 progressive tiers: Bronze, Silver, Gold, Platinum.
//   - Exact-once idempotent rewards per tier (4 unlock bits + 4 claim bits per ach).
//   - Modified game modes NEVER accidentally count toward normal game achievements.
//   - Centralized XP reward path exclusively via EvolutionModule::awardXp().
//   - Lossless v1/v2/v3/v4 -> v5 migration preserving all prior unlocks & dates.
//   - Zero heap allocations inside update/render paths; fixed-buffer JSON output.
// ============================================================================

namespace ProgressionMod {

class ProgressionModule {
public:
  using ToastCb           = void (*)(const char* title, const char* sub, uint16_t xp, bool isAchievement);
  using AchievementTierCb = void (*)(uint8_t achId, uint8_t tierRaw, uint32_t nowMs);

  void begin(EvolutionMod::EvolutionModule* evo, PersonalityMod::PersonalityModule* pers) {
    evo_  = evo;
    pers_ = pers;

    bool migrated = false;
    bool loaded   = storage_.load(data_, &migrated);
    if (!loaded || !missionsInitialized()) {
      uint32_t dk = 0;
      uint8_t  hr = 12;
      bool validTime = readValidLocalTime(dk, hr);
      seedDailyMissions(validTime ? dk : 0);
      storage_.markChanged(data_, millis(), false);
    }

    // Sync Evolution level from real EvolutionModule (never duplicates Bronze XP!)
    if (evo_) {
      uint16_t lvl = evo_->level();
      if (lvl > data_.highestEvoLevel) {
        data_.highestEvoLevel = lvl;
        storage_.markChanged(data_, millis(), false);
      }
      evaluateAchievement(ACH_EVOLUTION, millis(), !migrated);
    }

    // Guarantee tierMask consistency on boot (no duplicate rewards!)
    reconcileTierFlags(millis(), false);

    Serial.printf("[PROG] Loaded v5: ach=%u/%u tiers=%u/%u plat=%u msn=%u/%u day=%lu games=%u wins=%u\n",
                  (unsigned)unlockedCount(), (unsigned)ACH_COUNT,
                  (unsigned)totalTiersUnlocked(), (unsigned)TOTAL_MASTERY_TIERS,
                  (unsigned)platinumCount(),
                  (unsigned)missionsCompletedCount(), (unsigned)DAILY_MISSION_SLOTS,
                  (unsigned long)data_.missionDayKey,
                  (unsigned)data_.gamesCompleted, (unsigned)data_.gamesWon);
  }

  // Called once after Boss, World, and Arcade modules finish loading so persisted
  // cross-module counters stay cleanly synchronized without duplicating storage!
  void syncExternalStats(uint16_t bossWins, uint8_t bossDefeatedMask,
                         uint16_t cupsCompleted, bool vaultOpen,
                         bool vaultChallengeDone, uint8_t worldSecretCount,
                         uint8_t modClearedCount, uint32_t nowMs) {
    bool changed = false;
    if (bossWins > data_.bossWins) { data_.bossWins = bossWins; changed = true; }
    if ((data_.bossUniqueMask | (bossDefeatedMask & 0x07U)) != data_.bossUniqueMask) {
      data_.bossUniqueMask |= (bossDefeatedMask & 0x07U);
      changed = true;
    }
    if (cupsCompleted > data_.cupsCompleted) { data_.cupsCompleted = cupsCompleted; changed = true; }

    uint8_t vm = computeVaultMilestones(vaultOpen, vaultChallengeDone, worldSecretCount, modClearedCount);
    if (vm > data_.vaultMilestones) { data_.vaultMilestones = vm; changed = true; }

    if (evo_ && evo_->level() > data_.highestEvoLevel) {
      data_.highestEvoLevel = evo_->level();
      changed = true;
    }

    if (changed) {
      storage_.markChanged(data_, nowMs, false);
    }
    // Evaluate all achievements cleanly (idempotent: already-claimed tiers NEVER award again!)
    reconcileTierFlags(nowMs, true);
  }

  void setToastCallback(ToastCb cb) { toastCb_ = cb; }
  void setAchievementTierCallback(AchievementTierCb cb) { achTierCb_ = cb; }

  void service(uint32_t nowMs) {
    if (nowMs - lastTimePollMs_ >= 2000UL) {
      lastTimePollMs_ = nowMs;
      uint32_t dk = 0;
      uint8_t  hr = 12;
      if (readValidLocalTime(dk, hr)) {
        evaluateCalendarDay(dk, nowMs);
      }
      if (evo_ && evo_->level() > data_.highestEvoLevel) {
        data_.highestEvoLevel = evo_->level();
        storage_.markChanged(data_, nowMs, false);
        evaluateAchievement(ACH_EVOLUTION, nowMs, true);
      }
    }
    storage_.service(nowMs);
  }

  bool flushIfDirty(uint32_t nowMs) { return storage_.flushIfDirty(nowMs); }

  // ==========================================================================
  // Real Event Hooks (called from existing DeskBuddy systems)
  // ==========================================================================

  void onFeatureUsed(FeatureCat feat, uint32_t nowMs) {
    if ((uint8_t)feat >= FEAT_COUNT) return;
    uint16_t bit = (uint16_t)(1U << (uint8_t)feat);
    if ((data_.featuresMask & bit) == 0) {
      data_.featuresMask |= bit;
      storage_.markChanged(data_, nowMs, false);
      evaluateAchievement(ACH_COLLECTOR, nowMs, true);
    }
    checkNightOwlIfValidTime(nowMs);
  }

  void onToolUsed(uint8_t toolId, uint32_t nowMs) {
    onFeatureUsed(FEAT_TOOLS, nowMs);
    if (toolId < 9) {
      uint32_t expBit = 1UL << (19U + toolId);
      if ((data_.explorerMask & expBit) == 0) {
        data_.explorerMask |= expBit;
        storage_.markChanged(data_, nowMs, false);
        evaluateAchievement(ACH_EXPLORER, nowMs, true);
      }
      uint16_t dayBit = (uint16_t)(1U << toolId);
      if ((data_.dailyToolsMask & dayBit) == 0) {
        data_.dailyToolsMask |= dayBit;
        advanceMissionByTemplate(MSN_2_DIFF_TOOLS, 1, nowMs);
        storage_.markChanged(data_, nowMs, false);
      }
    }
  }

  void onGameStarted(bool is2P, uint8_t gameId, uint32_t nowMs) {
    onFeatureUsed(FEAT_GAMES, nowMs);
    uint8_t slot = is2P ? (uint8_t)(11U + (gameId % 8U)) : (uint8_t)(gameId % 11U);
    if (slot < 19) {
      uint32_t bit = 1UL << slot;
      if ((data_.explorerMask & bit) == 0) {
        data_.explorerMask |= bit;
        storage_.markChanged(data_, nowMs, false);
        evaluateAchievement(ACH_EXPLORER, nowMs, true);
      }
      if ((data_.dailyGamesMask & bit) == 0) {
        data_.dailyGamesMask |= bit;
        advanceMissionByTemplate(MSN_2_DIFF_GAMES, 1, nowMs);
        storage_.markChanged(data_, nowMs, false);
      }
    }
  }

  // Modified game runs (isModifiedMode == true) NEVER accidentally inflate normal
  // First Victory / Game Addict / Perfect Reflex achievements!
  void onGameCompleted(bool is2P, uint8_t gameId, bool won, bool newBest,
                       bool perfectReflex, uint32_t nowMs, bool isModifiedMode = false) {
    onGameStarted(is2P, gameId, nowMs);

    if (!isModifiedMode) {
      if (data_.gamesCompleted < 65000U) data_.gamesCompleted++;
      if (won && data_.gamesWon < 65000U) data_.gamesWon++;
      if (perfectReflex && data_.perfectReflexCount < 65000U) data_.perfectReflexCount++;
      storage_.markChanged(data_, nowMs, false);

      if (won) evaluateAchievement(ACH_FIRST_VICTORY, nowMs, true);
      evaluateAchievement(ACH_GAME_ADDICT, nowMs, true);
      if (perfectReflex) evaluateAchievement(ACH_PERFECT_REFLEX, nowMs, true);
    }

    // Daily missions still count played/won sessions cleanly
    advanceMissionByTemplate(MSN_PLAY_3_GAMES, 1, nowMs);
    if (won) advanceMissionByTemplate(MSN_WIN_2_GAMES, 1, nowMs);
    if (newBest || (is2P && won)) advanceMissionByTemplate(MSN_BEAT_SCORE, 1, nowMs);
  }

  void onFocusSessionCompleted(uint32_t nowMs) {
    onFeatureUsed(FEAT_POMODORO, nowMs);
    if (data_.focusCompleted < 65000U) data_.focusCompleted++;
    storage_.markChanged(data_, nowMs, false);

    evaluateAchievement(ACH_FOCUS_MASTER, nowMs, true);
    advanceMissionByTemplate(MSN_FOCUS_1, 1, nowMs);
  }

  void onPetInteraction(uint32_t nowMs) {
    advanceMissionByTemplate(MSN_INTERACT_6, 1, nowMs);
    checkNightOwlIfValidTime(nowMs);
  }

  void onEvolutionStageTransition(EvolutionMod::EvolutionStage newStage, uint32_t nowMs) {
    uint16_t minLvl = (newStage >= EvolutionMod::EVO_ELITE) ? 8U :
                      ((newStage >= EvolutionMod::EVO_BUDDY) ? 4U : 1U);
    uint16_t curLvl = evo_ ? evo_->level() : minLvl;
    uint16_t best   = max(curLvl, minLvl);
    if (best > data_.highestEvoLevel) {
      data_.highestEvoLevel = best;
      storage_.markChanged(data_, nowMs, false);
    }
    evaluateAchievement(ACH_EVOLUTION, nowMs, true);
  }

  // Anti-spam gated (30s cooldown after first unlock) so rapid re-taps can't farm Winter tiers!
  void onWinterSceneDiscovered(uint32_t nowMs, bool bypassCooldown = false) {
    bool firstTime = (data_.winterVisits == 0);
    if (!firstTime && !bypassCooldown && (uint32_t)(nowMs - lastWinterCountMs_) < 30000UL) {
      return;
    }
    lastWinterCountMs_ = nowMs;
    if (data_.winterVisits < 65000U) data_.winterVisits++;
    storage_.markChanged(data_, nowMs, false);
    evaluateAchievement(ACH_WINTER_FRIEND, nowMs, true);
  }

  void onSecretEventWitnessed(uint32_t nowMs) {
    if (data_.secretsWitnessed < 65000U) data_.secretsWitnessed++;
    storage_.markChanged(data_, nowMs, false);
    evaluateAchievement(ACH_SECRET_SPOTTER, nowMs, true);
  }

  void onBossDefeated(uint8_t bossIdx, bool allDefeated, uint32_t nowMs) {
    onFeatureUsed(FEAT_GAMES, nowMs);
    if (bossIdx < 3) data_.bossUniqueMask |= (uint8_t)(1U << bossIdx);
    if (allDefeated) data_.bossUniqueMask = 0x07;
    if (data_.bossWins < 65000U) data_.bossWins++;
    storage_.markChanged(data_, nowMs, false);

    advanceMissionByTemplate(MSN_PLAY_3_GAMES, 1, nowMs);
    advanceMissionByTemplate(MSN_WIN_2_GAMES, 1, nowMs);

    evaluateAchievement(ACH_BOSS_SLAYER, nowMs, true);
    evaluateAchievement(ACH_DESK_LEGEND, nowMs, true);
  }

  void onTournamentCompleted(uint32_t nowMs) {
    onFeatureUsed(FEAT_GAMES, nowMs);
    if (data_.cupsCompleted < 65000U) data_.cupsCompleted++;
    storage_.markChanged(data_, nowMs, false);
    evaluateAchievement(ACH_CUP_CHAMPION, nowMs, true);
  }

  void onSecretRoomDiscovered(uint32_t nowMs) {
    if (data_.vaultMilestones < 1) {
      data_.vaultMilestones = 1;
      storage_.markChanged(data_, nowMs, false);
    }
    evaluateAchievement(ACH_SECRET_FOUND, nowMs, true);
  }

  void onVaultMilestoneUpdated(bool vaultOpen, bool challengeDone,
                               uint8_t worldSecrets, uint8_t modClearedCount, uint32_t nowMs) {
    uint8_t vm = computeVaultMilestones(vaultOpen, challengeDone, worldSecrets, modClearedCount);
    if (vm > data_.vaultMilestones) {
      data_.vaultMilestones = vm;
      storage_.markChanged(data_, nowMs, false);
      evaluateAchievement(ACH_SECRET_FOUND, nowMs, true);
    }
  }

  // Time-safe explicit date/time test hooks
  bool testApplyCalendarDay(uint32_t candidateDayKey, bool validTime, uint32_t nowMs) {
    if (!validTime || candidateDayKey < 20240101UL || candidateDayKey > 20991231UL) {
      Serial.println(F("[PROG-TIME] Ignored invalid time -> missions preserved"));
      return false;
    }
    return evaluateCalendarDay(candidateDayKey, nowMs, true);
  }

  bool testNightOwlAt(uint32_t dayKey, uint8_t hour, bool validTime, uint32_t nowMs) {
    if (!validTime || dayKey < 20240101UL) return false;
    return recordNightOwlDay(dayKey, hour, nowMs);
  }

  // ==========================================================================
  // 4-Tier Read-Only Queries & Compact Fixed-Buffer JSON Serializer
  // ==========================================================================

  AchievementTier tierOf(AchievementId id) const {
    uint8_t idx = (uint8_t)id;
    if (idx >= ACH_COUNT) return TIER_NONE;
    uint8_t m = data_.tierMask[idx] & 0x0FU;
    if (m & 0x08U) return TIER_PLATINUM;
    if (m & 0x04U) return TIER_GOLD;
    if (m & 0x02U) return TIER_SILVER;
    if (m & 0x01U) return TIER_BRONZE;
    return TIER_NONE;
  }

  bool isTierUnlocked(AchievementId id, AchievementTier tier) const {
    if ((uint8_t)id >= ACH_COUNT || tier == TIER_NONE || (uint8_t)tier > TIER_COUNT) return false;
    return (data_.tierMask[(uint8_t)id] & (1U << ((uint8_t)tier - 1U))) != 0;
  }

  bool isTierRewardClaimed(AchievementId id, AchievementTier tier) const {
    if ((uint8_t)id >= ACH_COUNT || tier == TIER_NONE || (uint8_t)tier > TIER_COUNT) return false;
    return (data_.tierMask[(uint8_t)id] & (1U << (3U + (uint8_t)tier))) != 0;
  }

  bool isUnlocked(AchievementId id) const {
    return tierOf(id) >= TIER_BRONZE;
  }

  uint32_t unlockDate(AchievementId id) const {
    return ((uint8_t)id < ACH_COUNT) ? data_.unlockDay[(uint8_t)id] : 0;
  }

  uint16_t currentProgressFor(AchievementId id) const {
    switch (id) {
      case ACH_FIRST_VICTORY:  return data_.gamesWon;
      case ACH_GAME_ADDICT:    return data_.gamesCompleted;
      case ACH_FOCUS_MASTER:   return data_.focusCompleted;
      case ACH_PERFECT_REFLEX: return data_.perfectReflexCount;
      case ACH_NIGHT_OWL:      return data_.nightOwlDays;
      case ACH_COLLECTOR:      return popcount32(data_.featuresMask);
      case ACH_EVOLUTION: {
        uint16_t lvl = evo_ ? evo_->level() : 1;
        return max(lvl, data_.highestEvoLevel);
      }
      case ACH_EXPLORER:       return popcount32(data_.explorerMask);
      case ACH_WINTER_FRIEND:  return data_.winterVisits;
      case ACH_SECRET_SPOTTER: return data_.secretsWitnessed;
      case ACH_BOSS_SLAYER:    return data_.bossWins;
      case ACH_DESK_LEGEND: {
        uint8_t uniq = popcount32(data_.bossUniqueMask & 0x07U);
        if (uniq < 3) return uniq; // Bronze strictly requires all 3 unique bosses!
        return max<uint16_t>(3U, data_.bossWins);
      }
      case ACH_CUP_CHAMPION:   return data_.cupsCompleted;
      case ACH_SECRET_FOUND:   return data_.vaultMilestones;
      default:                 return 0;
    }
  }

  AchievementProgressView progressView(AchievementId id) const {
    AchievementProgressView v;
    if ((uint8_t)id >= ACH_COUNT) return v;
    const AchievementDef& def = ACHIEVEMENT_DEFS[(uint8_t)id];
    v.tier       = tierOf(id);
    v.current    = currentProgressFor(id);
    v.isPlatinum = (v.tier == TIER_PLATINUM);

    if (v.isPlatinum) {
      v.nextTarget = def.thresholds[3];
      v.tierPct    = 100;
      v.overallPct = 100;
      return v;
    }

    uint8_t  nextIdx   = (uint8_t)v.tier; // 0=Bronze, 1=Silver, 2=Gold, 3=Platinum
    uint16_t prevTh    = (nextIdx == 0) ? 0U : def.thresholds[nextIdx - 1];
    uint16_t nextTh    = def.thresholds[nextIdx];
    v.nextTarget       = nextTh;

    uint16_t span      = (nextTh > prevTh) ? (nextTh - prevTh) : 1U;
    uint16_t gained    = (v.current > prevTh) ? (v.current - prevTh) : 0U;
    uint8_t  segPct    = (uint8_t)min<uint32_t>(100UL, ((uint32_t)gained * 100UL) / span);
    v.tierPct          = segPct;
    v.overallPct       = (uint8_t)min<uint16_t>(100U, (uint16_t)nextIdx * 25U + (segPct / 4U));
    return v;
  }

  uint8_t unlockedCount() const {
    uint8_t c = 0;
    for (uint8_t i = 0; i < ACH_COUNT; i++) {
      if (tierOf((AchievementId)i) >= TIER_BRONZE) c++;
    }
    return c;
  }

  uint8_t totalTiersUnlocked() const {
    uint8_t c = 0;
    for (uint8_t i = 0; i < ACH_COUNT; i++) {
      c += popcount32(data_.tierMask[i] & 0x0FU);
    }
    return c;
  }

  uint8_t platinumCount() const {
    uint8_t c = 0;
    for (uint8_t i = 0; i < ACH_COUNT; i++) {
      if (tierOf((AchievementId)i) == TIER_PLATINUM) c++;
    }
    return c;
  }

  uint8_t overallMasteryPct() const {
    return (uint8_t)(((uint32_t)totalTiersUnlocked() * 100UL) / TOTAL_MASTERY_TIERS);
  }

  uint8_t missionsCompletedCount() const {
    uint8_t c = 0;
    for (uint8_t i = 0; i < DAILY_MISSION_SLOTS; i++) {
      if (data_.missions[i].completed) c++;
    }
    return c;
  }

  const ActiveMission& missionSlot(uint8_t slot) const {
    return data_.missions[slot % DAILY_MISSION_SLOTS];
  }

  static const MissionDef& missionDefFor(uint8_t templateId) {
    return MISSION_DEFS[templateId % MISSION_POOL_COUNT];
  }

  ProgressionSnapshot snapshot() const {
    ProgressionSnapshot s;
    s.unlockedCount = unlockedCount();
    s.tiersUnlocked = totalTiersUnlocked();
    s.platinumCount = platinumCount();
    s.masteryPct    = overallMasteryPct();
    s.missionsDone  = missionsCompletedCount();
    s.missionDayKey = data_.missionDayKey;
    s.dirty         = storage_.isDirty();
    s.nvsWriteCount = storage_.writeCount();
    return s;
  }

  const ProgressionBlob& rawData() const { return data_; }

  // Fixed-buffer JSON serializer for GET /api/progression (zero dynamic String!)
  // Preserves ALL existing keys (day, achDone, achTotal, msnDone, ach[].i/n/d/u/xp/dt, msn[])
  // and adds 4-tier mastery fields (tiersDone, tiersTotal, platDone, masteryPct,
  // ach[].t, cur, nx, pc, th:[b,s,g,p], rx:[b,s,g,p], rt, art)!
  int formatProgressionJson(char* buf, size_t cap) const {
    size_t pos = 0;
    auto app = [&](const char* fmt, ...) {
      if (pos >= cap) return;
      va_list ap;
      va_start(ap, fmt);
      int w = vsnprintf(buf + pos, cap - pos, fmt, ap);
      va_end(ap);
      if (w > 0) pos += (size_t)w;
    };

    app("{\"day\":%lu,\"achDone\":%u,\"achTotal\":%u,\"tiersDone\":%u,\"tiersTotal\":%u,"
        "\"platDone\":%u,\"masteryPct\":%u,\"msnDone\":%u,\"ach\":[",
        (unsigned long)data_.missionDayKey,
        (unsigned)unlockedCount(), (unsigned)ACH_COUNT,
        (unsigned)totalTiersUnlocked(), (unsigned)TOTAL_MASTERY_TIERS,
        (unsigned)platinumCount(), (unsigned)overallMasteryPct(),
        (unsigned)missionsCompletedCount());

    for (uint8_t i = 0; i < ACH_COUNT; i++) {
      const AchievementDef&   d = ACHIEVEMENT_DEFS[i];
      AchievementProgressView v = progressView((AchievementId)i);
      app("%s{\"i\":%u,\"n\":\"%s\",\"d\":\"%s\",\"u\":%u,\"xp\":%u,\"dt\":%lu,"
          "\"t\":%u,\"cur\":%u,\"nx\":%u,\"pc\":%u,"
          "\"th\":[%u,%u,%u,%u],\"rx\":[%u,%u,%u,%u],\"rt\":\"%s\"}",
          (i > 0) ? "," : "", (unsigned)i, d.name, d.desc,
          (v.tier >= TIER_BRONZE) ? 1U : 0U,
          (unsigned)d.xpReward, (unsigned long)data_.unlockDay[i],
          (unsigned)v.tier, (unsigned)v.current, (unsigned)v.nextTarget, (unsigned)v.overallPct,
          (unsigned)d.thresholds[0], (unsigned)d.thresholds[1],
          (unsigned)d.thresholds[2], (unsigned)d.thresholds[3],
          (unsigned)d.tierXp[0], (unsigned)d.tierXp[1],
          (unsigned)d.tierXp[2], (unsigned)d.tierXp[3],
          d.platinumTitle);
    }

    app("],\"msn\":[");
    for (uint8_t i = 0; i < DAILY_MISSION_SLOTS; i++) {
      const ActiveMission& m = data_.missions[i];
      const MissionDef&    d = missionDefFor(m.templateId);
      app("%s{\"id\":%u,\"t\":\"%s\",\"d\":\"%s\",\"p\":%u,\"g\":%u,\"c\":%u,\"xp\":%u}",
          (i > 0) ? "," : "", (unsigned)m.templateId, d.title, d.desc,
          (unsigned)m.progress, (unsigned)d.target,
          (unsigned)(m.completed ? 1 : 0), (unsigned)d.xpReward);
    }
    app("]}");
    return (int)pos;
  }

  // Non-blocking OLED celebration toast query (never interrupts active gameplay!)
  bool            hasActiveToast(uint32_t nowMs) const { return nowMs < toastUntilMs_; }
  const char*     toastTitle() const                   { return toastTitle_; }
  const char*     toastSub()   const                   { return toastSub_; }
  AchievementTier toastTier()  const                   { return toastTier_; }

private:
  static uint8_t computeVaultMilestones(bool vaultOpen, bool challengeDone,
                                        uint8_t worldSecrets, uint8_t modClearedCount) {
    uint8_t m = 0;
    if (vaultOpen) m = 1;
    if (vaultOpen && (challengeDone || worldSecrets >= 3)) m = 2;
    if (vaultOpen && challengeDone && worldSecrets >= 5) m = 3;
    if (vaultOpen && challengeDone && worldSecrets >= 5 && modClearedCount >= 3) m = 4;
    return m;
  }

  void awardCentralXp(uint16_t xp, const char* reason, uint32_t nowMs) {
    if (xp == 0 || !evo_) return;
    evo_->awardXp(xp, reason, nowMs);
  }

  void triggerPresentation(const char* title, const char* sub, uint16_t xp,
                           bool isAchievement, AchievementTier tier, uint32_t nowMs) {
    strncpy(toastTitle_, title ? title : "", sizeof(toastTitle_) - 1);
    toastTitle_[sizeof(toastTitle_) - 1] = '\0';
    strncpy(toastSub_, sub ? sub : "", sizeof(toastSub_) - 1);
    toastSub_[sizeof(toastSub_) - 1] = '\0';
    toastTier_    = tier;
    toastUntilMs_ = nowMs + ((tier == TIER_PLATINUM) ? 3600UL : 2600UL);

    if (pers_) {
      PersonalityMod::PersonalityContext ctx = isAchievement
        ? ((tier >= TIER_GOLD) ? PersonalityMod::PCTX_MILESTONE_ACH : PersonalityMod::PCTX_GAME_HIGHSCORE)
        : PersonalityMod::PCTX_GAME_WIN;
      PersonalityMod::PersonalityReaction r = pers_->react(ctx, nowMs, false);
      pers_->queueHomeReaction(r);
    }
    if (toastCb_) toastCb_(toastTitle_, toastSub_, xp, isAchievement);
  }

  // Evaluates all 4 tiers in ascending order; each tier unlocks & awards XP EXACTLY ONCE!
  bool evaluateAchievement(AchievementId id, uint32_t nowMs, bool allowToast) {
    uint8_t idx = (uint8_t)id;
    if (idx >= ACH_COUNT) return false;

    const AchievementDef& def = ACHIEVEMENT_DEFS[idx];
    uint16_t cur = currentProgressFor(id);
    bool anyNew = false;

    for (uint8_t tIdx = 0; tIdx < TIER_COUNT; tIdx++) {
      if (cur < def.thresholds[tIdx]) break; // Thresholds are strictly ascending

      uint8_t unlockBit = (uint8_t)(1U << tIdx);
      uint8_t claimBit  = (uint8_t)(1U << (4U + tIdx));
      AchievementTier tier = (AchievementTier)(tIdx + 1U);

      if ((data_.tierMask[idx] & unlockBit) == 0) {
        data_.tierMask[idx] |= unlockBit;
        data_.unlockedMask  |= (uint16_t)(1U << idx);
        uint32_t dk = 0; uint8_t hr = 0;
        if (readValidLocalTime(dk, hr)) data_.unlockDay[idx] = dk;
        anyNew = true;
      }

      if ((data_.tierMask[idx] & claimBit) == 0) {
        // Exact-once reward claim bit set BEFORE awarding XP (guards against recursion!)
        data_.tierMask[idx] |= claimBit;
        uint16_t xp = def.tierXp[tIdx];
        storage_.markChanged(data_, nowMs, true);
        awardCentralXp(xp, def.name, nowMs);
        if (pers_) pers_->rememberMilestone(idx, nowMs);
        if (achTierCb_) achTierCb_(idx, (uint8_t)tier, nowMs);

        Serial.printf("[ACH] TIER UP #%u '%s' -> %s (+%u XP, cur=%u/%u)\n",
                      (unsigned)idx, def.name, tierName(tier), (unsigned)xp,
                      (unsigned)cur, (unsigned)def.thresholds[tIdx]);

        if (allowToast) {
          char sub[28];
          if (tier == TIER_PLATINUM) {
            snprintf(sub, sizeof(sub), "PLATINUM! +%uXP", (unsigned)xp);
          } else {
            snprintf(sub, sizeof(sub), "%s! +%u XP", tierName(tier), (unsigned)xp);
          }
          triggerPresentation(def.name, sub, xp, true, tier, nowMs);
        }
        anyNew = true;
      }
    }
    return anyNew;
  }

  void reconcileTierFlags(uint32_t nowMs, bool allowToast) {
    for (uint8_t i = 0; i < ACH_COUNT; i++) {
      // Ensure unlockedMask mirror always stays synced with tierMask
      if ((data_.tierMask[i] & 0x0FU) != 0) {
        data_.unlockedMask |= (uint16_t)(1U << i);
      }
      evaluateAchievement((AchievementId)i, nowMs, allowToast);
    }
  }

  void advanceMissionByTemplate(MissionTemplateId tpl, uint8_t delta, uint32_t nowMs) {
    if (delta == 0) return;
    for (uint8_t i = 0; i < DAILY_MISSION_SLOTS; i++) {
      ActiveMission& m = data_.missions[i];
      if (m.templateId != (uint8_t)tpl || m.completed) continue;

      const MissionDef& def = missionDefFor(m.templateId);
      uint8_t prev = m.progress;
      uint16_t sum = (uint16_t)m.progress + (uint16_t)delta;
      m.progress   = (sum >= def.target) ? def.target : (uint8_t)sum;

      if (m.progress != prev) {
        bool justDone = (m.progress >= def.target);
        if (justDone) {
          m.completed = 1;
          storage_.markChanged(data_, nowMs, true);
          awardCentralXp(def.xpReward, def.title, nowMs);

          char sub[28];
          snprintf(sub, sizeof(sub), "MISSION +%u XP!", (unsigned)def.xpReward);
          triggerPresentation(def.title, sub, def.xpReward, false, TIER_NONE, nowMs);

          Serial.printf("[MSN] COMPLETED slot=%u '%s' (%u/%u, +%u XP)\n",
                        (unsigned)i, def.title, (unsigned)m.progress,
                        (unsigned)def.target, (unsigned)def.xpReward);
        } else {
          storage_.markChanged(data_, nowMs, false);
        }
      }
    }
  }

  static bool readValidLocalTime(uint32_t& dayKeyOut, uint8_t& hourOut) {
    struct tm ti;
    if (!getLocalTime(&ti, 0)) return false;
    int year = ti.tm_year + 1900;
    int mon  = ti.tm_mon + 1;
    int mday = ti.tm_mday;
    if (year < 2024 || year > 2099 || mon < 1 || mon > 12 || mday < 1 || mday > 31) return false;
    dayKeyOut = (uint32_t)year * 10000UL + (uint32_t)mon * 100UL + (uint32_t)mday;
    hourOut   = (uint8_t)ti.tm_hour;
    return true;
  }

  bool evaluateCalendarDay(uint32_t validDayKey, uint32_t nowMs, bool immediate = false) {
    if (data_.missionDayKey == 0) {
      data_.missionDayKey = validDayKey;
      storage_.markChanged(data_, nowMs, false);
      return false;
    }
    if (validDayKey <= data_.missionDayKey) {
      pendingNextDayKey_ = 0;
      return false;
    }
    if (!immediate) {
      if (pendingNextDayKey_ != validDayKey) {
        pendingNextDayKey_ = validDayKey;
        return false;
      }
    }
    pendingNextDayKey_ = 0;
    seedDailyMissions(validDayKey);
    storage_.markChanged(data_, nowMs, true);
    return true;
  }

  bool checkNightOwlIfValidTime(uint32_t nowMs) {
    uint32_t dk = 0; uint8_t hr = 12;
    if (!readValidLocalTime(dk, hr)) return false;
    return recordNightOwlDay(dk, hr, nowMs);
  }

  bool recordNightOwlDay(uint32_t dayKey, uint8_t hour, uint32_t nowMs) {
    bool isLate = (hour >= 22 || hour < 6);
    if (!isLate) return false;
    if (dayKey == data_.lastNightDayKey) return false;

    data_.lastNightDayKey = dayKey;
    if (data_.nightOwlDays < 255) data_.nightOwlDays++;
    storage_.markChanged(data_, nowMs, false);
    evaluateAchievement(ACH_NIGHT_OWL, nowMs, true);
    return true;
  }

  bool missionsInitialized() const {
    for (uint8_t i = 0; i < DAILY_MISSION_SLOTS; i++) {
      if (data_.missions[i].templateId >= MISSION_POOL_COUNT) return false;
    }
    return (data_.missions[0].templateId != data_.missions[1].templateId) &&
           (data_.missions[1].templateId != data_.missions[2].templateId) &&
           (data_.missions[0].templateId != data_.missions[2].templateId);
  }

  void seedDailyMissions(uint32_t dayKey) {
    data_.missionDayKey  = dayKey;
    data_.dailyGamesMask = 0;
    data_.dailyToolsMask = 0;
    uint32_t seed = (dayKey > 0) ? (dayKey * 2654435761UL) : 1337UL;
    uint8_t  used = 0;
    for (uint8_t s = 0; s < DAILY_MISSION_SLOTS; s++) {
      uint8_t pick = (uint8_t)((seed + s * 3U) % MISSION_POOL_COUNT);
      while ((used & (1U << pick)) != 0) pick = (uint8_t)((pick + 1U) % MISSION_POOL_COUNT);
      used |= (uint8_t)(1U << pick);
      data_.missions[s].templateId = pick;
      data_.missions[s].progress   = 0;
      data_.missions[s].completed  = 0;
      seed = seed * 1103515245UL + 12345UL;
    }
  }

  EvolutionMod::EvolutionModule*     evo_               = nullptr;
  PersonalityMod::PersonalityModule* pers_              = nullptr;
  ProgressionStorage                 storage_;
  ProgressionBlob                    data_;
  ToastCb                            toastCb_           = nullptr;
  AchievementTierCb                  achTierCb_         = nullptr;
  uint32_t                           lastTimePollMs_    = 0;
  uint32_t                           lastWinterCountMs_ = 0;
  uint32_t                           pendingNextDayKey_ = 0;
  char                               toastTitle_[24]    = "";
  char                               toastSub_[28]      = "";
  AchievementTier                    toastTier_         = TIER_NONE;
  uint32_t                           toastUntilMs_      = 0;
};

} // namespace ProgressionMod
