#pragma once
#include <Arduino.h>
#include <stdint.h>
#include "../games.h"

// ============================================================================
// ghost/GhostTypes.h
// DeskBuddy Evolution Phase 6 — Personal Ghost Rival System.
//
// Lets the user race against their own previous best performances across
// the 9 compatible Solo 1P games (excluding fixed-cap CPU matches, 2P human
// duels, and Boss Arena so comparisons are always meaningful and honest).
//
// Zero dynamic heap allocations; isolated NVS namespace "ghost_v1" keeps
// Ghost records strictly separate from normal hs0..hs10 and modified records!
// ============================================================================

namespace GhostMod {

static constexpr uint8_t GHOST_SLOT_COUNT   = 9;
static constexpr uint8_t GHOST_PACE_SAMPLES = 12;   // 12 checkpoints @ 2.5s = 30s live pace curve
static constexpr uint32_t GHOST_SAMPLE_MS   = 2500UL;

enum GhostMethod : uint8_t {
  GMETH_PACE_CURVE = 0, // Live 2.5s time-sampled score pace comparison (action games)
  GMETH_BENCHMARK  = 1, // Direct millisecond benchmark, lower is better (Reaction Test)
  GMETH_MILESTONE  = 2  // Milestone/round progress target (Memory Sequence)
};

enum GhostOutcome : uint8_t {
  GOUT_NONE        = 0,
  GOUT_FIRST_SET   = 1, // First personal Ghost created
  GOUT_BEAT_GHOST  = 2, // Beat personal best & replaced Ghost!
  GOUT_TIED_GHOST  = 3, // Matched personal best
  GOUT_GHOST_AHEAD = 4  // Ghost remained ahead
};

struct GhostGameSpec {
  uint8_t     slot;
  GameId      gameId;
  const char* name;
  const char* metricUnit;
  GhostMethod method;
  bool        lowerIsBetter;
};

static const GhostGameSpec GHOST_SPECS[GHOST_SLOT_COUNT] = {
  { 0, GAME_FLAPPY,   "Flappy Bird",   "pipes", GMETH_PACE_CURVE, false },
  { 1, GAME_DINO,     "Chrome Dino",   "dist",  GMETH_PACE_CURVE, false },
  { 2, GAME_SNAKE,    "Snake",         "pts",   GMETH_PACE_CURVE, false },
  { 3, GAME_BREAKOUT, "Breakout",      "bricks",GMETH_PACE_CURVE, false },
  { 4, GAME_SPACE,    "Space Blaster", "kills", GMETH_PACE_CURVE, false },
  { 5, GAME_METEOR,   "Meteor Dodge",  "dodge", GMETH_PACE_CURVE, false },
  { 6, GAME_REACTION, "Reaction Test", "ms",    GMETH_BENCHMARK,  true  },
  { 7, GAME_DJ_BEAT,  "DJ Beat Drop",  "beats", GMETH_PACE_CURVE, false },
  { 8, GAME_MEMORY,   "Memory Seq",    "pts",   GMETH_MILESTONE,  false }
};

inline uint8_t gameIdToGhostSlot(GameId id) {
  for (uint8_t i = 0; i < GHOST_SLOT_COUNT; i++) {
    if (GHOST_SPECS[i].gameId == id) return i;
  }
  return 0xFF; // Unsupported (Ping Pong 1P, Tennis 1P)
}

inline bool isGhostSupportedGame(GameId id) {
  return gameIdToGhostSlot(id) != 0xFF;
}

inline const char* outcomeName(GhostOutcome o) {
  switch (o) {
    case GOUT_FIRST_SET:   return "GHOST SET";
    case GOUT_BEAT_GHOST:  return "BEAT GHOST";
    case GOUT_TIED_GHOST:  return "TIED GHOST";
    case GOUT_GHOST_AHEAD: return "GHOST AHEAD";
    default:               return "NONE";
  }
}

struct GhostRecord {
  uint8_t  hasRecord      = 0;  // 0 = no ghost yet, 1 = active personal ghost
  uint8_t  winStreak      = 0;  // Consecutive PB breaks on this game
  uint16_t bestMetric     = 0;  // Personal Ghost benchmark (lowest ms for Reaction)
  uint16_t prevBestMetric = 0;  // Previous PB before latest improvement (0 if first)
  uint16_t lastMetric     = 0;  // Most recent completed Classic run
  uint16_t bestDurationDs = 0;  // PB run duration in deciseconds (0.1s)
  uint16_t ghostWins      = 0;  // Times player beat their own Ghost
  uint16_t attempts       = 0;  // Total Classic Ghost runs completed
  uint16_t pace[GHOST_PACE_SAMPLES] = {0}; // 2.5s interval checkpoints of PB run
  uint32_t lastDay        = 0;  // YYYYMMDD of latest record
};

// Fixed-size persisted blob (isolated NVS namespace "ghost_v1")
struct GhostBlob {
  uint8_t     version        = 1;
  uint8_t     lastSlot       = 0xFF;
  uint8_t     lastOutcome    = (uint8_t)GOUT_NONE;
  uint8_t     bestStreak     = 0;
  int16_t     lastDelta      = 0; // Positive = improvement over Ghost
  uint16_t    totalGhostWins = 0;
  uint16_t    totalGhostRuns = 0;
  GhostRecord records[GHOST_SLOT_COUNT];
  uint32_t    checksum       = 0;
};

inline uint32_t computeGhostChecksum(const GhostBlob& b) {
  const uint8_t* p = reinterpret_cast<const uint8_t*>(&b);
  size_t len = sizeof(GhostBlob) - sizeof(b.checksum);
  uint32_t h = 2166136261UL;
  for (size_t i = 0; i < len; i++) {
    h ^= p[i];
    h *= 16777619UL;
  }
  return h;
}

struct GhostRunSummary {
  bool         supported  = false;
  GhostOutcome outcome    = GOUT_NONE;
  int          delta      = 0; // >0 = player beat Ghost by delta; <0 = Ghost ahead
  uint16_t     prevBest   = 0;
  uint16_t     newBest    = 0;
  char         banner[24] = ""; // Compact OLED Game Over tag
  char         caption[28]= ""; // Friendly rival caption for Home / Personality
};

struct GhostSnapshot {
  uint8_t  recordsSet     = 0;
  uint16_t totalGhostWins = 0;
  uint16_t totalGhostRuns = 0;
  uint8_t  bestStreak     = 0;
  uint8_t  lastSlot       = 0xFF;
  uint8_t  lastOutcome    = 0;
  int16_t  lastDelta      = 0;
  bool     dirty          = false;
  uint32_t nvsWriteCount  = 0;
};

} // namespace GhostMod
