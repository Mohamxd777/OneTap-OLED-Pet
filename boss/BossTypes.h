#pragma once
#include <Arduino.h>
#include <stdint.h>

// ============================================================================
// boss/BossTypes.h
// DeskBuddy v1.0 Phase 6 — Boss Battles Fixed-Size Types & Metadata.
// Zero heap allocations; all boss tables reside in const/PROGMEM flash.
// ============================================================================

namespace BossMod {

enum BossId : uint8_t {
  BOSS_GLITCH_BUG  = 0, // Tier 1: Fast pixel swarm glitch bot (Always unlocked)
  BOSS_FROST_GOLEM = 1, // Tier 2: Blizzard icicle guardian (Unlock: Beat Glitch OR Buddy Bot)
  BOSS_MEGA_DJ     = 2, // Tier 3: Dual-turntable bass titan (Unlock: Beat Frost OR Elite Bot)
  BOSS_COUNT       = 3
};

enum BossPhase : uint8_t {
  BPHASE_SELECT = 0, // Boss Hub / Selection screen
  BPHASE_INTRO,      // Dramatic entrance animation + warning banner
  BPHASE_BATTLE,     // Active 60 FPS real-time boss arena
  BPHASE_VICTORY,    // Boss defeated explosion + XP reward summary
  BPHASE_DEFEAT,     // Try again + personality pep talk
  BPHASE_ENDING      // Grand Desk Legend ending celebration (all 3 cleared!)
};

struct BossDef {
  BossId      id;
  const char* name;
  const char* tagline;
  uint16_t    maxHp;
  uint16_t    firstClearXp;
  uint16_t    replayXp;
  uint16_t    attackIntervalMs;
  float       projSpeed;
};

static const BossDef BOSS_DEFS[BOSS_COUNT] = {
  { BOSS_GLITCH_BUG,  "Glitch Bug",  "Pixel Swarm",  60,  60, 20, 1450, 56.0f },
  { BOSS_FROST_GOLEM, "Frost Golem", "Ice Titan",    90,  90, 30, 1280, 64.0f },
  { BOSS_MEGA_DJ,     "Mega DJ Bot", "Bass Overlord",120, 130, 45, 1120, 72.0f }
};

inline bool isValidBossId(int32_t idx) {
  return idx >= 0 && idx < (int32_t)BOSS_COUNT;
}

inline const char* bossName(BossId id) {
  return ((uint8_t)id < BOSS_COUNT) ? BOSS_DEFS[(uint8_t)id].name : "Boss";
}

inline uint8_t countClearedBits(uint8_t mask) {
  uint8_t c = 0;
  for (uint8_t i = 0; i < BOSS_COUNT; i++) {
    if (mask & (1U << i)) c++;
  }
  return c;
}

inline const char* rankTitleForMask(uint8_t defeatedMask) {
  uint8_t c = countClearedBits(defeatedMask);
  if (c >= 3) return "Desk Legend";
  if (c == 2) return "Frost Breaker";
  if (c == 1) return "Bug Buster";
  return "Rookie";
}

// Fixed-size persisted NVS blob stored atomically in isolated namespace "boss_v1"
struct BossBlob {
  uint8_t  version         = 1;
  uint8_t  defeatedMask    = 0;     // Bit i = Boss i defeated at least once
  uint8_t  rewardClaimMask = 0;     // Bit i = Boss i first-clear bonus already claimed
  uint8_t  endingSeen      = 0;     // 1 = Grand ending triggered at least once
  uint16_t totalAttempts   = 0;
  uint16_t totalWins       = 0;
  uint16_t bestCombo       = 0;
  uint16_t bestTimeSec[BOSS_COUNT] = {0, 0, 0};
  uint32_t checksum        = 0;
};

inline uint32_t computeBossChecksum(const BossBlob& b) {
  const uint8_t* p = reinterpret_cast<const uint8_t*>(&b);
  size_t len = sizeof(BossBlob) - sizeof(b.checksum);
  uint32_t h = 2166136261UL;
  for (size_t i = 0; i < len; i++) {
    h ^= p[i];
    h *= 16777619UL;
  }
  return h;
}

struct BossSnapshot {
  uint8_t  defeatedMask   = 0;
  uint8_t  clearedCount   = 0;
  uint8_t  unlockedMask   = 1;
  uint16_t totalAttempts  = 0;
  uint16_t totalWins      = 0;
  uint16_t bestCombo      = 0;
  bool     endingUnlocked = false;
  bool     dirty          = false;
  uint32_t nvsWriteCount  = 0;
};

} // namespace BossMod
