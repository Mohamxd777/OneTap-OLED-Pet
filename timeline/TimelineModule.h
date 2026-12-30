#pragma once
#include <Arduino.h>
#include <stdarg.h>
#include <time.h>
#include "TimelineTypes.h"
#include "TimelineStorage.h"

// ============================================================================
// timeline/TimelineModule.h
// DeskBuddy Evolution Phase 15 — Memory Timeline & Digital Postcards Manager.
//
// Design Rules:
//   - Receives real milestones strictly through existing module callbacks
//     (zero duplicated event detectors, zero polling loops, zero fake history!).
//   - Exact-once recording for permanent milestones & Digital Postcards.
//   - Bounded storage (32 records) with strict permanent-milestone protection.
//   - Fixed-buffer zero-heap JSON formatters prepared for Phase 23 WebUI.
//   - Isolated NVS namespace "time_v1" with debounced writes outside render().
// ============================================================================

namespace TimelineMod {

class TimelineModule {
public:
  void begin() {
    bool migrated = false;
    storage_.load(data_, &migrated);
    Serial.printf("[TIMELINE] Loaded v%u: memories=%u/%u (perm=%u) postcards=%u/%u seq=%lu evicted=%lu%s\n",
                  (unsigned)data_.version, (unsigned)data_.count, (unsigned)TIMELINE_CAPACITY,
                  (unsigned)countPermanentMemories(data_),
                  (unsigned)popcount16TL(data_.postcardMask), (unsigned)POSTCARD_COUNT,
                  (unsigned long)data_.nextSeq, (unsigned long)data_.evictedCount,
                  migrated ? " [MIGRATED]" : "");
  }

  void service(uint32_t nowMs)      { storage_.service(nowMs); }
  bool flushIfDirty(uint32_t nowMs) { return storage_.flushIfDirty(nowMs); }

  // ==========================================================================
  // Callback-Driven Event Receivers (Called from Existing Module Hooks ONLY!)
  // ==========================================================================

  bool onBossVictory(uint8_t bossIdx, uint8_t clearedCount, uint32_t nowMs) {
    bool any = false;
    any |= recordCatalog(EVT_FIRST_BOSS_WIN, nowMs, bossIdx);
    if      (bossIdx == 0) any |= recordCatalog(EVT_BOSS_GLITCH_CLEAR, nowMs, bossIdx);
    else if (bossIdx == 1) any |= recordCatalog(EVT_BOSS_FROST_CLEAR,  nowMs, bossIdx);
    else if (bossIdx == 2) any |= recordCatalog(EVT_BOSS_MEGADJ_CLEAR, nowMs, bossIdx);
    if (clearedCount >= 3) any |= recordCatalog(EVT_ALL_BOSSES_CLEAR, nowMs, clearedCount);
    return any;
  }

  bool onEvolutionMilestone(uint16_t newLevel, uint8_t newStage, bool stageEvolved, uint32_t nowMs) {
    bool any = false;
    if (stageEvolved || newStage >= 1) {
      if (newStage >= 1) any |= recordCatalog(EVT_FIRST_EVO_BUDDY, nowMs, (uint8_t)min<uint16_t>(newLevel, 255));
      if (newStage >= 2) any |= recordCatalog(EVT_EVO_ELITE,       nowMs, (uint8_t)min<uint16_t>(newLevel, 255));
    }
    // Record notable ordinary level milestones (every 5 levels) without threatening permanent slots
    if (newLevel >= 5 && (newLevel % 5U) == 0U && newLevel <= 95U) {
      uint16_t ordId = (uint16_t)(EVT_ORD_LEVEL_BASE + (newLevel / 5U));
      any |= recordOrdinary(ordId, MEM_CAT_EVOLUTION, MEM_SYS_EVOLUTION,
                            MEM_RAR_COMMON, MVIS_SPARK, (uint8_t)newLevel, nowMs);
    }
    return any;
  }

  bool onAscensionMilestone(uint8_t newRank, uint32_t nowMs) {
    bool any = false;
    if (newRank >= 1) any |= recordCatalog(EVT_FIRST_ASCENSION, nowMs, newRank);
    if (newRank >= 5) any |= recordCatalog(EVT_ASC_ETERNAL,     nowMs, newRank);
    return any;
  }

  bool onEvolutionPathChosen(uint8_t pathId, uint32_t nowMs) {
    if (pathId == 0) return false;
    return recordCatalog(EVT_FIRST_EVO_PATH, nowMs, pathId);
  }

  bool onWorldSecretDiscovered(uint8_t areaIdx, uint8_t totalSecrets, uint32_t nowMs) {
    bool any = false;
    any |= recordCatalog(EVT_FIRST_WORLD_SECRET, nowMs, areaIdx);
    if (totalSecrets >= 5) any |= recordCatalog(EVT_ALL_WORLD_SECRETS, nowMs, totalSecrets);
    return any;
  }

  bool onWorldEventDiscovered(uint8_t evtId, uint8_t rarityRaw, uint32_t nowMs) {
    bool any = false;
    if (rarityRaw >= 2) { // Rare/Epic/Legendary world event
      any |= recordCatalog(EVT_FIRST_RARE_WEVT, nowMs, evtId);
    }
    uint16_t ordId = (uint16_t)(EVT_ORD_WORLD_EVT_BASE + (evtId % 20U));
    MemoryRarity mr = (rarityRaw >= 4) ? MEM_RAR_LEGENDARY :
                      (rarityRaw >= 3) ? MEM_RAR_EPIC :
                      (rarityRaw >= 2) ? MEM_RAR_RARE : MEM_RAR_COMMON;
    any |= recordOrdinary(ordId, MEM_CAT_WORLD, MEM_SYS_WORLD, mr, MVIS_GLOBE, evtId, nowMs);
    return any;
  }

  bool onWinterSceneFirstSeen(uint32_t nowMs) {
    return recordCatalog(EVT_WINTER_DISCOVERY, nowMs, 0);
  }

  bool onSecretEventWitnessed(uint8_t secretId, uint32_t nowMs) {
    return recordCatalog(EVT_FIRST_SECRET_EVENT, nowMs, secretId);
  }

  bool onSecretVaultUnlocked(uint32_t nowMs) {
    return recordCatalog(EVT_SECRET_VAULT_OPEN, nowMs, 0);
  }

  bool onGameVictory(bool is2P, uint8_t gameId, bool beatGhost, uint32_t nowMs) {
    (void)is2P;
    bool any = false;
    any |= recordCatalog(EVT_FIRST_GAME_WIN, nowMs, gameId);
    if (beatGhost) any |= recordCatalog(EVT_FIRST_GHOST_WIN, nowMs, gameId);
    return any;
  }

  bool onTournamentCompleted(uint8_t formatId, uint32_t nowMs) {
    bool any = false;
    any |= recordCatalog(EVT_FIRST_CUP_WIN, nowMs, formatId);
    if (formatId == 4) { // TOURN_BOSS_RUSH
      any |= recordCatalog(EVT_FIRST_BOSS_RUSH, nowMs, formatId);
    }
    return any;
  }

  bool onFocusSessionCompleted(uint32_t nowMs) {
    return recordCatalog(EVT_FIRST_FOCUS_DONE, nowMs, 0);
  }

  bool onAchievementTierUnlocked(uint8_t achId, uint8_t tierRaw, uint32_t nowMs) {
    // tierRaw: 1=Bronze, 2=Silver, 3=Gold, 4=Platinum
    bool any = false;
    if (tierRaw >= 3) any |= recordCatalog(EVT_FIRST_GOLD_ACH,     nowMs, achId);
    if (tierRaw >= 4) any |= recordCatalog(EVT_FIRST_PLATINUM_ACH, nowMs, achId);
    if (tierRaw == 2) {
      uint16_t ordId = (uint16_t)(EVT_ORD_ACH_BASE + (achId % 20U));
      any |= recordOrdinary(ordId, MEM_CAT_MILESTONE, MEM_SYS_PROGRESSION,
                            MEM_RAR_COMMON, MVIS_TROPHY, achId, nowMs);
    }
    return any;
  }

  bool onBondLevelReached(uint8_t bondLvl, uint32_t nowMs) {
    bool any = false;
    if (bondLvl >= 2) any |= recordCatalog(EVT_BOND_TRUSTED,   nowMs, bondLvl);
    if (bondLvl >= 4) any |= recordCatalog(EVT_BOND_LEGENDARY, nowMs, bondLvl);
    return any;
  }

  bool onResonanceRankReached(uint8_t resRank, uint32_t nowMs) {
    if (resRank < 1) return false;
    return recordCatalog(EVT_FIRST_RESONANCE, nowMs, resRank);
  }

  bool onStoryChapterUnlocked(uint8_t chIdx, uint32_t nowMs) {
    if (chIdx != 4) return false; // Chapter 5 (index 4) Starlight Finale
    return recordCatalog(EVT_STORY_FINALE, nowMs, chIdx);
  }

  bool onSecretDimensionDiscovered(uint8_t dimId, uint8_t totalDisc, uint32_t nowMs) {
    (void)totalDisc;
    return recordCatalog(EVT_FIRST_SECRET_DIM, nowMs, dimId);
  }

  bool onSecretDimensionCompleted(uint8_t dimId, uint8_t totalComp, uint32_t nowMs) {
    if (totalComp >= 4) return recordCatalog(EVT_ALL_SECRET_DIMS, nowMs, dimId);
    return false;
  }

  bool onContractCompleted(bool isMaster, uint32_t nowMs) {
    bool any = recordCatalog(EVT_FIRST_CONTRACT_DONE, nowMs, isMaster ? 2 : 0);
    if (isMaster) any |= recordCatalog(EVT_MASTER_CONTRACT, nowMs, 2);
    return any;
  }

  bool onConstellationMilestone(bool firstStar, bool polaris, uint32_t nowMs) {
    bool any = false;
    if (firstStar) any |= recordCatalog(EVT_FIRST_CONSTELLATION, nowMs, 1);
    if (polaris)   any |= recordCatalog(EVT_POLARIS_KEYSTONE,    nowMs, 12);
    return any;
  }

  // Generic safe catalog/ordinary recording helpers (also usable by CLI verification)
  bool recordCatalog(MemoryEventId eventId, uint32_t nowMs, uint8_t param = 0) {
    bool pcNew = false;
    uint32_t dk = readLocalDayKey();
    bool ok = recordCatalogEventInBlob(data_, eventId, dk, param, &pcNew);
    if (ok) {
      storage_.markChanged(data_, nowMs, true);
      const MemoryCatalogEntry* e = findCatalogEntry((uint16_t)eventId);
      Serial.printf("[TIMELINE] +MEM #%u '%s' [%s/%s] seq=%lu%s\n",
                    (unsigned)eventId, e ? e->title : "?",
                    e ? categoryName(e->category) : "?",
                    e ? rarityName(e->rarity) : "?",
                    (unsigned long)data_.nextSeq,
                    pcNew ? " +POSTCARD!" : "");
    }
    return ok;
  }

  bool recordOrdinary(uint16_t eventId, MemoryCategory cat, MemorySystem sys,
                      MemoryRarity rar, MemoryVisualId vis, uint8_t param, uint32_t nowMs) {
    if (eventId < EVT_ORD_LEVEL_BASE) return false; // Protect permanent ID namespace!
    uint32_t dk = readLocalDayKey();
    bool ok = recordMemoryInBlob(data_, eventId, cat, sys, rar, vis, 0, param, dk, 0xFF, nullptr);
    if (ok) {
      storage_.markChanged(data_, nowMs, false);
      Serial.printf("[TIMELINE] +ORD #%u [%s/%s] cnt=%u/%u evict=%lu\n",
                    (unsigned)eventId, categoryName(cat), rarityName(rar),
                    (unsigned)data_.count, (unsigned)TIMELINE_CAPACITY,
                    (unsigned long)data_.evictedCount);
    }
    return ok;
  }

  // ==========================================================================
  // Read-Only Queries & Phase 23 Exportable JSON Formatters (Zero Heap!)
  // ==========================================================================

  TimelineSnapshot snapshot() const {
    TimelineSnapshot s;
    s.memoryCount    = data_.count;
    s.permanentCount = countPermanentMemories(data_);
    s.postcardCount  = popcount16TL(data_.postcardMask);
    s.postcardMask   = data_.postcardMask;
    s.totalRecorded  = data_.nextSeq;
    s.evictedCount   = data_.evictedCount;
    s.dirty          = storage_.isDirty();
    s.nvsWriteCount  = storage_.writeCount();
    return s;
  }

  const TimelineBlob& rawData() const { return data_; }
  bool hasEvent(uint16_t eventId) const { return hasRecordedEvent(data_, eventId); }
  bool hasPostcard(PostcardId id) const { return isPostcardUnlocked(data_, id); }
  uint32_t postcardDate(PostcardId id) const {
    return ((uint8_t)id < POSTCARD_COUNT) ? data_.postcardDay[(uint8_t)id] : 0;
  }

  uint8_t queryFiltered(MemoryFilter filter, uint8_t* outIdx, uint8_t maxOut,
                        bool newestFirst = true) const {
    return queryMemoryIndices(data_, filter, outIdx, maxOut, newestFirst);
  }

  // Compact paginated JSON export for future Phase 23 GET /api/timeline
  int formatTimelineJson(char* buf, size_t cap, MemoryFilter filter = FILTER_ALL,
                         uint8_t offset = 0, uint8_t limit = 8, bool newestFirst = true) const {
    uint8_t idxBuf[TIMELINE_CAPACITY];
    uint8_t totalMatch = queryMemoryIndices(data_, filter, idxBuf, TIMELINE_CAPACITY, newestFirst);
    if (limit == 0 || limit > 12) limit = 8;

    size_t pos = 0;
    auto app = [&](const char* fmt, ...) {
      if (pos >= cap) return;
      va_list ap;
      va_start(ap, fmt);
      int w = vsnprintf(buf + pos, cap - pos, fmt, ap);
      va_end(ap);
      if (w > 0) pos += (size_t)w;
    };

    app("{\"v\":%u,\"cnt\":%u,\"cap\":%u,\"perm\":%u,\"evict\":%lu,\"flt\":%u,\"fltName\":\"%s\","
        "\"match\":%u,\"off\":%u,\"lim\":%u,\"items\":[",
        (unsigned)data_.version, (unsigned)data_.count, (unsigned)TIMELINE_CAPACITY,
        (unsigned)countPermanentMemories(data_), (unsigned long)data_.evictedCount,
        (unsigned)filter, filterName(filter), (unsigned)totalMatch,
        (unsigned)offset, (unsigned)limit);

    uint8_t emitted = 0;
    for (uint8_t i = offset; i < totalMatch && emitted < limit; i++, emitted++) {
      const MemoryRecord& r = data_.records[idxBuf[i]];
      app("%s{\"id\":%u,\"seq\":%lu,\"cat\":%u,\"sys\":%u,\"rar\":%u,\"vis\":%u,"
          "\"perm\":%s,\"first\":%s,\"day\":%lu,\"t\":\"%s\"}",
          (emitted > 0) ? "," : "",
          (unsigned)r.eventId, (unsigned long)r.seq,
          (unsigned)r.category, (unsigned)r.system,
          (unsigned)r.rarity, (unsigned)r.visualId,
          ((r.flags & MFLAG_PERMANENT) != 0) ? "true" : "false",
          ((r.flags & MFLAG_FIRST_TIME) != 0) ? "true" : "false",
          (unsigned long)r.dayKey, memoryTitleFor(r));
    }
    app("]}");
    return (int)pos;
  }

  // Compact exportable JSON for future Phase 23 GET /api/postcards
  int formatPostcardsJson(char* buf, size_t cap, uint8_t offset = 0, uint8_t limit = 6) const {
    if (limit == 0 || limit > POSTCARD_COUNT) limit = 6;
    size_t pos = 0;
    auto app = [&](const char* fmt, ...) {
      if (pos >= cap) return;
      va_list ap;
      va_start(ap, fmt);
      int w = vsnprintf(buf + pos, cap - pos, fmt, ap);
      va_end(ap);
      if (w > 0) pos += (size_t)w;
    };

    app("{\"unl\":%u,\"tot\":%u,\"mask\":%u,\"off\":%u,\"lim\":%u,\"cards\":[",
        (unsigned)popcount16TL(data_.postcardMask), (unsigned)POSTCARD_COUNT,
        (unsigned)data_.postcardMask, (unsigned)offset, (unsigned)limit);

    uint8_t emitted = 0;
    for (uint8_t i = offset; i < POSTCARD_COUNT && emitted < limit; i++, emitted++) {
      const PostcardDef& d = POSTCARD_DEFS[i];
      bool ok = isPostcardUnlocked(data_, d.id);
      app("%s{\"id\":%u,\"code\":\"%s\",\"evt\":%u,\"t\":\"%s\",\"rar\":%u,"
          "\"vis\":%u,\"stmp\":\"%s\",\"thm\":\"%s\",\"unl\":%s,\"day\":%lu}",
          (emitted > 0) ? "," : "",
          (unsigned)d.id, d.code, (unsigned)d.eventId, d.title,
          (unsigned)d.rarity, (unsigned)d.visualId, d.stampCode, d.themeTag,
          ok ? "true" : "false", (unsigned long)data_.postcardDay[i]);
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

  TimelineStorage storage_;
  TimelineBlob    data_;
};

} // namespace TimelineMod
