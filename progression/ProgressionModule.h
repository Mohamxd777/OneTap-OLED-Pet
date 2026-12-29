#pragma once
#include <Arduino.h>
#include <time.h>
#include "ProgressionTypes.h"
#include "ProgressionStorage.h"
#include "../evolution/EvolutionModule.h"
#include "../personality/PersonalityModule.h"

// ============================================================================
// progression/ProgressionModule.h
// DeskBuddy v1.0 Phase 3 — Achievements & Daily Missions Core Engine.
//
// Design Guarantees:
//   - All 8 achievements + 3 daily mission slots tracked locally on ESP32-C3.
//   - Idempotent unlocks & completions (zero duplicate XP on repeats/reboots).
//   - Centralized XP reward path exclusively via EvolutionModule::awardXp().
//   - Personality affects visual/audio presentation ONLY (never targets/XP).
//   - Safe local-calendar daily reset (Cairo time): invalid/unsynced time
//     NEVER resets missions; reboots on same day NEVER reset missions.
//   - Zero heap allocations inside update/render paths.
// ============================================================================

namespace ProgressionMod {

class ProgressionModule {
public:
  using ToastCb = void (*)(const char* title, const char* sub, uint16_t xp, bool isAchievement);

  void begin(EvolutionMod::EvolutionModule* evo, PersonalityMod::PersonalityModule* pers) {
    evo_  = evo;
    pers_ = pers;

    bool loaded = storage_.load(data_);
    if (!loaded || !missionsInitialized()) {
      // Seed 3 valid distinct missions immediately (even before first NTP sync)
      uint32_t dk = 0;
      uint8_t  hr = 12;
      bool validTime = readValidLocalTime(dk, hr);
      seedDailyMissions(validTime ? dk : 0);
      storage_.markChanged(data_, millis(), false);
    }

    Serial.printf("[PROG] Loaded: ach=%u/%u msn=%u/%u day=%lu games=%u wins=%u focus=%u\n",
                  (unsigned)unlockedCount(), (unsigned)ACH_COUNT,
                  (unsigned)missionsCompletedCount(), (unsigned)DAILY_MISSION_SLOTS,
                  (unsigned long)data_.missionDayKey,
                  (unsigned)data_.gamesCompleted, (unsigned)data_.gamesWon,
                  (unsigned)data_.focusCompleted);
  }

  void setToastCallback(ToastCb cb) { toastCb_ = cb; }

  // Safe non-rendering periodic service (time-safe daily reset check + NVS debounce)
  void service(uint32_t nowMs) {
    if (nowMs - lastTimePollMs_ >= 2000UL) {
      lastTimePollMs_ = nowMs;
      uint32_t dk = 0;
      uint8_t  hr = 12;
      if (readValidLocalTime(dk, hr)) {
        evaluateCalendarDay(dk, nowMs);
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
      if (popcount32(data_.featuresMask) >= 5) {
        tryUnlockAchievement(ACH_COLLECTOR, nowMs);
      }
    }
    checkNightOwlIfValidTime(nowMs);
  }

  void onToolUsed(uint8_t toolId, uint32_t nowMs) {
    onFeatureUsed(FEAT_TOOLS, nowMs);
    if (toolId < 9) {
      // Explorer bitmask: bits 19..27 = 9 tools
      uint32_t expBit = 1UL << (19U + toolId);
      if ((data_.explorerMask & expBit) == 0) {
        data_.explorerMask |= expBit;
        storage_.markChanged(data_, nowMs, false);
        if (popcount32(data_.explorerMask) >= 5) {
          tryUnlockAchievement(ACH_EXPLORER, nowMs);
        }
      }
      // Daily mission: MSN_2_DIFF_TOOLS (deduplicated per day!)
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
        if (popcount32(data_.explorerMask) >= 5) {
          tryUnlockAchievement(ACH_EXPLORER, nowMs);
        }
      }
      if ((data_.dailyGamesMask & bit) == 0) {
        data_.dailyGamesMask |= bit;
        advanceMissionByTemplate(MSN_2_DIFF_GAMES, 1, nowMs);
        storage_.markChanged(data_, nowMs, false);
      }
    }
  }

  void onGameCompleted(bool is2P, uint8_t gameId, bool won, bool newBest,
                       bool perfectReflex, uint32_t nowMs) {
    onGameStarted(is2P, gameId, nowMs);

    data_.gamesCompleted++;
    if (won) data_.gamesWon++;
    storage_.markChanged(data_, nowMs, false);

    // Achievements
    if (won) tryUnlockAchievement(ACH_FIRST_VICTORY, nowMs);
    if (data_.gamesCompleted >= 10) tryUnlockAchievement(ACH_GAME_ADDICT, nowMs);
    if (perfectReflex) tryUnlockAchievement(ACH_PERFECT_REFLEX, nowMs);

    // Daily missions
    advanceMissionByTemplate(MSN_PLAY_3_GAMES, 1, nowMs);
    if (won) advanceMissionByTemplate(MSN_WIN_2_GAMES, 1, nowMs);
    if (newBest || (is2P && won)) advanceMissionByTemplate(MSN_BEAT_SCORE, 1, nowMs);
  }

  void onFocusSessionCompleted(uint32_t nowMs) {
    onFeatureUsed(FEAT_POMODORO, nowMs);
    data_.focusCompleted++;
    storage_.markChanged(data_, nowMs, false);

    if (data_.focusCompleted >= 5) tryUnlockAchievement(ACH_FOCUS_MASTER, nowMs);
    advanceMissionByTemplate(MSN_FOCUS_1, 1, nowMs);
  }

  void onPetInteraction(uint32_t nowMs) {
    advanceMissionByTemplate(MSN_INTERACT_6, 1, nowMs);
    checkNightOwlIfValidTime(nowMs);
  }

  // Called ONLY on an actual evolution stage transition from EvolutionModule!
  void onEvolutionStageTransition(EvolutionMod::EvolutionStage newStage, uint32_t nowMs) {
    if (newStage >= EvolutionMod::EVO_BUDDY) {
      tryUnlockAchievement(ACH_EVOLUTION, nowMs);
    }
  }

  // Phase 4 idempotent achievement hooks (never award XP on repeated replays!)
  void onWinterSceneDiscovered(uint32_t nowMs) {
    tryUnlockAchievement(ACH_WINTER_FRIEND, nowMs);
  }

  void onSecretEventWitnessed(uint32_t nowMs) {
    tryUnlockAchievement(ACH_SECRET_SPOTTER, nowMs);
  }

  // Phase 6: Boss Battles achievement + daily game mission integration (idempotent!)
  void onBossDefeated(uint8_t bossIdx, bool allDefeated, uint32_t nowMs) {
    (void)bossIdx;
    onFeatureUsed(FEAT_GAMES, nowMs);
    advanceMissionByTemplate(MSN_PLAY_3_GAMES, 1, nowMs);
    advanceMissionByTemplate(MSN_WIN_2_GAMES, 1, nowMs);
    tryUnlockAchievement(ACH_BOSS_SLAYER, nowMs);
    if (allDefeated) {
      tryUnlockAchievement(ACH_DESK_LEGEND, nowMs);
    }
  }

  // Evo Phase 2: Tournament & Secret Room achievement hooks (idempotent!)
  void onTournamentCompleted(uint32_t nowMs) {
    onFeatureUsed(FEAT_GAMES, nowMs);
    tryUnlockAchievement(ACH_CUP_CHAMPION, nowMs);
  }

  void onSecretRoomDiscovered(uint32_t nowMs) {
    tryUnlockAchievement(ACH_SECRET_FOUND, nowMs);
  }

  // Time-safe explicit date/time test hooks (for verification of daily reset & Night Owl)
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
  // Read-Only Queries & Compact JSON Formatter (Zero Heap Churn!)
  // ==========================================================================

  bool isUnlocked(AchievementId id) const {
    if ((uint8_t)id >= ACH_COUNT) return false;
    return (data_.unlockedMask & (1U << (uint8_t)id)) != 0;
  }

  uint32_t unlockDate(AchievementId id) const {
    if ((uint8_t)id >= ACH_COUNT) return 0;
    return data_.unlockDay[(uint8_t)id];
  }

  uint8_t unlockedCount() const { return popcount32(data_.unlockedMask); }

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
    s.missionsDone  = missionsCompletedCount();
    s.missionDayKey = data_.missionDayKey;
    s.dirty         = storage_.isDirty();
    s.nvsWriteCount = storage_.writeCount();
    return s;
  }

  const ProgressionBlob& rawData() const { return data_; }

  // Fixed-buffer JSON serializer for GET /api/progression (zero dynamic String!)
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

    app("{\"day\":%lu,\"achDone\":%u,\"achTotal\":%u,\"msnDone\":%u,\"ach\":[",
        (unsigned long)data_.missionDayKey,
        (unsigned)unlockedCount(), (unsigned)ACH_COUNT, (unsigned)missionsCompletedCount());
    for (uint8_t i = 0; i < ACH_COUNT; i++) {
      const AchievementDef& d = ACHIEVEMENT_DEFS[i];
      app("%s{\"i\":%u,\"n\":\"%s\",\"d\":\"%s\",\"u\":%u,\"xp\":%u,\"dt\":%lu}",
          (i > 0) ? "," : "", (unsigned)i, d.name, d.desc,
          isUnlocked((AchievementId)i) ? 1U : 0U,
          (unsigned)d.xpReward, (unsigned long)data_.unlockDay[i]);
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

  // Non-blocking OLED toast query (returns true while toast is active)
  bool hasActiveToast(uint32_t nowMs) const { return nowMs < toastUntilMs_; }
  const char* toastTitle() const { return toastTitle_; }
  const char* toastSub()   const { return toastSub_; }

private:
  // Centralized XP award path (exclusively via Evolution Core!)
  void awardCentralXp(uint16_t xp, const char* reason, uint32_t nowMs) {
    if (xp == 0 || !evo_) return;
    evo_->awardXp(xp, reason, nowMs);
  }

  // Personality affects presentation ONLY (never targets or XP!)
  void triggerPresentation(const char* title, const char* sub, uint16_t xp,
                           bool isAchievement, uint32_t nowMs) {
    strncpy(toastTitle_, title ? title : "", sizeof(toastTitle_) - 1);
    toastTitle_[sizeof(toastTitle_) - 1] = '\0';
    strncpy(toastSub_, sub ? sub : "", sizeof(toastSub_) - 1);
    toastSub_[sizeof(toastSub_) - 1] = '\0';
    toastUntilMs_ = nowMs + 2600UL;

    if (pers_) {
      PersonalityMod::PersonalityContext ctx = isAchievement
        ? PersonalityMod::PCTX_GAME_HIGHSCORE
        : PersonalityMod::PCTX_GAME_WIN;
      PersonalityMod::PersonalityReaction r = pers_->react(ctx, nowMs, false);
      pers_->queueHomeReaction(r);
    }
    if (toastCb_) toastCb_(toastTitle_, toastSub_, xp, isAchievement);
  }

  // Idempotent achievement unlock: guaranteed once-only & single XP award!
  bool tryUnlockAchievement(AchievementId id, uint32_t nowMs) {
    uint8_t idx = (uint8_t)id;
    if (idx >= ACH_COUNT) return false;
    uint16_t bit = (uint16_t)(1U << idx);
    if ((data_.unlockedMask & bit) != 0) return false; // Already unlocked!

    data_.unlockedMask |= bit;
    uint32_t dk = 0; uint8_t hr = 0;
    if (readValidLocalTime(dk, hr)) data_.unlockDay[idx] = dk;

    const AchievementDef& def = ACHIEVEMENT_DEFS[idx];
    storage_.markChanged(data_, nowMs, true); // Urgent debounce save
    awardCentralXp(def.xpReward, def.name, nowMs);
    if (pers_) pers_->rememberMilestone(idx, nowMs);

    char sub[28];
    snprintf(sub, sizeof(sub), "+%u XP UNLOCKED!", (unsigned)def.xpReward);
    triggerPresentation(def.name, sub, def.xpReward, true, nowMs);

    Serial.printf("[ACH] UNLOCKED #%u '%s' (+%u XP, day=%lu)\n",
                  (unsigned)idx, def.name, (unsigned)def.xpReward,
                  (unsigned long)data_.unlockDay[idx]);
    return true;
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
          storage_.markChanged(data_, nowMs, true); // Urgent debounce save
          awardCentralXp(def.xpReward, def.title, nowMs);

          char sub[28];
          snprintf(sub, sizeof(sub), "MISSION +%u XP!", (unsigned)def.xpReward);
          triggerPresentation(def.title, sub, def.xpReward, false, nowMs);

          Serial.printf("[MSN] COMPLETED slot=%u '%s' (%u/%u, +%u XP)\n",
                        (unsigned)i, def.title, (unsigned)m.progress,
                        (unsigned)def.target, (unsigned)def.xpReward);
        } else {
          storage_.markChanged(data_, nowMs, false);
          Serial.printf("[MSN] Progress slot=%u '%s' %u/%u\n",
                        (unsigned)i, def.title, (unsigned)m.progress, (unsigned)def.target);
        }
      }
    }
  }

  // --- Safe Local Calendar Time (Cairo) & Daily Reset ---
  static bool readValidLocalTime(uint32_t& dayKeyOut, uint8_t& hourOut) {
    struct tm ti;
    if (!getLocalTime(&ti, 0)) return false; // Non-blocking!
    int year = ti.tm_year + 1900;
    int mon  = ti.tm_mon + 1;
    int mday = ti.tm_mday;
    if (year < 2024 || year > 2099 || mon < 1 || mon > 12 || mday < 1 || mday > 31) {
      return false;
    }
    dayKeyOut = (uint32_t)year * 10000UL + (uint32_t)mon * 100UL + (uint32_t)mday;
    hourOut   = (uint8_t)ti.tm_hour;
    return true;
  }

  bool evaluateCalendarDay(uint32_t validDayKey, uint32_t nowMs, bool immediate = false) {
    // First valid time sync after fresh offline start -> anchor day WITHOUT wiping progress!
    if (data_.missionDayKey == 0) {
      data_.missionDayKey = validDayKey;
      storage_.markChanged(data_, nowMs, false);
      Serial.printf("[PROG-TIME] Anchored mission day=%lu (progress preserved)\n",
                    (unsigned long)validDayKey);
      return false;
    }

    // Same day or backward clock jump -> NEVER reset!
    if (validDayKey <= data_.missionDayKey) {
      pendingNextDayKey_ = 0;
      return false;
    }

    // Require 2 consecutive consistent readings unless explicit test call (guards NTP jitter)
    if (!immediate) {
      if (pendingNextDayKey_ != validDayKey) {
        pendingNextDayKey_ = validDayKey;
        return false;
      }
    }

    pendingNextDayKey_ = 0;
    uint32_t oldDay    = data_.missionDayKey;
    seedDailyMissions(validDayKey);
    storage_.markChanged(data_, nowMs, true);
    Serial.printf("[PROG-TIME] New local day %lu -> %lu: daily missions reset (3 slots)\n",
                  (unsigned long)oldDay, (unsigned long)validDayKey);
    return true;
  }

  bool checkNightOwlIfValidTime(uint32_t nowMs) {
    uint32_t dk = 0; uint8_t hr = 12;
    if (!readValidLocalTime(dk, hr)) return false;
    return recordNightOwlDay(dk, hr, nowMs);
  }

  // Late-night window: 22:00..05:59 local Cairo time; deduplicated by calendar day!
  bool recordNightOwlDay(uint32_t dayKey, uint8_t hour, uint32_t nowMs) {
    bool isLate = (hour >= 22 || hour < 6);
    if (!isLate) return false;
    if (dayKey == data_.lastNightDayKey) return false; // Already counted today!

    data_.lastNightDayKey = dayKey;
    if (data_.nightOwlDays < 255) data_.nightOwlDays++;
    storage_.markChanged(data_, nowMs, false);
    Serial.printf("[PROG] Night Owl day %u/5 (day=%lu hr=%u)\n",
                  (unsigned)data_.nightOwlDays, (unsigned long)dayKey, (unsigned)hour);

    if (data_.nightOwlDays >= 5) {
      tryUnlockAchievement(ACH_NIGHT_OWL, nowMs);
    }
    return true;
  }

  bool missionsInitialized() const {
    for (uint8_t i = 0; i < DAILY_MISSION_SLOTS; i++) {
      if (data_.missions[i].templateId >= MISSION_POOL_COUNT) return false;
    }
    // Ensure 3 distinct slots
    return (data_.missions[0].templateId != data_.missions[1].templateId) &&
           (data_.missions[1].templateId != data_.missions[2].templateId) &&
           (data_.missions[0].templateId != data_.missions[2].templateId);
  }

  void seedDailyMissions(uint32_t dayKey) {
    data_.missionDayKey  = dayKey;
    data_.dailyGamesMask = 0;
    data_.dailyToolsMask = 0;

    // Deterministic distinct 3-mission selection from the 7-template pool
    uint32_t seed = (dayKey > 0) ? (dayKey * 2654435761UL) : 1337UL;
    uint8_t  used = 0;
    for (uint8_t s = 0; s < DAILY_MISSION_SLOTS; s++) {
      uint8_t pick = (uint8_t)((seed + s * 3U) % MISSION_POOL_COUNT);
      while ((used & (1U << pick)) != 0) {
        pick = (uint8_t)((pick + 1U) % MISSION_POOL_COUNT);
      }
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
  uint32_t                           lastTimePollMs_    = 0;
  uint32_t                           pendingNextDayKey_ = 0;
  char                               toastTitle_[24]    = "";
  char                               toastSub_[28]      = "";
  uint32_t                           toastUntilMs_      = 0;
};

} // namespace ProgressionMod
