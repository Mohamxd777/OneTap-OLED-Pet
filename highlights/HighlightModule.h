#pragma once
#include <Arduino.h>
#include <stdarg.h>
#include <time.h>
#include "HighlightTypes.h"
#include "HighlightStorage.h"

// ============================================================================
// highlights/HighlightModule.h
// DeskBuddy Evolution Phase 20 — Lightweight Event-Based Highlight Manager.
//
// ZERO OLED rendering dependencies!
// ZERO dynamic heap allocations!
// ZERO polling or duplicate event detectors — captures strictly from existing
// real module callbacks (Boss, Arcade/Tournaments, Evolution, Secret Dimensions,
// Achievements, Arcade Contracts, Constellation, and Living Legacy).
// ============================================================================

namespace HighlightMod {

// Exact-once landmark bit assignments (0..31) inside HighlightBlob::onceMask
enum HighlightOnceBit : uint8_t {
  HL_ONCE_ALL_BOSSES   = 0,
  HL_ONCE_EVO_BUDDY    = 1,
  HL_ONCE_EVO_ELITE    = 2,
  HL_ONCE_ASC_FIRST    = 3,
  HL_ONCE_ASC_ETERNAL  = 4,
  HL_ONCE_DIM_BASE     = 5,  // 5..8  (4 Secret Dimensions first discovery)
  HL_ONCE_DIM_COMP_BASE= 9,  // 9..12 (4 Secret Dimensions completion)
  HL_ONCE_CONST_FIRST  = 13,
  HL_ONCE_CONST_POLARIS= 14,
  HL_ONCE_BOND_TRUSTED = 15,
  HL_ONCE_BOND_LEGEND  = 16,
  HL_ONCE_RES_FIRST    = 17,
  HL_ONCE_STORY_FINALE = 18
};

class HighlightModule {
public:
  void begin() {
    bool migrated = false;
    storage_.load(data_, &migrated);
    Serial.printf("[HL] Loaded v%u: cnt=%u/%u pin=%u ready=%u nextId=%lu evict=%lu%s\n",
                  (unsigned)data_.version, (unsigned)data_.count, (unsigned)HIGHLIGHT_CAPACITY,
                  (unsigned)countPinnedHighlights(data_), (unsigned)countReadyHighlights(data_),
                  (unsigned long)data_.nextId, (unsigned long)data_.evictedCount,
                  migrated ? " [MIGRATED]" : "");
  }

  void service(uint32_t nowMs)      { storage_.service(nowMs); }
  bool flushIfDirty(uint32_t nowMs) { return storage_.flushIfDirty(nowMs); }

  // --------------------------------------------------------------------------
  // Real Event Capture Entrypoints (called strictly by existing module hooks!)
  // --------------------------------------------------------------------------

  // 1. Boss Victory (visualId: 2=sword, 1=crown if all bosses cleared)
  bool onBossVictory(uint8_t bossId, uint16_t combo, bool allCleared,
                     uint8_t charForm, uint32_t tlSeq, uint32_t nowMs) {
    HighlightInput in{};
    in.type        = HL_TYPE_BOSS_WIN;
    in.result      = allCleared ? HL_RES_MASTERY : HL_RES_VICTORY;
    in.charForm    = charForm;
    in.visualId    = allCleared ? 1 : 2;
    in.score       = combo;
    in.sourceParam = bossId;
    in.timelineSeq = tlSeq;
    in.replayAvail = HL_REPLAY_READY;
    in.flags       = allCleared ? (HL_FLAG_PINNED | HL_FLAG_RARE) : HL_FLAG_RARE;
    in.onceBit     = allCleared ? HL_ONCE_ALL_BOSSES : 0xFF;
    return capture(in, nowMs, allCleared);
  }

  // 2. Important Tournament / Cup / Boss Rush Result (visualId: 5=trophy)
  bool onTournamentResult(uint8_t formatId, uint16_t score,
                          uint8_t charForm, uint32_t tlSeq, uint32_t nowMs) {
    HighlightInput in{};
    in.type        = HL_TYPE_TOURNAMENT;
    in.result      = HL_RES_VICTORY;
    in.charForm    = charForm;
    in.visualId    = 5; // trophy
    in.score       = score;
    in.sourceParam = formatId;
    in.timelineSeq = tlSeq;
    in.replayAvail = HL_REPLAY_READY;
    in.flags       = HL_FLAG_RARE;
    in.onceBit     = 0xFF;
    return capture(in, nowMs, true);
  }

  // 3. Major Evolution / Ascension / Path Milestone (visualId: 0=spark, 10=flame, 6=star, 1=crown)
  // kind: 0=StageEvolved, 1=Ascension, 2=PathSwitched
  bool onEvolutionEvent(uint8_t kind, uint16_t stageOrRank, uint16_t level,
                        uint8_t charForm, uint32_t tlSeq, uint32_t nowMs) {
    HighlightInput in{};
    in.type        = HL_TYPE_EVOLUTION;
    in.result      = (kind == 1) ? HL_RES_MASTERY : HL_RES_MILESTONE;
    in.charForm    = charForm;
    in.visualId    = (kind == 1) ? ((stageOrRank >= 5) ? 1 : 6) : ((stageOrRank >= 2) ? 10 : 0);
    in.score       = level;
    in.sourceParam = (uint16_t)((kind << 4) | (stageOrRank & 0x0FU));
    in.timelineSeq = tlSeq;
    in.replayAvail = HL_REPLAY_READY;
    in.flags       = (kind <= 1) ? (HL_FLAG_PINNED | HL_FLAG_RARE) : 0;
    if      (kind == 0 && stageOrRank == 1) in.onceBit = HL_ONCE_EVO_BUDDY;
    else if (kind == 0 && stageOrRank == 2) in.onceBit = HL_ONCE_EVO_ELITE;
    else if (kind == 1 && stageOrRank == 1) in.onceBit = HL_ONCE_ASC_FIRST;
    else if (kind == 1 && stageOrRank >= 5) in.onceBit = HL_ONCE_ASC_ETERNAL;
    else                                    in.onceBit = 0xFF;
    return capture(in, nowMs, kind <= 1);
  }

  // 4. Secret Dimension Discovery / Completion (visualId: 8=portal, 1=crown)
  bool onDimensionEvent(uint8_t dimId, bool completed,
                        uint8_t charForm, uint32_t tlSeq, uint32_t nowMs) {
    if (dimId >= 4U) return false;
    HighlightInput in{};
    in.type        = HL_TYPE_DIMENSION;
    in.result      = completed ? HL_RES_CLEAR : HL_RES_UNLOCKED;
    in.charForm    = charForm;
    in.visualId    = completed ? 1 : 8;
    in.score       = completed ? 100 : 1;
    in.sourceParam = dimId;
    in.timelineSeq = tlSeq;
    in.replayAvail = HL_REPLAY_READY;
    in.flags       = HL_FLAG_PINNED | HL_FLAG_RARE;
    in.onceBit     = (uint8_t)((completed ? HL_ONCE_DIM_COMP_BASE : HL_ONCE_DIM_BASE) + dimId);
    return capture(in, nowMs, true);
  }

  // 5. Rare Achievement (Gold tier=3 or Platinum tier=4; visualId: 5=trophy / 1=crown)
  bool onRareAchievement(uint8_t achId, uint8_t tierRaw,
                         uint8_t charForm, uint32_t tlSeq, uint32_t nowMs) {
    if (tierRaw < 3U) return false; // Only rare Gold (3) and Platinum (4) achievements!
    HighlightInput in{};
    in.type        = HL_TYPE_ACHIEVEMENT;
    in.result      = (tierRaw >= 4U) ? HL_RES_MASTERY : HL_RES_UNLOCKED;
    in.charForm    = charForm;
    in.visualId    = (tierRaw >= 4U) ? 1 : 5;
    in.score       = tierRaw;
    in.sourceParam = achId;
    in.timelineSeq = tlSeq;
    in.replayAvail = HL_REPLAY_READY;
    in.flags       = (tierRaw >= 4U) ? (HL_FLAG_PINNED | HL_FLAG_RARE) : HL_FLAG_RARE;
    in.onceBit     = 0xFF;
    return capture(in, nowMs, tierRaw >= 4U);
  }

  // 6. Important Challenge / Contract Completion (visualId: 5=trophy / 1=crown)
  bool onContractCompleted(uint32_t contractId, uint16_t score, bool isMaster,
                           uint8_t charForm, uint32_t tlSeq, uint32_t nowMs) {
    HighlightInput in{};
    in.type        = HL_TYPE_CONTRACT;
    in.result      = isMaster ? HL_RES_MASTERY : HL_RES_CLEAR;
    in.charForm    = charForm;
    in.visualId    = isMaster ? 1 : 5;
    in.score       = score;
    in.sourceParam = (uint16_t)(contractId & 0x01FFU);
    in.timelineSeq = tlSeq;
    in.replayAvail = HL_REPLAY_READY;
    in.flags       = isMaster ? (HL_FLAG_PINNED | HL_FLAG_RARE) : 0;
    in.onceBit     = 0xFF;
    return capture(in, nowMs, isMaster);
  }

  // 7. Important Constellation Milestone (visualId: 6=star / 1=crown)
  bool onConstellationMilestone(bool firstStar, bool polaris, uint8_t totalLit,
                                uint8_t charForm, uint32_t tlSeq, uint32_t nowMs) {
    if (!firstStar && !polaris) return false;
    HighlightInput in{};
    in.type        = HL_TYPE_CONSTELLATION;
    in.result      = polaris ? HL_RES_MASTERY : HL_RES_UNLOCKED;
    in.charForm    = charForm;
    in.visualId    = polaris ? 1 : 6;
    in.score       = totalLit;
    in.sourceParam = polaris ? 11 : 0;
    in.timelineSeq = tlSeq;
    in.replayAvail = HL_REPLAY_READY;
    in.flags       = HL_FLAG_PINNED | HL_FLAG_RARE;
    in.onceBit     = polaris ? HL_ONCE_CONST_POLARIS : HL_ONCE_CONST_FIRST;
    return capture(in, nowMs, true);
  }

  // 8. Important Living Legacy Milestone (kind: 0=Bond, 1=Resonance, 2=Story Finale)
  bool onLegacyMilestone(uint8_t kind, uint8_t levelOrCh, uint16_t bondPts,
                         uint8_t charForm, uint32_t tlSeq, uint32_t nowMs) {
    HighlightInput in{};
    in.type        = HL_TYPE_LEGACY;
    in.result      = HL_RES_MILESTONE;
    in.charForm    = charForm;
    in.visualId    = (kind == 2) ? 11 : 4; // book / heart
    in.score       = bondPts;
    in.sourceParam = (uint16_t)((kind << 4) | (levelOrCh & 0x0FU));
    in.timelineSeq = tlSeq;
    in.replayAvail = HL_REPLAY_READY;
    in.flags       = HL_FLAG_PINNED | HL_FLAG_RARE;
    if      (kind == 0 && levelOrCh == 2) in.onceBit = HL_ONCE_BOND_TRUSTED;
    else if (kind == 0 && levelOrCh >= 4) in.onceBit = HL_ONCE_BOND_LEGEND;
    else if (kind == 1 && levelOrCh >= 1) in.onceBit = HL_ONCE_RES_FIRST;
    else if (kind == 2 && levelOrCh == 4) in.onceBit = HL_ONCE_STORY_FINALE;
    else return false; // Only capture authentic major Legacy milestones
    return capture(in, nowMs, true);
  }

  // --------------------------------------------------------------------------
  // Read-Only Queries & Bounded Phase 23 API JSON Formatters (Zero Heap!)
  // --------------------------------------------------------------------------

  HighlightSummary summary() const {
    HighlightSummary s;
    s.count         = data_.count;
    s.pinnedCount   = countPinnedHighlights(data_);
    s.readyCount    = countReadyHighlights(data_);
    s.nextId        = data_.nextId;
    s.evictedCount  = data_.evictedCount;
    s.onceMask      = data_.onceMask;
    s.dirty         = storage_.isDirty();
    s.nvsWriteCount = storage_.writeCount();
    return s;
  }

  const HighlightBlob& rawData() const { return data_; }

  // Paginated list prepared for Phase 23 GET /api/highlights?type=-1&off=0&lim=4
  int formatHighlightsJson(char* buf, size_t cap, int8_t typeFilter = -1,
                           uint8_t offset = 0, uint8_t limit = 4) const {
    if (limit == 0 || limit > 6) limit = 4;
    uint8_t idxBuf[HIGHLIGHT_CAPACITY];
    uint8_t totalMatch = queryHighlightIndices(data_, typeFilter, idxBuf, HIGHLIGHT_CAPACITY);

    size_t pos = 0;
    auto app = [&](const char* fmt, ...) {
      if (pos >= cap) return;
      va_list ap;
      va_start(ap, fmt);
      int w = vsnprintf(buf + pos, cap - pos, fmt, ap);
      va_end(ap);
      if (w > 0) pos += (size_t)w;
    };

    app("{\"v\":%u,\"cnt\":%u,\"cap\":%u,\"pin\":%u,\"rdy\":%u,\"evict\":%lu,"
        "\"flt\":%d,\"match\":%u,\"off\":%u,\"lim\":%u,\"items\":[",
        (unsigned)data_.version, (unsigned)data_.count, (unsigned)HIGHLIGHT_CAPACITY,
        (unsigned)countPinnedHighlights(data_), (unsigned)countReadyHighlights(data_),
        (unsigned long)data_.evictedCount, (int)typeFilter, (unsigned)totalMatch,
        (unsigned)offset, (unsigned)limit);

    uint8_t emitted = 0;
    for (uint8_t i = offset; i < totalMatch && emitted < limit; i++, emitted++) {
      const HighlightSnapshot& h = data_.items[idxBuf[i]];
      app("%s{\"id\":%lu,\"t\":%u,\"tn\":\"%s\",\"res\":%u,\"rn\":\"%s\","
          "\"frm\":%u,\"sc\":%u,\"prm\":%u,\"tl\":%lu,\"day\":%lu,\"up\":%lu,"
          "\"vis\":%u,\"asset\":\"%s\",\"rpl\":\"%s\",\"pin\":%s}",
          (emitted > 0) ? "," : "",
          (unsigned long)h.id, (unsigned)h.type, typeName(h.type),
          (unsigned)h.result, resultName(h.result),
          (unsigned)h.charForm, (unsigned)h.score, (unsigned)h.sourceParam,
          (unsigned long)h.timelineSeq, (unsigned long)h.dayKey, (unsigned long)h.uptimeSec,
          (unsigned)h.visualId, visualAssetKey(h.visualId),
          replayAvailName(h.replayAvail),
          ((h.flags & HL_FLAG_PINNED) != 0) ? "true" : "false");
    }
    app("]}");
    return (int)pos;
  }

  // Single-item metadata detail prepared for Phase 23 GET /api/highlights/item?id=<id>
  int formatHighlightItemJson(char* buf, size_t cap, uint32_t id) const {
    const HighlightSnapshot* h = findHighlightById(data_, id);
    if (!h) {
      return snprintf(buf, cap, "{\"ok\":false,\"err\":\"not_found\",\"id\":%lu}", (unsigned long)id);
    }
    return snprintf(buf, cap,
      "{\"ok\":true,\"id\":%lu,\"t\":%u,\"tn\":\"%s\",\"res\":%u,\"rn\":\"%s\","
      "\"frm\":%u,\"sc\":%u,\"prm\":%u,\"tl\":%lu,\"day\":%lu,\"up\":%lu,"
      "\"vis\":%u,\"asset\":\"%s\",\"rpl\":\"%s\",\"pin\":%s,\"rare\":%s}",
      (unsigned long)h->id, (unsigned)h->type, typeName(h->type),
      (unsigned)h->result, resultName(h->result),
      (unsigned)h->charForm, (unsigned)h->score, (unsigned)h->sourceParam,
      (unsigned long)h->timelineSeq, (unsigned long)h->dayKey, (unsigned long)h->uptimeSec,
      (unsigned)h->visualId, visualAssetKey(h->visualId),
      replayAvailName(h->replayAvail),
      ((h->flags & HL_FLAG_PINNED) != 0) ? "true" : "false",
      ((h->flags & HL_FLAG_RARE) != 0) ? "true" : "false");
  }

private:
  bool capture(const HighlightInput& in, uint32_t nowMs, bool urgent) {
    uint32_t newId = 0;
    uint32_t nowSec = nowMs / 1000UL;
    bool ok = captureHighlightInBlob(data_, in, nowSec, readLocalDayKey(), &newId);
    if (ok) {
      storage_.markChanged(data_, nowMs, urgent);
      Serial.printf("[HL] +#%lu [%s/%s] frm=%u sc=%u prm=%u vis=%s tl=%lu cnt=%u/%u\n",
                    (unsigned long)newId, typeName(in.type), resultName(in.result),
                    (unsigned)in.charForm, (unsigned)in.score, (unsigned)in.sourceParam,
                    visualAssetKey(in.visualId), (unsigned long)in.timelineSeq,
                    (unsigned)data_.count, (unsigned)HIGHLIGHT_CAPACITY);
    }
    return ok;
  }

  static uint32_t readLocalDayKey() {
    struct tm ti;
    if (!getLocalTime(&ti, 0)) return 0;
    int y = ti.tm_year + 1900, m = ti.tm_mon + 1, d = ti.tm_mday;
    if (y < 2024 || y > 2099 || m < 1 || m > 12 || d < 1 || d > 31) return 0;
    return (uint32_t)y * 10000UL + (uint32_t)m * 100UL + (uint32_t)d;
  }

  HighlightStorage storage_;
  HighlightBlob    data_;
};

} // namespace HighlightMod
