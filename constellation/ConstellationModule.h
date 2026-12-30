#pragma once
#include <Arduino.h>
#include <stdarg.h>
#include <time.h>
#include "ConstellationTypes.h"
#include "ConstellationStorage.h"
#include "../evolution/EvolutionModule.h"
#include "../legacy/LegacyModule.h"
#include "../progression/ProgressionModule.h"
#include "../boss/BossModule.h"
#include "../arcade/ArcadeModule.h"
#include "../world/WorldModule.h"
#include "../dimensions/DimensionModule.h"
#include "../customization/CustomizationModule.h"
#include "../timeline/TimelineModule.h"
#include "../contracts/ContractModule.h"
#include "../sound.h"

// ============================================================================
// constellation/ConstellationModule.h
// DeskBuddy Evolution Phase 19 — Interconnected Constellation Manager.
//
// Reads live state directly from existing managers (ZERO duplicate progression
// trackers!), evaluates the 12-star DAG cleanly, logs landmark stars into
// Phase 15 Memory Timeline, renders lightweight Home starlight rewards, and
// provides fixed-buffer JSON prepared for Phase 23 WebUI!
// ============================================================================

namespace ConstellationMod {

class ConstellationModule {
public:
  struct Refs {
    EvolutionMod::EvolutionModule*     evo       = nullptr;
    LegacyMod::LegacyModule*           legacy    = nullptr;
    ProgressionMod::ProgressionModule* prog      = nullptr;
    BossMod::BossModule*               boss      = nullptr;
    ArcadeMod::ArcadeModule*           arcade    = nullptr;
    WorldMod::WorldModule*             world     = nullptr;
    DimensionMod::DimensionModule*     dims      = nullptr;
    CustomMod::CustomizationModule*    custom    = nullptr;
    TimelineMod::TimelineModule*       timeline  = nullptr;
    ContractMod::ContractModule*       contracts = nullptr;
    SoundEngine*                       sfx       = nullptr;
  };

  using HighlightCb = void (*)(bool firstStar, bool polaris, uint8_t totalLit, uint32_t nowMs);

  void setHighlightCallback(HighlightCb cb) { onHighlightCb_ = cb; }

  void begin(const Refs& r) {
    refs_ = r;
    bool migrated = false;
    storage_.load(data_, &migrated);
    evaluateNow(millis(), false);
    Serial.printf("[CONST] Loaded v%u: stars=%u/%u (mask=0x%03X) build=[A:%u S:%u] resets=%u%s\n",
                  (unsigned)data_.version,
                  (unsigned)popcount16Cst(data_.unlockedMask), (unsigned)CONST_NODE_COUNT,
                  (unsigned)data_.unlockedMask,
                  (unsigned)data_.choiceAction, (unsigned)data_.choiceSpirit,
                  (unsigned)data_.resetCount, migrated ? " [MIGRATED]" : "");
  }

  void service(uint32_t nowMs) {
    if ((uint32_t)(nowMs - lastEvalMs_) >= 3500UL) {
      lastEvalMs_ = nowMs;
      evaluateNow(nowMs, true);
    }
    storage_.service(nowMs);
  }

  bool flushIfDirty(uint32_t nowMs) { return storage_.flushIfDirty(nowMs); }

  ConstellationInputs buildInputs() const {
    ConstellationInputs in;
    if (refs_.evo) {
      in.evoStage = (uint8_t)refs_.evo->stage();
      in.ascRank  = (uint8_t)refs_.evo->ascension();
    }
    if (refs_.legacy) {
      LegacyMod::LegacySnapshot ls = refs_.legacy->snapshot();
      in.bondLevel        = (uint8_t)ls.bondLevel;
      in.resonanceRank    = (uint8_t)ls.resonanceRank;
      in.storiesUnlocked  = ls.storiesUnlocked;
      in.storyCh5Done     = refs_.legacy->isStoryUnlocked(4);
      in.exhibitsUnlocked = ls.exhibitsUnlocked;
    }
    if (refs_.prog) {
      in.achCount      = refs_.prog->unlockedCount();
      in.platinumCount = refs_.prog->platinumCount();
    }
    if (refs_.boss)   in.bossesCleared = refs_.boss->snapshot().clearedCount;
    if (refs_.arcade) {
      ArcadeMod::ArcadeSnapshot as = refs_.arcade->snapshot();
      in.cupsCompleted   = as.cupsCompleted;
      in.secretVaultOpen = as.secretUnlocked;
    }
    if (refs_.world) {
      WorldMod::WorldSnapshot ws = refs_.world->snapshot();
      in.worldSecrets     = ws.discoveryCount;
      in.worldEventsFound = ws.eventsDiscovered;
    }
    if (refs_.dims) {
      DimensionMod::DimensionSnapshot ds = refs_.dims->snapshot();
      in.dimsDiscovered = ds.discoveredCount;
      in.dimsCompleted  = ds.completedCount;
    }
    if (refs_.custom) {
      uint8_t fm = refs_.custom->formSnapshot().unlockedMask;
      uint8_t altCnt = CustomMod::popcount8Frm((uint8_t)(fm & ~0x01U));
      in.altFormsUnlocked = altCnt;
    }
    if (refs_.timeline)  in.postcardsUnlocked = refs_.timeline->snapshot().postcardCount;
    if (refs_.contracts) {
      ContractMod::ContractSnapshot cs = refs_.contracts->snapshot();
      in.contractsDone   = cs.totalCompleted;
      in.masterContracts = cs.masterCleared;
    }
    return in;
  }

  ConstellationEvalResult evaluateNow(uint32_t nowMs, bool allowSfx = true) {
    ConstellationInputs in = buildInputs();
    ConstellationEvalResult res = evaluateConstellationInBlob(data_, in, readLocalDayKey());
    if (res.changed) {
      storage_.markChanged(data_, nowMs, res.polarisLit || res.firstStarLit);
      if (res.xpAwarded > 0 && refs_.evo) {
        refs_.evo->awardXp(res.xpAwarded, "Constellation", nowMs);
      }
      if (refs_.timeline && (res.firstStarLit || res.polarisLit)) {
        refs_.timeline->onConstellationMilestone(res.firstStarLit, res.polarisLit, nowMs);
      }
      if (onHighlightCb_ && (res.firstStarLit || res.polarisLit)) {
        onHighlightCb_(res.firstStarLit, res.polarisLit, popcount16Cst(data_.unlockedMask), nowMs);
      }
      if (allowSfx && refs_.sfx) refs_.sfx->play(SFX_WIN);
      Serial.printf("[CONST] LIT NEW STARS mask=0x%03X (+%u XP, total=%u/%u)\n",
                    (unsigned)res.newlyUnlockedMask, (unsigned)res.xpAwarded,
                    (unsigned)popcount16Cst(data_.unlockedMask), (unsigned)CONST_NODE_COUNT);
    }
    return res;
  }

  bool selectBranch(uint8_t pairIdx, uint8_t choiceVal, uint32_t nowMs) {
    if (!selectBranchChoiceInBlob(data_, pairIdx, choiceVal)) return false;
    storage_.markChanged(data_, nowMs, false);
    if (refs_.sfx) refs_.sfx->play(SFX_MENU_SELECT);
    Serial.printf("[CONST] Build pair=%u -> choice=%u (A:%u S:%u)\n",
                  (unsigned)pairIdx, (unsigned)choiceVal,
                  (unsigned)data_.choiceAction, (unsigned)data_.choiceSpirit);
    return true;
  }

  bool resetBuild(uint32_t nowMs, bool bypassCooldown = false) {
    if (!resetBranchChoicesInBlob(data_, nowMs, lastResetMs_, bypassCooldown)) return false;
    storage_.markChanged(data_, nowMs, true);
    if (refs_.sfx) refs_.sfx->play(SFX_SURPRISED);
    Serial.printf("[CONST] Build choices reset (resets=%u, permanent stars preserved=%u/12)\n",
                  (unsigned)data_.resetCount, (unsigned)popcount16Cst(data_.unlockedMask));
    return true;
  }

  // NOTE (Phase 20 Website-First Rule): Constellation has NO OLED starlight rendering!

  // Optional expressive build caption (reuses Personality caption slot without replacing it!)
  const char* activeBuildCaption() const {
    if (isUnlocked(STAR_APEX_POLARIS)) return CONSTELLATION_NODES[STAR_APEX_POLARIS].caption;
    if (data_.choiceAction == 1)       return CONSTELLATION_NODES[STAR_TACTICIAN].caption;
    if (data_.choiceAction == 2)       return CONSTELLATION_NODES[STAR_RIFT_VOYAGER].caption;
    if (data_.choiceSpirit == 1)       return CONSTELLATION_NODES[STAR_HARMONIC_SOUL].caption;
    if (data_.choiceSpirit == 2)       return CONSTELLATION_NODES[STAR_ASCENDANT_CORE].caption;
    return nullptr;
  }

  bool isUnlocked(ConstellationNodeId id) const {
    return ((uint8_t)id < CONST_NODE_COUNT) && ((data_.unlockedMask & (uint16_t)(1U << (uint8_t)id)) != 0);
  }

  ConstellationSnapshot snapshot() const {
    ConstellationInputs in = buildInputs();
    uint16_t elig = 0;
    for (uint8_t i = 0; i < CONST_NODE_COUNT; i++) {
      if (arePrerequisitesMet(i, data_.unlockedMask) && meetsNodeCriteria((ConstellationNodeId)i, in)) {
        elig |= (uint16_t)(1U << i);
      }
    }
    ConstellationSnapshot s;
    s.unlockedMask  = data_.unlockedMask;
    s.eligibleMask  = elig;
    s.unlockedCount = popcount16Cst(data_.unlockedMask);
    s.choiceAction  = data_.choiceAction;
    s.choiceSpirit  = data_.choiceSpirit;
    s.resetCount    = data_.resetCount;
    s.polarisActive = isUnlocked(STAR_APEX_POLARIS);
    s.dirty         = storage_.isDirty();
    s.nvsWriteCount = storage_.writeCount();
    return s;
  }

  const ConstellationBlob& rawData() const { return data_; }

  // Fixed-buffer paginated JSON prepared for Phase 23 GET /api/constellation (zero heap!)
  int formatConstellationJson(char* buf, size_t cap, uint8_t offset = 0, uint8_t limit = 6) const {
    if (limit == 0 || limit > CONST_NODE_COUNT) limit = 6;
    ConstellationSnapshot s = snapshot();
    size_t pos = 0;
    auto app = [&](const char* fmt, ...) {
      if (pos >= cap) return;
      va_list ap;
      va_start(ap, fmt);
      int w = vsnprintf(buf + pos, cap - pos, fmt, ap);
      va_end(ap);
      if (w > 0) pos += (size_t)w;
    };

    app("{\"v\":%u,\"unl\":%u,\"tot\":%u,\"mask\":%u,\"elig\":%u,"
        "\"chA\":%u,\"chS\":%u,\"rst\":%u,\"pol\":%s,\"off\":%u,\"lim\":%u,\"nodes\":[",
        (unsigned)data_.version, (unsigned)s.unlockedCount, (unsigned)CONST_NODE_COUNT,
        (unsigned)s.unlockedMask, (unsigned)s.eligibleMask,
        (unsigned)s.choiceAction, (unsigned)s.choiceSpirit, (unsigned)s.resetCount,
        s.polarisActive ? "true" : "false", (unsigned)offset, (unsigned)limit);

    uint8_t emitted = 0;
    for (uint8_t i = offset; i < CONST_NODE_COUNT && emitted < limit; i++, emitted++) {
      const ConstellationNodeDef& d = CONSTELLATION_NODES[i];
      bool ok = isUnlocked(d.id);
      app("%s{\"id\":%u,\"code\":\"%s\",\"n\":\"%s\",\"cat\":%u,\"pA\":%d,\"pB\":%d,"
          "\"grp\":%u,\"xp\":%u,\"x\":%u,\"y\":%u,\"unl\":%s,\"day\":%lu}",
          (emitted > 0) ? "," : "", (unsigned)i, d.code, d.name, (unsigned)d.category,
          (d.prereqA == CONST_NONE) ? -1 : (int)d.prereqA,
          (d.prereqB == CONST_NONE) ? -1 : (int)d.prereqB,
          (unsigned)d.choiceGroup, (unsigned)d.milestoneXp,
          (unsigned)d.sx, (unsigned)d.sy,
          ok ? "true" : "false", (unsigned long)data_.unlockDay[i]);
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

  Refs                 refs_;
  ConstellationStorage storage_;
  ConstellationBlob    data_;
  HighlightCb          onHighlightCb_ = nullptr;
  uint32_t             lastEvalMs_    = 0;
  uint32_t             lastResetMs_   = 0;
};

} // namespace ConstellationMod
