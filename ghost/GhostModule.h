#pragma once
#include <Arduino.h>
#include <time.h>
#include "GhostTypes.h"
#include "GhostStorage.h"
#include "../personality/PersonalityModule.h"

// ============================================================================
// ghost/GhostModule.h
// DeskBuddy Evolution Phase 6 — Personal Ghost Rival Engine.
//
// Design Guarantees:
//   - Competes ONLY against the user's own real previous best Classic runs.
//   - Strict isolation: modified runs (mod != 0) NEVER overwrite Ghost records
//     and Ghost records NEVER alter normal hs0..hs10 or tournament records.
//   - Compact 12-checkpoint time-sampled pace curve (2.5s intervals) provides
//     real-time OLED pace comparison without full-state memory overhead.
//   - Duplicate-run guard prevents double recording on repeated callbacks.
//   - Integrates with existing Personality & Bond context (no rival manager).
// ============================================================================

namespace GhostMod {

class GhostModule {
public:
  void begin(PersonalityMod::PersonalityModule* pers) {
    pers_ = pers;
    storage_.load(data_);
    Serial.printf("[GHOST] Loaded: records=%u/%u wins=%u runs=%u bestStreak=%u\n",
                  (unsigned)recordsSetCount(), (unsigned)GHOST_SLOT_COUNT,
                  (unsigned)data_.totalGhostWins, (unsigned)data_.totalGhostRuns,
                  (unsigned)data_.bestStreak);
  }

  void service(uint32_t nowMs) { storage_.service(nowMs); }
  bool flushIfDirty(uint32_t nowMs) { return storage_.flushIfDirty(nowMs); }

  // Called when a 1P game starts (Classic unmodified runs only!)
  void beginRun(GameId gameId, uint8_t activeMod, uint32_t nowMs) {
    runActive_   = false;
    runFinished_ = false;
    runSlot_     = gameIdToGhostSlot(gameId);
    memset(curPace_, 0, sizeof(curPace_));
    if (activeMod != 0 || runSlot_ == 0xFF) return; // Modified or unsupported game -> stay idle!

    runActive_    = true;
    runStartMs_   = nowMs;
    nextSampleIdx_= 0;
    runId_++;
  }

  // Called in 60 FPS loop during active 1P gameplay (zero heap, O(1)!)
  // Returns live HUD comparison string in outHud (empty if no Ghost yet or unsupported)
  void updateLivePace(int curScore, uint32_t nowMs, char* outHud, size_t hudCap) {
    if (outHud && hudCap > 0) outHud[0] = '\0';
    if (!runActive_ || runSlot_ >= GHOST_SLOT_COUNT) return;

    uint32_t elapsed = nowMs - runStartMs_;
    while (nextSampleIdx_ < GHOST_PACE_SAMPLES &&
           elapsed >= (uint32_t)(nextSampleIdx_ + 1U) * GHOST_SAMPLE_MS) {
      curPace_[nextSampleIdx_] = (uint16_t)max(0, curScore);
      nextSampleIdx_++;
    }

    const GhostRecord& rec = data_.records[runSlot_];
    const GhostGameSpec& sp = GHOST_SPECS[runSlot_];
    if (!rec.hasRecord || !outHud || hudCap < 10) return;

    if (sp.method == GMETH_BENCHMARK) {
      snprintf(outHud, hudCap, "G:%ums", (unsigned)rec.bestMetric);
      return;
    }

    if (curScore > (int)rec.bestMetric) {
      snprintf(outHud, hudCap, "G:+%d*", curScore - (int)rec.bestMetric);
      return;
    }

    if (sp.method == GMETH_PACE_CURVE) {
      int ghostAtNow = expectedGhostScoreAt(rec, elapsed);
      int diff = curScore - ghostAtNow;
      if (diff >= 0) snprintf(outHud, hudCap, "G:+%d", diff);
      else           snprintf(outHud, hudCap, "G:%d", diff);
    } else {
      // Milestone progress target (Memory Seq)
      snprintf(outHud, hudCap, "G:%u", (unsigned)rec.bestMetric);
    }
  }

  // Called once when a 1P game finishes; ignores modified runs & duplicate calls!
  GhostRunSummary finishRun(GameId gameId, int score, uint8_t activeMod, uint32_t nowMs) {
    GhostRunSummary sum;
    uint8_t slot = gameIdToGhostSlot(gameId);
    if (activeMod != 0 || slot == 0xFF) return sum;
    if (runFinished_ && slot == runSlot_) return sum; // Duplicate-completion guard!

    // If finishRun is invoked via CLI/test without prior beginRun, initialize timing cleanly
    uint32_t durMs = runActive_ ? (nowMs - runStartMs_) : 10000UL;
    runActive_   = false;
    runFinished_ = true;
    runSlot_     = slot;

    // Ignore invalid 0ms Reaction false-start fouls (score >= 9999 or <= 0)
    const GhostGameSpec& sp = GHOST_SPECS[slot];
    if (sp.lowerIsBetter && (score <= 0 || score >= 9999)) {
      return sum;
    }
    if (!sp.lowerIsBetter && score < 0) score = 0;

    // Fill final checkpoint with end-of-run score
    if (nextSampleIdx_ < GHOST_PACE_SAMPLES) {
      curPace_[nextSampleIdx_] = (uint16_t)min(score, 65000);
    }

    sum.supported = true;
    GhostRecord& rec = data_.records[slot];
    uint16_t metric  = (uint16_t)min(score, 65000);
    uint16_t durDs   = (uint16_t)min<uint32_t>(durMs / 100UL, 60000UL);
    uint32_t dayKey  = readLocalDayKey();

    rec.attempts++;
    rec.lastMetric = metric;
    data_.totalGhostRuns++;
    data_.lastSlot = slot;

    if (!rec.hasRecord) {
      // First personal Ghost created!
      rec.hasRecord      = 1;
      rec.bestMetric     = metric;
      rec.prevBestMetric = 0;
      rec.bestDurationDs = durDs;
      rec.winStreak      = 0;
      rec.lastDay        = dayKey;
      copyPaceCurve(rec, metric, durMs);

      sum.outcome  = GOUT_FIRST_SET;
      sum.delta    = 0;
      sum.prevBest = 0;
      sum.newBest  = metric;
      snprintf(sum.banner, sizeof(sum.banner), "GHOST SET!");
      snprintf(sum.caption, sizeof(sum.caption), "Ghost saved! Race me");
    } else {
      bool beat = sp.lowerIsBetter ? (metric < rec.bestMetric) : (metric > rec.bestMetric);
      bool tied = (metric == rec.bestMetric);
      int  diff = sp.lowerIsBetter ? ((int)rec.bestMetric - (int)metric) : ((int)metric - (int)rec.bestMetric);

      sum.prevBest = rec.bestMetric;
      sum.delta    = diff;

      if (beat) {
        rec.prevBestMetric = rec.bestMetric;
        rec.bestMetric     = metric;
        rec.bestDurationDs = durDs;
        rec.ghostWins++;
        if (rec.winStreak < 99) rec.winStreak++;
        if (rec.winStreak > data_.bestStreak) data_.bestStreak = rec.winStreak;
        rec.lastDay        = dayKey;
        data_.totalGhostWins++;
        copyPaceCurve(rec, metric, durMs);

        sum.outcome = GOUT_BEAT_GHOST;
        sum.newBest = metric;
        if (sp.lowerIsBetter) {
          snprintf(sum.banner, sizeof(sum.banner), "GHOST -%dms!", diff);
        } else {
          snprintf(sum.banner, sizeof(sum.banner), "BEAT GHOST +%d!", diff);
        }
        formatRivalReaction(true, rec.winStreak, sum.caption, sizeof(sum.caption));
      } else if (tied) {
        rec.winStreak = 0;
        sum.outcome   = GOUT_TIED_GHOST;
        sum.newBest   = rec.bestMetric;
        snprintf(sum.banner, sizeof(sum.banner), "TIED GHOST!");
        snprintf(sum.caption, sizeof(sum.caption), "Neck and neck!");
      } else {
        rec.winStreak = 0;
        sum.outcome   = GOUT_GHOST_AHEAD;
        sum.newBest   = rec.bestMetric;
        int gap = -diff;
        if (sp.lowerIsBetter) {
          snprintf(sum.banner, sizeof(sum.banner), "GHOST +%dms", gap);
        } else {
          snprintf(sum.banner, sizeof(sum.banner), "GHOST +%d", gap);
        }
        formatRivalReaction(false, 0, sum.caption, sizeof(sum.caption));
      }
    }

    data_.lastOutcome = (uint8_t)sum.outcome;
    data_.lastDelta   = (int16_t)constrain(sum.delta, -32000, 32000);
    storage_.markChanged(data_, nowMs, sum.outcome == GOUT_BEAT_GHOST || sum.outcome == GOUT_FIRST_SET);

    // Friendly rival personality integration (uses existing Personality + Bond, zero duplicate!)
    if (pers_ && sum.caption[0]) {
      pers_->setCaption(sum.caption, nowMs, 2800UL);
    }

    Serial.printf("[GHOST] %s (%s) score=%u prev=%u best=%u delta=%+d streak=%u\n",
                  sp.name, outcomeName(sum.outcome), (unsigned)metric,
                  (unsigned)sum.prevBest, (unsigned)sum.newBest, sum.delta,
                  (unsigned)rec.winStreak);
    return sum;
  }

  // --- Read-Only Queries ---
  uint8_t recordsSetCount() const {
    uint8_t c = 0;
    for (uint8_t i = 0; i < GHOST_SLOT_COUNT; i++) if (data_.records[i].hasRecord) c++;
    return c;
  }

  const GhostRecord& recordAt(uint8_t slot) const {
    return data_.records[slot % GHOST_SLOT_COUNT];
  }

  GhostSnapshot snapshot() const {
    GhostSnapshot s;
    s.recordsSet     = recordsSetCount();
    s.totalGhostWins = data_.totalGhostWins;
    s.totalGhostRuns = data_.totalGhostRuns;
    s.bestStreak     = data_.bestStreak;
    s.lastSlot       = data_.lastSlot;
    s.lastOutcome    = data_.lastOutcome;
    s.lastDelta      = data_.lastDelta;
    s.dirty          = storage_.isDirty();
    s.nvsWriteCount  = storage_.writeCount();
    return s;
  }

  // Compact fixed-buffer JSON for GET /api/ghost (zero heap, verified untruncated!)
  int formatGhostJson(char* buf, size_t cap) const {
    GhostSnapshot s = snapshot();
    size_t pos = 0;
    auto app = [&](const char* fmt, ...) {
      if (pos >= cap) return;
      va_list ap;
      va_start(ap, fmt);
      int w = vsnprintf(buf + pos, cap - pos, fmt, ap);
      va_end(ap);
      if (w > 0) pos += (size_t)w;
    };

    const char* lastGame = (s.lastSlot < GHOST_SLOT_COUNT) ? GHOST_SPECS[s.lastSlot].name : "None";
    app("{\"set\":%u,\"tot\":%u,\"wins\":%u,\"runs\":%u,\"streak\":%u,"
        "\"lastGame\":\"%s\",\"lastOut\":\"%s\",\"lastDelta\":%d,\"games\":[",
        (unsigned)s.recordsSet, (unsigned)GHOST_SLOT_COUNT,
        (unsigned)s.totalGhostWins, (unsigned)s.totalGhostRuns, (unsigned)s.bestStreak,
        lastGame, outcomeName((GhostOutcome)s.lastOutcome), (int)s.lastDelta);

    for (uint8_t i = 0; i < GHOST_SLOT_COUNT; i++) {
      const GhostGameSpec& sp = GHOST_SPECS[i];
      const GhostRecord&   r  = data_.records[i];
      app("%s{\"s\":%u,\"g\":%u,\"has\":%u,\"best\":%u,\"prev\":%u,\"last\":%u,"
          "\"dur\":%u,\"w\":%u,\"att\":%u,\"st\":%u,\"dt\":%lu}",
          (i > 0) ? "," : "", (unsigned)i, (unsigned)sp.gameId,
          (unsigned)r.hasRecord, (unsigned)r.bestMetric, (unsigned)r.prevBestMetric,
          (unsigned)r.lastMetric, (unsigned)r.bestDurationDs,
          (unsigned)r.ghostWins, (unsigned)r.attempts, (unsigned)r.winStreak,
          (unsigned long)r.lastDay);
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

  void copyPaceCurve(GhostRecord& rec, uint16_t finalMetric, uint32_t durMs) const {
    bool anySample = false;
    for (uint8_t i = 0; i < GHOST_PACE_SAMPLES; i++) {
      if (curPace_[i] > 0) anySample = true;
    }
    if (anySample) {
      uint16_t hi = 0;
      for (uint8_t i = 0; i < GHOST_PACE_SAMPLES; i++) {
        if (curPace_[i] > hi) hi = curPace_[i];
        rec.pace[i] = hi;
      }
      rec.pace[GHOST_PACE_SAMPLES - 1] = max(hi, finalMetric);
    } else {
      // Smooth linear fallback curve when run ended quickly (<2.5s) or via direct test
      uint32_t span = max<uint32_t>(durMs, GHOST_SAMPLE_MS);
      for (uint8_t i = 0; i < GHOST_PACE_SAMPLES; i++) {
        uint32_t t = (uint32_t)(i + 1U) * GHOST_SAMPLE_MS;
        uint32_t frac = min<uint32_t>(100UL, (t * 100UL) / span);
        rec.pace[i] = (uint16_t)((finalMetric * frac) / 100UL);
      }
    }
  }

  static int expectedGhostScoreAt(const GhostRecord& rec, uint32_t elapsedMs) {
    uint32_t idx = elapsedMs / GHOST_SAMPLE_MS;
    if (idx >= GHOST_PACE_SAMPLES) return (int)rec.bestMetric;
    uint16_t prevVal = (idx == 0) ? 0 : rec.pace[idx - 1];
    uint16_t nextVal = rec.pace[idx];
    uint32_t rem     = elapsedMs % GHOST_SAMPLE_MS;
    return (int)prevVal + (int)(((int32_t)(nextVal - prevVal) * (int32_t)rem) / (int32_t)GHOST_SAMPLE_MS);
  }

  void formatRivalReaction(bool beat, uint8_t streak, char* out, size_t cap) {
    uint8_t bond = pers_ ? pers_->bondLevel() : 0;
    uint8_t pick = (reactStep_++) % 3U;
    if (beat) {
      if (streak >= 3) {
        snprintf(out, cap, "%ux PB STREAK! Wow!", (unsigned)streak);
      } else if (bond >= 3) {
        static const char* const L[] = { "My rival pal won!", "Unstoppable duo!", "New PB legend!" };
        snprintf(out, cap, "%s", L[pick]);
      } else {
        static const char* const L[] = { "Outpaced Ghost!", "New record! Nice!", "Ghost beaten!" };
        snprintf(out, cap, "%s", L[pick]);
      }
    } else {
      if (bond >= 3) {
        static const char* const L[] = { "Almost beat me!", "Ghost holds on!", "One more try pal!" };
        snprintf(out, cap, "%s", L[pick]);
      } else {
        static const char* const L[] = { "Ghost stays ahead", "Chase that PB!", "So close! Retry!" };
        snprintf(out, cap, "%s", L[pick]);
      }
    }
  }

  PersonalityMod::PersonalityModule* pers_          = nullptr;
  GhostStorage                       storage_;
  GhostBlob                          data_;
  bool                               runActive_     = false;
  bool                               runFinished_   = false;
  uint8_t                            runSlot_       = 0xFF;
  uint32_t                           runStartMs_    = 0;
  uint8_t                            nextSampleIdx_ = 0;
  uint16_t                           curPace_[GHOST_PACE_SAMPLES] = {0};
  uint32_t                           runId_         = 0;
  uint8_t                            reactStep_     = 0;
};

} // namespace GhostMod
