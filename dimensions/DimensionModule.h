#pragma once
#include <Arduino.h>
#include <stdarg.h>
#include <time.h>
#include "DimensionTypes.h"
#include "DimensionStorage.h"
#include "../evolution/EvolutionModule.h"
#include "../legacy/LegacyModule.h"
#include "../world/WorldModule.h"
#include "../progression/ProgressionModule.h"
#include "../boss/BossModule.h"
#include "../arcade/ArcadeModule.h"
#include "../timeline/TimelineModule.h"
#include "../sound.h"

// ============================================================================
// dimensions/DimensionModule.h
// DeskBuddy Evolution Phase 16 — Secret Dimensions Controller.
//
// Connects cleanly to existing Evolution Paths, Bond Resonance, Living World,
// Achievements, Bosses, Arcade Vault, and Phase 15 Memory Timeline + Postcards
// WITHOUT duplicating any progression calculator, reward path, or postcard store!
// ============================================================================

namespace DimensionMod {

class DimensionModule {
public:
  struct Refs {
    EvolutionMod::EvolutionModule*     evo      = nullptr;
    LegacyMod::LegacyModule*           legacy   = nullptr;
    WorldMod::WorldModule*             world    = nullptr;
    ProgressionMod::ProgressionModule* prog     = nullptr;
    BossMod::BossModule*               boss     = nullptr;
    ArcadeMod::ArcadeModule*           arcade   = nullptr;
    TimelineMod::TimelineModule*       timeline = nullptr;
    SoundEngine*                       sfx      = nullptr;
  };

  using HighlightCb = void (*)(uint8_t dimId, bool completed, uint32_t nowMs);

  void setHighlightCallback(HighlightCb cb) { onHighlightCb_ = cb; }

  void begin(const Refs& r) {
    refs_ = r;
    bool migrated = false;
    storage_.load(data_, &migrated);
    DimensionUnlockInputs in = buildUnlockInputs();
    uint8_t elig = computeEligibleMask(in);
    Serial.printf("[DIM] Loaded v%u: disc=%u/%u comp=%u/%u elig=0x%X%s\n",
                  (unsigned)data_.version,
                  (unsigned)popcount8Dim(data_.discoveredMask), (unsigned)DIM_COUNT,
                  (unsigned)popcount8Dim(data_.completedMask), (unsigned)DIM_COUNT,
                  (unsigned)elig, migrated ? " [MIGRATED]" : "");
  }

  void service(uint32_t nowMs)      { storage_.service(nowMs); }
  bool flushIfDirty(uint32_t nowMs) { return storage_.flushIfDirty(nowMs); }

  // Read live cross-module state directly from existing managers (zero duplication!)
  DimensionUnlockInputs buildUnlockInputs() const {
    DimensionUnlockInputs in;
    if (refs_.evo) {
      in.evoPath = (uint8_t)refs_.evo->path();
      in.ascRank = (uint8_t)refs_.evo->ascension();
    }
    if (refs_.legacy) {
      LegacyMod::LegacySnapshot ls = refs_.legacy->snapshot();
      in.bondLevel     = (uint8_t)ls.bondLevel;
      in.resonanceRank = (uint8_t)ls.resonanceRank;
      in.storyCh5Done  = refs_.legacy->isStoryUnlocked(4);
    }
    if (refs_.world) {
      WorldMod::WorldSnapshot ws = refs_.world->snapshot();
      in.worldSecretMask  = ws.discoveryMask;
      in.worldSecretCount = ws.discoveryCount;
      // Count discovered Rare/Epic/Legendary world events from existing eventDiscMask!
      uint8_t rareEvts = 0;
      for (uint8_t i = 0; i < WorldMod::WEVT_COUNT; i++) {
        if ((ws.eventDiscMask & (1U << i)) != 0 &&
            WorldMod::WORLD_EVENTS[i].rarity >= WorldMod::WRAR_RARE) {
          rareEvts++;
        }
      }
      in.rareWorldEventsFound = rareEvts;
    }
    if (refs_.boss) {
      in.bossesCleared = refs_.boss->snapshot().clearedCount;
    }
    if (refs_.arcade) {
      ArcadeMod::ArcadeSnapshot as = refs_.arcade->snapshot();
      in.cupsCompleted       = as.cupsCompleted;
      in.secretVaultUnlocked = as.secretUnlocked;
    }
    if (refs_.prog) {
      in.winterAchTier     = (uint8_t)refs_.prog->tierOf(ProgressionMod::ACH_WINTER_FRIEND);
      in.bossAchTier       = (uint8_t)refs_.prog->tierOf(ProgressionMod::ACH_BOSS_SLAYER);
      in.secretSpotterTier = (uint8_t)refs_.prog->tierOf(ProgressionMod::ACH_SECRET_SPOTTER);
    }
    return in;
  }

  bool isAccessible(DimensionId id) const {
    return isDimensionAccessible(data_, id, buildUnlockInputs());
  }

  bool isDiscovered(DimensionId id) const {
    return isValidDimensionId((int32_t)id) && ((data_.discoveredMask & (1U << (uint8_t)id)) != 0);
  }

  bool isCompleted(DimensionId id) const {
    return isValidDimensionId((int32_t)id) && ((data_.completedMask & (1U << (uint8_t)id)) != 0);
  }

  bool isSpecialDone(DimensionId id) const {
    return isValidDimensionId((int32_t)id) && ((data_.specialDoneMask & (1U << (uint8_t)id)) != 0);
  }

  uint8_t pointsMask(DimensionId id) const {
    return isValidDimensionId((int32_t)id) ? data_.pointMask[(uint8_t)id] : 0;
  }

  uint8_t clueLevelForWorldArea(uint8_t worldAreaIdx) const {
    return clueProximityForArea(worldAreaIdx, data_, buildUnlockInputs());
  }

  const char* clueTextForWorldArea(uint8_t worldAreaIdx) const {
    for (uint8_t i = 0; i < DIM_COUNT; i++) {
      if (DIMENSION_DEFS[i].hostWorldArea == worldAreaIdx) {
        return DIMENSION_DEFS[i].subtleClue;
      }
    }
    return "";
  }

  // Enter / discover a Secret Dimension (enforces complex multi-system unlock!)
  bool enterDimension(int32_t rawId, uint32_t nowMs) {
    if (!isValidDimensionId(rawId)) return false;
    DimensionId id = (DimensionId)rawId;
    DimensionUnlockInputs in = buildUnlockInputs();
    uint16_t xp = 0;
    bool firstDisc = false;
    uint32_t dk = readLocalDayKey();
    if (!discoverDimensionInBlob(data_, id, in, dk, &xp, &firstDisc)) {
      if (refs_.sfx) refs_.sfx->play(SFX_ANNOYED);
      return false;
    }

    storage_.markChanged(data_, nowMs, firstDisc);
    if (xp > 0 && refs_.evo) {
      refs_.evo->awardXp(xp, DIMENSION_DEFS[(uint8_t)id].name, nowMs);
    }
    if (firstDisc) {
      if (refs_.sfx) refs_.sfx->play(SFX_WIN);
      // Integrate cleanly with Phase 15 Memory Timeline & Digital Postcards (ZERO duplication!)
      if (refs_.timeline) {
        refs_.timeline->onSecretDimensionDiscovered((uint8_t)id, popcount8Dim(data_.discoveredMask), nowMs);
      }
      if (onHighlightCb_) {
        onHighlightCb_((uint8_t)id, false, nowMs);
      }
      Serial.printf("[DIM] DISCOVERED #%u '%s' (%s) +%u XP (total=%u/%u)\n",
                    (unsigned)id, DIMENSION_DEFS[(uint8_t)id].name,
                    DIMENSION_DEFS[(uint8_t)id].code, (unsigned)xp,
                    (unsigned)popcount8Dim(data_.discoveredMask), (unsigned)DIM_COUNT);
    } else {
      if (refs_.sfx) refs_.sfx->play(SFX_MENU_SELECT);
    }
    return true;
  }

  // Inspect one of the 3 discovery points inside a discovered dimension
  bool inspectDiscoveryPoint(int32_t rawId, uint8_t pointIdx, uint32_t nowMs) {
    if (!isValidDimensionId(rawId)) return false;
    DimensionId id = (DimensionId)rawId;
    uint16_t compXp = 0;
    bool newlyComp = false;
    uint32_t dk = readLocalDayKey();
    bool changed = inspectPointInBlob(data_, id, pointIdx, dk, &compXp, &newlyComp);
    if (changed) {
      storage_.markChanged(data_, nowMs, newlyComp);
      handleCompletionEffects(id, compXp, newlyComp, nowMs);
      if (!newlyComp && refs_.sfx) refs_.sfx->play(SFX_SCORE);
      Serial.printf("[DIM] Point #%u '%s' in '%s' (pts=%u/3)\n",
                    (unsigned)pointIdx, DIMENSION_DEFS[(uint8_t)id].points[pointIdx],
                    DIMENSION_DEFS[(uint8_t)id].name,
                    (unsigned)popcount8Dim(data_.pointMask[(uint8_t)id]));
    }
    return changed;
  }

  // Perform the dimension's signature special interaction (e.g. Sync Pendulum, Refract Beam)
  bool performSpecialInteraction(int32_t rawId, uint32_t nowMs) {
    if (!isValidDimensionId(rawId)) return false;
    DimensionId id = (DimensionId)rawId;
    uint16_t compXp = 0;
    bool newlyComp = false;
    uint32_t dk = readLocalDayKey();
    bool changed = performSpecialInteractionInBlob(data_, id, dk, &compXp, &newlyComp);
    if (changed) {
      storage_.markChanged(data_, nowMs, true);
      handleCompletionEffects(id, compXp, newlyComp, nowMs);
      if (!newlyComp && refs_.sfx) refs_.sfx->play(SFX_SURPRISED);
      Serial.printf("[DIM] Special '%s' triggered in '%s' (comp=%d)\n",
                    DIMENSION_DEFS[(uint8_t)id].specialAction,
                    DIMENSION_DEFS[(uint8_t)id].name,
                    isCompleted(id) ? 1 : 0);
    }
    return changed;
  }

  DimensionSnapshot snapshot() const {
    DimensionUnlockInputs in = buildUnlockInputs();
    DimensionSnapshot s;
    s.eligibleMask    = computeEligibleMask(in);
    s.discoveredMask  = data_.discoveredMask;
    s.completedMask   = data_.completedMask;
    s.collectibleMask = data_.collectibleMask;
    s.discoveredCount = popcount8Dim(data_.discoveredMask);
    s.completedCount  = popcount8Dim(data_.completedMask);
    uint8_t pts = 0;
    for (uint8_t i = 0; i < DIM_COUNT; i++) pts += popcount8Dim(data_.pointMask[i]);
    s.totalPoints     = pts;
    s.dirty           = storage_.isDirty();
    s.nvsWriteCount   = storage_.writeCount();
    return s;
  }

  const DimensionBlob& rawData() const { return data_; }

  // Compact zero-heap fixed-buffer JSON prepared for Phase 23 GET /api/dimensions
  int formatDimensionsJson(char* buf, size_t cap) const {
    DimensionUnlockInputs in = buildUnlockInputs();
    DimensionSnapshot s = snapshot();
    size_t pos = 0;
    auto app = [&](const char* fmt, ...) {
      if (pos >= cap) return;
      va_list ap;
      va_start(ap, fmt);
      int w = vsnprintf(buf + pos, cap - pos, fmt, ap);
      va_end(ap);
      if (w > 0) pos += (size_t)w;
    };

    app("{\"v\":%u,\"disc\":%u,\"comp\":%u,\"tot\":%u,\"eligMask\":%u,\"discMask\":%u,"
        "\"compMask\":%u,\"colMask\":%u,\"pts\":%u,\"dims\":[",
        (unsigned)data_.version, (unsigned)s.discoveredCount, (unsigned)s.completedCount,
        (unsigned)DIM_COUNT, (unsigned)s.eligibleMask, (unsigned)s.discoveredMask,
        (unsigned)s.completedMask, (unsigned)s.collectibleMask, (unsigned)s.totalPoints);

    for (uint8_t i = 0; i < DIM_COUNT; i++) {
      const DimensionDef& d = DIMENSION_DEFS[i];
      uint8_t bit = (uint8_t)(1U << i);
      bool disc = (data_.discoveredMask & bit) != 0;
      bool comp = (data_.completedMask & bit) != 0;
      bool elig = (s.eligibleMask & bit) != 0;
      bool spc  = (data_.specialDoneMask & bit) != 0;
      app("%s{\"id\":%u,\"code\":\"%s\",\"n\":\"%s\",\"atm\":\"%s\",\"host\":%u,"
          "\"elig\":%s,\"disc\":%s,\"comp\":%s,\"spc\":%s,\"ptM\":%u,\"vis\":%u,"
          "\"col\":\"%s\",\"dDay\":%lu,\"cDay\":%lu}",
          (i > 0) ? "," : "", (unsigned)i, d.code,
          disc ? d.name : "???",
          atmosphereName(d.atmosphere), (unsigned)d.hostWorldArea,
          elig ? "true" : "false", disc ? "true" : "false",
          comp ? "true" : "false", spc ? "true" : "false",
          (unsigned)data_.pointMask[i], (unsigned)data_.visitCount[i],
          comp ? d.collectible : "",
          (unsigned long)data_.discoverDay[i], (unsigned long)data_.completeDay[i]);
    }
    app("]}");
    (void)in;
    return (int)pos;
  }

private:
  void handleCompletionEffects(DimensionId id, uint16_t compXp, bool newlyComp, uint32_t nowMs) {
    if (compXp > 0 && refs_.evo) {
      refs_.evo->awardXp(compXp, DIMENSION_DEFS[(uint8_t)id].discoveryEvent, nowMs);
    }
    if (newlyComp) {
      if (refs_.sfx) refs_.sfx->play(SFX_WIN);
      if (refs_.timeline) {
        refs_.timeline->onSecretDimensionCompleted((uint8_t)id, popcount8Dim(data_.completedMask), nowMs);
      }
      if (onHighlightCb_) {
        onHighlightCb_((uint8_t)id, true, nowMs);
      }
      Serial.printf("[DIM] COMPLETED #%u '%s' -> Event '%s' | Collectible '%s' (+%u XP)\n",
                    (unsigned)id, DIMENSION_DEFS[(uint8_t)id].name,
                    DIMENSION_DEFS[(uint8_t)id].discoveryEvent,
                    DIMENSION_DEFS[(uint8_t)id].collectible, (unsigned)compXp);
    }
  }

  static uint32_t readLocalDayKey() {
    struct tm ti;
    if (!getLocalTime(&ti, 0)) return 0;
    int y = ti.tm_year + 1900, m = ti.tm_mon + 1, d = ti.tm_mday;
    if (y < 2024 || y > 2099 || m < 1 || m > 12 || d < 1 || d > 31) return 0;
    return (uint32_t)y * 10000UL + (uint32_t)m * 100UL + (uint32_t)d;
  }

  Refs             refs_;
  DimensionStorage storage_;
  DimensionBlob    data_;
  HighlightCb      onHighlightCb_ = nullptr;
};

} // namespace DimensionMod
