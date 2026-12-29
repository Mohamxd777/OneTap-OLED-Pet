#pragma once
#include <Arduino.h>
#include <stdint.h>
#include "../eyes.h"
#include "../sound.h"

// ============================================================================
// personality/PersonalityTypes.h
// DeskBuddy Evolution Phase 1 — Deep Local Personality AI & Memory Types.
//
// Preserves 100% of v1.0 Phase 2 PersonalityType & PersonalityContext values,
// and extends with local memory, rarity-tiered reactions, returning-session
// detection, behavioral patterns, and Evolution-stage scaling (zero cloud!).
// ============================================================================

namespace PersonalityMod {

enum PersonalityType : uint8_t {
  PERS_PLAYFUL     = 0,
  PERS_FOCUSED     = 1,
  PERS_SLEEPY      = 2,
  PERS_COMPETITIVE = 3,
  PERS_COUNT       = 4
};

inline bool isValidPersonality(int32_t idx) {
  return idx >= 0 && idx < (int32_t)PERS_COUNT;
}

inline const char* personalityName(PersonalityType p) {
  switch (p) {
    case PERS_PLAYFUL:     return "Playful";
    case PERS_FOCUSED:     return "Focused";
    case PERS_SLEEPY:      return "Sleepy";
    case PERS_COMPETITIVE: return "Competitive";
    default:               return "Playful";
  }
}

inline const char* personalityDesc(PersonalityType p) {
  switch (p) {
    case PERS_PLAYFUL:     return "Energetic & fun";
    case PERS_FOCUSED:     return "Calm & minimal";
    case PERS_SLEEPY:      return "Slow & cozy";
    case PERS_COMPETITIVE: return "Hype & driven";
    default:               return "Energetic & fun";
  }
}

// Organic behavioral pattern developed over time from real user habits
enum BehaviorPattern : uint8_t {
  PAT_BALANCED = 0,
  PAT_GAMER,
  PAT_ZEN_FOCUS,
  PAT_CUDDLE_PAL,
  PAT_EXPLORER,
  PAT_COUNT
};

inline const char* patternName(BehaviorPattern bp) {
  switch (bp) {
    case PAT_GAMER:      return "Arcade Ace";
    case PAT_ZEN_FOCUS:  return "Zen Worker";
    case PAT_CUDDLE_PAL: return "Cuddle Pal";
    case PAT_EXPLORER:   return "World Scout";
    default:             return "Balanced";
  }
}

// Reaction rarity tiers (used with anti-repetition cooldowns!)
enum ReactionRarity : uint8_t {
  RARITY_COMMON   = 0,
  RARITY_UNCOMMON = 1, // Memory-aware / pattern-aware reactions
  RARITY_RARE     = 2  // Unexpected surprise reactions (strict cooldown!)
};

inline const char* rarityName(ReactionRarity r) {
  switch (r) {
    case RARITY_UNCOMMON: return "UNCOMMON";
    case RARITY_RARE:     return "RARE";
    default:              return "COMMON";
  }
}

// Lightweight contextual event interface (0..10 preserved unchanged!)
enum PersonalityContext : uint8_t {
  PCTX_IDLE_TICK = 0,
  PCTX_USER_TAP,
  PCTX_USER_CUDDLE,
  PCTX_GAME_ENTER,
  PCTX_GAME_WIN,
  PCTX_GAME_LOSE,
  PCTX_GAME_HIGHSCORE,
  PCTX_RETURN_HOME,
  PCTX_FOCUS_START,
  PCTX_FOCUS_DONE,
  PCTX_LATE_HOUR,
  // Evolution Phase 1 extended contexts:
  PCTX_SESSION_RETURN,
  PCTX_BOSS_WIN,
  PCTX_BOSS_LOSE,
  PCTX_MILESTONE_ACH,
  PCTX_EVOLUTION_UP,
  PCTX_WORLD_DISCOVERY
};

struct PersonalityProfile {
  uint16_t idleCadenceScalePct; // 100 = baseline; <100 livelier, >100 calmer/slower
  bool     subtleFeedback;      // true -> softer/minimal SFX & calmer transitions
  Emotion  defaultHomeEmotion;  // Baseline expression when returning to Home
};

struct PersonalityReaction {
  Emotion        emotion     = EMO_NORMAL;
  ActivityScene  scene       = SCENE_NONE;
  SoundEffect    sfx         = SFX_NONE;
  uint16_t       holdMs      = 2200;
  const char*    tag         = "";
  bool           preferScene = false;
  ReactionRarity rarity      = RARITY_COMMON;
  char           line[28]    = ""; // Optional compact memory/AI caption for OLED!
};

// Fixed-size v2 memory blob persisted atomically in isolated NVS namespace "pers_cfg"
struct PersonalityMemoryBlob {
  uint8_t  version          = 2;
  uint8_t  activeType       = (uint8_t)PERS_PLAYFUL;
  uint8_t  lastGameId       = 0xFF;  // 0xFF = none remembered yet
  uint8_t  lastGameFlags    = 0;     // bit0=is2P, bit1=won
  uint8_t  lastBossId       = 0xFF;  // 0xFF = none defeated yet
  uint8_t  lastAchId        = 0xFF;  // 0xFF = none remembered yet
  uint8_t  lastWorldArea    = 0;     // Last visited Living World area
  uint8_t  winStreak        = 0;
  uint8_t  lossStreak       = 0;
  uint8_t  pattern          = (uint8_t)PAT_BALANCED;
  uint16_t gameSessions     = 0;
  uint16_t focusSessions    = 0;
  uint16_t cuddleSessions   = 0;
  uint16_t worldVisits      = 0;
  uint16_t rareCount        = 0;
  uint16_t returnCount      = 0;
  uint32_t lastSeenEpoch    = 0;     // Valid unix epoch for cross-reboot absence detection
  uint32_t checksum         = 0;
};

inline uint32_t computePersBlobChecksum(const PersonalityMemoryBlob& b) {
  const uint8_t* p = reinterpret_cast<const uint8_t*>(&b);
  size_t len = sizeof(PersonalityMemoryBlob) - sizeof(b.checksum);
  uint32_t h = 2166136261UL;
  for (size_t i = 0; i < len; i++) {
    h ^= p[i];
    h *= 16777619UL;
  }
  return h;
}

struct PersonalitySnapshot {
  PersonalityType active        = PERS_PLAYFUL;
  BehaviorPattern pattern       = PAT_BALANCED;
  uint8_t         lastGameId    = 0xFF;
  uint8_t         lastBossId    = 0xFF;
  uint8_t         lastAchId     = 0xFF;
  uint8_t         winStreak     = 0;
  uint16_t        rareCount     = 0;
  uint16_t        returnCount   = 0;
  bool            dirty         = false;
  uint32_t        nvsWriteCount = 0;
};

} // namespace PersonalityMod
