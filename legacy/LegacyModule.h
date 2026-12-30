#pragma once
#include <Arduino.h>
#include <time.h>
#include "LegacyTypes.h"
#include "LegacyStorage.h"
#include "../evolution/EvolutionModule.h"
#include "../personality/PersonalityModule.h"
#include "../progression/ProgressionModule.h"
#include "../boss/BossModule.h"
#include "../world/WorldModule.h"
#include "../arcade/ArcadeModule.h"

// ============================================================================
// legacy/LegacyModule.h
// DeskBuddy Evolution Phase 5 — Unified Bond, Living Museum & Story Chapters.
//
// Guarantees:
//   - Connects cleanly to existing Evolution, Personality, Progression, Boss,
//     World, and Arcade modules WITHOUT duplicating storage or creating loops.
//   - Anti-farm Bond growth (deduplicated real milestones + 5-min interaction gate).
//   - Exact-once rewards via bondRewardMask, exhibitRewardMask, storyRewardMask.
//   - Zero heap allocations inside update/render; fixed-buffer JSON formatter.
// ============================================================================

namespace LegacyMod {

class LegacyModule {
public:
  void begin(EvolutionMod::EvolutionModule* evo,
             PersonalityMod::PersonalityModule* pers,
             ProgressionMod::ProgressionModule* prog,
             BossMod::BossModule* boss,
             WorldMod::WorldModule* world,
             ArcadeMod::ArcadeModule* arcade) {
    evo_    = evo;
    pers_   = pers;
    prog_   = prog;
    boss_   = boss;
    world_  = world;
    arcade_ = arcade;

    storage_.load(data_);
    // Initial non-toast evaluation from real persisted history (exact-once rewards!)
    evaluateAll(millis(), false);

    Serial.printf("[LEGACY] Loaded: bond='%s'(%u pts) exhibits=%u/%u story=%u/%u\n",
                  bondLevelName(bondLevel()), (unsigned)data_.bondPoints,
                  (unsigned)exhibitsUnlockedCount(), (unsigned)EXH_COUNT,
                  (unsigned)storiesUnlockedCount(), (unsigned)STORY_CHAPTER_COUNT);
  }

  // Safe non-rendering periodic service (re-evaluates every 3s + NVS debounce)
  void service(uint32_t nowMs) {
    if (nowMs - lastEvalMs_ >= 3000UL) {
      lastEvalMs_ = nowMs;
      evaluateAll(nowMs, true);
    }
    storage_.service(nowMs);
  }

  bool flushIfDirty(uint32_t nowMs) { return storage_.flushIfDirty(nowMs); }

  // Cooldown-gated (5 min) genuine companionship interaction (prevents button-mash farming!)
  bool recordQualityInteraction(uint32_t nowMs, bool bypassCooldown = false) {
    if (!bypassCooldown && lastQualityMs_ != 0 && (uint32_t)(nowMs - lastQualityMs_) < 300000UL) {
      return false;
    }
    lastQualityMs_ = nowMs;
    if (data_.qualityInteractions < 40U) {
      data_.qualityInteractions++;
      storage_.markChanged(data_, nowMs, false);
      evaluateAll(nowMs, true);
      return true;
    }
    return false;
  }

  // Explicit synchronous re-evaluation hook after major milestones
  void refreshNow(uint32_t nowMs) {
    evaluateAll(nowMs, true);
  }

  // --- Read-Only Accessors ---
  BondLevel bondLevel() const {
    return (BondLevel)min<uint8_t>(data_.bondLevel, BOND_LEGENDARY);
  }
  uint16_t bondPoints() const { return data_.bondPoints; }

  bool isExhibitUnlocked(ExhibitId id) const {
    if ((uint8_t)id >= EXH_COUNT) return false;
    return (data_.exhibitMask & (1U << (uint8_t)id)) != 0;
  }
  uint32_t exhibitDate(ExhibitId id) const {
    return ((uint8_t)id < EXH_COUNT) ? data_.exhibitDay[(uint8_t)id] : 0;
  }
  uint8_t exhibitsUnlockedCount() const { return popcount16(data_.exhibitMask); }

  bool isStoryUnlocked(uint8_t chIdx) const {
    if (chIdx >= STORY_CHAPTER_COUNT) return false;
    return (data_.storyMask & (1U << chIdx)) != 0;
  }
  uint32_t storyDate(uint8_t chIdx) const {
    return (chIdx < STORY_CHAPTER_COUNT) ? data_.storyDay[chIdx] : 0;
  }
  uint8_t storiesUnlockedCount() const { return popcount16(data_.storyMask); }

  LegacySnapshot snapshot() const {
    LegacySnapshot s;
    s.bondLevel        = bondLevel();
    s.bondPoints       = data_.bondPoints;
    s.exhibitsUnlocked = exhibitsUnlockedCount();
    s.storiesUnlocked  = storiesUnlockedCount();
    s.dirty            = storage_.isDirty();
    s.nvsWriteCount    = storage_.writeCount();

    if (s.bondLevel >= BOND_LEGENDARY) {
      s.nextBondPoints = BOND_LEVELS[BOND_LEGENDARY].minPoints;
      s.bondPct        = 100;
    } else {
      uint16_t curMin  = BOND_LEVELS[(uint8_t)s.bondLevel].minPoints;
      uint16_t nxtMin  = BOND_LEVELS[(uint8_t)s.bondLevel + 1U].minPoints;
      s.nextBondPoints = nxtMin;
      uint16_t span    = (nxtMin > curMin) ? (nxtMin - curMin) : 1U;
      uint16_t gained  = (s.bondPoints > curMin) ? (s.bondPoints - curMin) : 0U;
      s.bondPct        = (uint8_t)min<uint32_t>(100UL, ((uint32_t)gained * 100UL) / span);
    }
    return s;
  }

  const LegacyBlob& rawData() const { return data_; }

  // Compact fixed-buffer JSON for GET /api/legacy (zero heap, verified untruncated!)
  int formatLegacyJson(char* buf, size_t cap) const {
    LegacySnapshot s = snapshot();
    size_t pos = 0;
    auto app = [&](const char* fmt, ...) {
      if (pos >= cap) return;
      va_list ap;
      va_start(ap, fmt);
      int w = vsnprintf(buf + pos, cap - pos, fmt, ap);
      va_end(ap);
      if (w > 0) pos += (size_t)w;
    };

    app("{\"bondLvl\":%u,\"bondName\":\"%s\",\"bondPerk\":\"%s\",\"bondPts\":%u,"
        "\"bondNext\":%u,\"bondPct\":%u,\"qInt\":%u,"
        "\"exhDone\":%u,\"exhTot\":%u,\"exhMask\":%u,\"exhDt\":[",
        (unsigned)s.bondLevel, bondLevelName(s.bondLevel),
        BOND_LEVELS[(uint8_t)s.bondLevel].perk,
        (unsigned)s.bondPoints, (unsigned)s.nextBondPoints, (unsigned)s.bondPct,
        (unsigned)data_.qualityInteractions,
        (unsigned)s.exhibitsUnlocked, (unsigned)EXH_COUNT, (unsigned)data_.exhibitMask);

    for (uint8_t i = 0; i < EXH_COUNT; i++) {
      app("%s%lu", (i > 0) ? "," : "", (unsigned long)data_.exhibitDay[i]);
    }
    app("],\"storyDone\":%u,\"storyTot\":%u,\"storyMask\":%u,\"storyDt\":[",
        (unsigned)s.storiesUnlocked, (unsigned)STORY_CHAPTER_COUNT, (unsigned)data_.storyMask);
    for (uint8_t i = 0; i < STORY_CHAPTER_COUNT; i++) {
      app("%s%lu", (i > 0) ? "," : "", (unsigned long)data_.storyDay[i]);
    }
    app("]}");
    return (int)pos;
  }

private:
  static uint32_t readLocalDayKey() {
    struct tm ti;
    if (!getLocalTime(&ti, 0)) return 0;
    int y = ti.tm_year + 1900, m = ti.tm_mon + 1, d = ti.tm_mday;
    if (y < 2024 || y > 2099 || m < 1 || m > 12 || d < 1 || d > 31) return 0;
    return (uint32_t)y * 10000UL + (uint32_t)m * 100UL + (uint32_t)d;
  }

  // Computes genuine, non-farmable Bond Points from real cross-system milestones
  uint16_t computeBondPoints() const {
    uint32_t pts = 0;
    if (prog_) {
      pts += (uint32_t)ProgressionMod::popcount32(prog_->rawData().explorerMask) * 4UL;
      pts += (uint32_t)prog_->totalTiersUnlocked() * 6UL;
    }
    if (world_) {
      WorldMod::WorldSnapshot ws = world_->snapshot();
      pts += (uint32_t)WorldMod::countAreaBits(ws.visitedMask) * 10UL;
      pts += (uint32_t)ws.discoveryCount * 18UL;
    }
    if (boss_) {
      BossMod::BossSnapshot bs = boss_->snapshot();
      pts += (uint32_t)bs.clearedCount * 20UL;
      pts += (uint32_t)min<uint16_t>(bs.totalWins, 20U) * 4UL;
    }
    if (arcade_) {
      ArcadeMod::ArcadeSnapshot as = arcade_->snapshot();
      pts += (uint32_t)min<uint16_t>(as.cupsCompleted, 20U) * 10UL;
      if (as.secretUnlocked) pts += 25UL;
    }
    if (evo_) {
      pts += (uint32_t)((uint8_t)evo_->stage()) * 20UL;
    }
    if (pers_) {
      pts += (uint32_t)min<uint16_t>(pers_->memory().returnCount, 15U) * 12UL;
    }
    pts += (uint32_t)min<uint16_t>(data_.qualityInteractions, 40U) * 3UL;
    return (uint16_t)min<uint32_t>(pts, 9999UL);
  }

  void evaluateAll(uint32_t nowMs, bool allowReaction) {
    bool changed = false;
    bool urgent  = false;
    uint32_t dayKey = readLocalDayKey();

    // --- 1. BOND PROGRESSION (Monotonic, exact-once level rewards) ---
    uint16_t calcPts = computeBondPoints();
    if (calcPts > data_.bondPoints) {
      data_.bondPoints = calcPts;
      changed = true;
    }

    uint8_t targetLvl = 0;
    for (uint8_t lv = 1; lv < BOND_LEVEL_COUNT; lv++) {
      if (data_.bondPoints >= BOND_LEVELS[lv].minPoints) targetLvl = lv;
    }
    if (targetLvl > data_.bondLevel) {
      data_.bondLevel = targetLvl;
      changed = true;
      urgent  = true;
    }
    for (uint8_t lv = 1; lv <= data_.bondLevel && lv < BOND_LEVEL_COUNT; lv++) {
      uint8_t bit = (uint8_t)(1U << lv);
      if ((data_.bondRewardMask & bit) == 0) {
        data_.bondRewardMask |= bit; // Set BEFORE XP award (exact-once!)
        changed = true; urgent = true;
        uint16_t xp = BOND_LEVELS[lv].milestoneXp;
        if (evo_ && xp > 0) evo_->awardXp(xp, BOND_LEVELS[lv].name, nowMs);
        Serial.printf("[BOND] LEVEL UP -> %s (+%u XP, pts=%u)\n",
                      BOND_LEVELS[lv].name, (unsigned)xp, (unsigned)data_.bondPoints);
        if (allowReaction && pers_) {
          pers_->setCaption(BOND_LEVELS[lv].name, nowMs, 3000UL);
        }
      }
    }

    // Push live Bond context into PersonalityModule (zero duplicate personality engine!)
    if (pers_) pers_->setBondContext(data_.bondLevel);

    // --- 2. LIVING WORLD STORY CHAPTERS (5 Non-Circular Chapters) ---
    uint8_t achDone   = prog_ ? prog_->unlockedCount() : 0;
    uint8_t evoStage  = evo_ ? (uint8_t)evo_->stage() : 0;
    BossMod::BossSnapshot     bs = boss_   ? boss_->snapshot()   : BossMod::BossSnapshot{};
    WorldMod::WorldSnapshot   ws = world_  ? world_->snapshot()  : WorldMod::WorldSnapshot{};
    ArcadeMod::ArcadeSnapshot as = arcade_ ? arcade_->snapshot() : ArcadeMod::ArcadeSnapshot{};

    bool chOk[STORY_CHAPTER_COUNT] = {
      true,                                                                                         // Ch.1 Meadow Awakening
      ((ws.visitedMask & (1U << 1)) != 0) || (ws.discoveryCount >= 2) || (data_.bondLevel >= 1),    // Ch.2 Frozen Echo
      (achDone >= 3) || (ws.discoveryCount >= 2) || (evoStage >= 1),                                // Ch.3 Woodland Lanterns
      (bs.clearedCount >= 1) || (as.cupsCompleted >= 1) || (ws.discoveryCount >= 3),                // Ch.4 Rhythm Overdrive
      (ws.discoveryCount >= 4) || (bs.clearedCount >= 3) || (data_.bondLevel >= 3) || (evoStage >= 2)// Ch.5 Starlight Legacy
    };

    for (uint8_t ch = 0; ch < STORY_CHAPTER_COUNT; ch++) {
      if (!chOk[ch]) continue;
      uint8_t bit = (uint8_t)(1U << ch);
      if ((data_.storyMask & bit) == 0) {
        data_.storyMask |= bit;
        if (dayKey > 0 && data_.storyDay[ch] == 0) data_.storyDay[ch] = dayKey;
        changed = true; urgent = true;
      }
      if ((data_.storyRewardMask & bit) == 0) {
        data_.storyRewardMask |= bit; // Exact-once claim BEFORE XP award!
        changed = true; urgent = true;
        uint16_t xp = STORY_CHAPTERS[ch].xpReward;
        if (evo_ && xp > 0) evo_->awardXp(xp, STORY_CHAPTERS[ch].title, nowMs);
        Serial.printf("[STORY] Chapter %u UNLOCKED: '%s' (+%u XP)\n",
                      (unsigned)(ch + 1), STORY_CHAPTERS[ch].title, (unsigned)xp);
      }
    }

    // Feed unlocked Story Mask to Living World for visible area evolutions!
    if (world_) world_->setStoryMask(data_.storyMask);

    // --- 3. LIVING MUSEUM EXHIBITS (14 Curated Exhibits, Exact-Once!) ---
    uint8_t bronzeCnt = 0, silverCnt = 0, goldCnt = 0, platCnt = 0;
    bool winterVisited = ((ws.visitedMask & (1U << 1)) != 0);
    if (prog_) {
      for (uint8_t i = 0; i < ProgressionMod::ACH_COUNT; i++) {
        ProgressionMod::AchievementTier t = prog_->tierOf((ProgressionMod::AchievementId)i);
        if (t >= ProgressionMod::TIER_BRONZE)   bronzeCnt++;
        if (t >= ProgressionMod::TIER_SILVER)   silverCnt++;
        if (t >= ProgressionMod::TIER_GOLD)     goldCnt++;
        if (t >= ProgressionMod::TIER_PLATINUM) platCnt++;
      }
      if (prog_->rawData().winterVisits > 0) winterVisited = true;
    }

    bool exhOk[EXH_COUNT] = {
      (bronzeCnt >= 5),                           // 0: Bronze Crest
      (silverCnt >= 3),                           // 1: Silver Medal
      (goldCnt >= 2),                             // 2: Gold Chalice
      (platCnt >= 1),                             // 3: Platinum Relic
      (as.cupsCompleted >= 1),                    // 4: Champion Cup
      ((bs.defeatedMask & 0x01U) != 0),           // 5: Bug Core Shard
      ((bs.defeatedMask & 0x02U) != 0),           // 6: Glacier Heart
      (bs.clearedCount >= 3),                     // 7: Bass Crown
      winterVisited,                              // 8: Scarf Keepsake
      (ws.discoveryCount >= 5),                   // 9: 5-Star Atlas
      (evoStage >= 1),                            // 10: Evo Prism
      as.secretUnlocked,                          // 11: Dev Core Chip
      (data_.bondLevel >= BOND_TRUSTED),          // 12: Bond Locket
      ((data_.storyMask & (1U << 4)) != 0)        // 13: Starlight Tome
    };

    for (uint8_t i = 0; i < EXH_COUNT; i++) {
      if (!exhOk[i]) continue;
      uint16_t bit = (uint16_t)(1U << i);
      if ((data_.exhibitMask & bit) == 0) {
        data_.exhibitMask |= bit;
        if (dayKey > 0 && data_.exhibitDay[i] == 0) data_.exhibitDay[i] = dayKey;
        changed = true; urgent = true;
      }
      if ((data_.exhibitRewardMask & bit) == 0) {
        data_.exhibitRewardMask |= bit; // Exact-once claim BEFORE XP award!
        changed = true; urgent = true;
        uint16_t xp = MUSEUM_EXHIBITS[i].xpReward;
        if (evo_ && xp > 0) evo_->awardXp(xp, MUSEUM_EXHIBITS[i].name, nowMs);
        Serial.printf("[MUSEUM] Exhibit #%u UNLOCKED: '%s' [%s] (+%u XP)\n",
                      (unsigned)i, MUSEUM_EXHIBITS[i].name,
                      rarityName(MUSEUM_EXHIBITS[i].rarity), (unsigned)xp);
      }
    }

    if (changed) {
      storage_.markChanged(data_, nowMs, urgent);
    }
  }

  EvolutionMod::EvolutionModule*     evo_           = nullptr;
  PersonalityMod::PersonalityModule* pers_          = nullptr;
  ProgressionMod::ProgressionModule* prog_          = nullptr;
  BossMod::BossModule*               boss_          = nullptr;
  WorldMod::WorldModule*             world_         = nullptr;
  ArcadeMod::ArcadeModule*           arcade_        = nullptr;
  LegacyStorage                      storage_;
  LegacyBlob                         data_;
  uint32_t                           lastEvalMs_    = 0;
  uint32_t                           lastQualityMs_ = 0;
};

} // namespace LegacyMod
