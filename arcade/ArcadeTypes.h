#pragma once
#include <Arduino.h>
#include <stdint.h>
#include "../games.h"

// ============================================================================
// arcade/ArcadeTypes.h
// DeskBuddy Evolution Phase 2 — Arcade Championship, Modifiers & Secret Room
// Fixed-size, zero-heap types and cross-game calibrated scoring tables.
// ============================================================================

namespace ArcadeMod {

enum TournamentFormat : uint8_t {
  TOURN_NONE       = 0,
  TOURN_1P_3ROUND  = 1,
  TOURN_1P_5ROUND  = 2,
  TOURN_2P_3ROUND  = 3,
  TOURN_BOSS_RUSH  = 4
};

enum GameModifier : uint8_t {
  MOD_NONE        = 0, // Classic unmodified gameplay (normal high scores preserved!)
  MOD_SPEED       = 1, // 1.38x fast action speed (+35% tournament pts)
  MOD_REVERSE     = 2, // Inverted hold-paddle controls (+40% pts; hold games only!)
  MOD_ONE_LIFE    = 3, // Single miss = instant Game Over (+50% pts)
  MOD_RANDOM_DIFF = 4, // Dynamic cadence shifts every 4s (+30% pts)
  MOD_SURVIVAL    = 5, // Progressive +4%/sec speed ramp (+45% pts)
  MOD_BOSS_RUSH   = 6, // 3-Boss consecutive gauntlet (+60% pts)
  MOD_COUNT       = 7
};

inline bool isValidModifier(int32_t m) {
  return m >= 0 && m < (int32_t)MOD_COUNT;
}

inline const char* modifierName(GameModifier m) {
  switch (m) {
    case MOD_SPEED:       return "Speed Rush";
    case MOD_REVERSE:     return "Reverse Ctrl";
    case MOD_ONE_LIFE:    return "One-Life";
    case MOD_RANDOM_DIFF: return "Random Diff";
    case MOD_SURVIVAL:    return "Survival";
    case MOD_BOSS_RUSH:   return "Boss Rush";
    default:              return "Classic";
  }
}

inline const char* modifierDesc(GameModifier m) {
  switch (m) {
    case MOD_SPEED:       return "1.38x fast physics (+35%)";
    case MOD_REVERSE:     return "Flipped paddle (+40%)";
    case MOD_ONE_LIFE:    return "1 miss = out (+50%)";
    case MOD_RANDOM_DIFF: return "Shifting pace (+30%)";
    case MOD_SURVIVAL:    return "Endless ramp (+45%)";
    case MOD_BOSS_RUSH:   return "3 bosses in a row (+60%)";
    default:              return "Standard rules (1.0x)";
  }
}

inline uint16_t modifierScorePct(GameModifier m) {
  switch (m) {
    case MOD_SPEED:       return 135;
    case MOD_REVERSE:     return 140;
    case MOD_ONE_LIFE:    return 150;
    case MOD_RANDOM_DIFF: return 130;
    case MOD_SURVIVAL:    return 145;
    case MOD_BOSS_RUSH:   return 160;
    default:              return 100;
  }
}

// Strict compatibility matrix — prevents unfair or impossible game+modifier pairings!
inline uint8_t compatModifiersMaskForGame(GameId g) {
  uint8_t m = (1U << MOD_NONE);
  switch (g) {
    case GAME_PONG:
    case GAME_BREAKOUT:
    case GAME_SPACE:
    case GAME_METEOR:
    case GAME_TENNIS_1P:
      // Hold-paddle / action games support Speed, Reverse, One-Life, Random, Survival!
      m |= (1U << MOD_SPEED) | (1U << MOD_REVERSE) | (1U << MOD_ONE_LIFE) |
           (1U << MOD_RANDOM_DIFF) | (1U << MOD_SURVIVAL);
      break;
    case GAME_FLAPPY:
    case GAME_DINO:
    case GAME_SNAKE:
      // Tap/turn action games support Speed, One-Life, Random, Survival (NOT Reverse!)
      m |= (1U << MOD_SPEED) | (1U << MOD_ONE_LIFE) | (1U << MOD_RANDOM_DIFF) | (1U << MOD_SURVIVAL);
      break;
    case GAME_DJ_BEAT:
      // Rhythm game supports Speed, One-Life, Random (NOT Reverse or endless Survival)
      m |= (1U << MOD_SPEED) | (1U << MOD_ONE_LIFE) | (1U << MOD_RANDOM_DIFF);
      break;
    case GAME_REACTION:
    case GAME_MEMORY:
      // Pure reaction/memory games remain Classic (100% fair timing & pads)
      break;
    default:
      break;
  }
  return m;
}

inline bool isModifierCompatibleWithGame(GameId g, GameModifier mod) {
  if ((uint8_t)mod >= MOD_COUNT) return false;
  return (compatModifiersMaskForGame(g) & (1U << (uint8_t)mod)) != 0;
}

// Calibrated fair cross-game normalized scoring (0..100 base + win bonus) * modifier multiplier!
// Never directly compares incompatible raw scores (e.g., 280ms Reaction vs 10 Flappy pipes).
inline uint16_t normalizeGameScore(GameId g, int rawScore, bool won, GameModifier mod) {
  uint16_t base = 0;
  if (g == GAME_REACTION) {
    if (rawScore <= 0 || rawScore >= 900) base = 15;
    else if (rawScore <= 200)             base = 100;
    else if (rawScore <= 450)             base = (uint16_t)(100 - ((rawScore - 200) * 70) / 250);
    else                                  base = 20;
  } else {
    int target = 15;
    switch (g) {
      case GAME_FLAPPY:    target = 10;  break;
      case GAME_DINO:      target = 220; break;
      case GAME_PONG:      target = 5;   break;
      case GAME_SNAKE:     target = 12;  break;
      case GAME_BREAKOUT:  target = 24;  break;
      case GAME_SPACE:     target = 18;  break;
      case GAME_METEOR:    target = 20;  break;
      case GAME_DJ_BEAT:   target = 15;  break;
      case GAME_TENNIS_1P: target = 4;   break;
      case GAME_MEMORY:    target = 50;  break;
      default:             target = 15;  break;
    }
    int clamped = max(0, rawScore);
    base = (uint16_t)min<int>(100, (clamped * 100) / max(1, target));
  }
  if (won) base = min<uint16_t>(115, base + 20);
  uint32_t scaled = ((uint32_t)max<uint16_t>(10, base) * (uint32_t)modifierScorePct(mod)) / 100UL;
  return (uint16_t)min<uint32_t>(180UL, scaled);
}

inline const char* tournamentRankTitle(uint16_t bestPts) {
  if (bestPts >= 520) return "Arcade King";
  if (bestPts >= 360) return "Platinum Pro";
  if (bestPts >= 220) return "Gold Champ";
  if (bestPts >= 110) return "Silver Star";
  if (bestPts > 0)    return "Bronze Cup";
  return "Unranked";
}

// Fixed-size persisted NVS blob stored atomically in isolated namespace "arc_v1"
struct ArcadeBlob {
  uint8_t  version            = 1;
  uint8_t  selectedMod        = (uint8_t)MOD_NONE;
  uint8_t  modClearedMask     = 0;     // Bit i = Modifier i cleared in a game/cup
  uint8_t  secretUnlocked     = 0;     // 1 = Secret Developer Room discovered & unlocked
  uint8_t  secretDiscoverMask = 0;     // Bit 0..2 = Easter eggs / hidden room discoveries
  uint8_t  challengeClaimMask = 0;     // Bit 0 = Mod Cup challenge claimed (idempotent!)
  uint16_t bestScore3R        = 0;     // Personal record: 3-Round Cup
  uint16_t bestScore5R        = 0;     // Personal record: 5-Round Grand Prix
  uint16_t bestBossRushSec    = 0;     // Fastest 3-Boss Rush time (0 = none)
  uint16_t cupsPlayed         = 0;
  uint16_t cupsCompleted      = 0;
  uint16_t p1CupWins          = 0;
  uint16_t p2CupWins          = 0;
  uint16_t modBestScore[GAME_COUNT] = {}; // Modified-mode records SEPARATE from normal hs0..hs10!
  uint32_t checksum           = 0;
};

inline uint32_t computeArcadeChecksum(const ArcadeBlob& b) {
  const uint8_t* p = reinterpret_cast<const uint8_t*>(&b);
  size_t len = sizeof(ArcadeBlob) - sizeof(b.checksum);
  uint32_t h = 2166136261UL;
  for (size_t i = 0; i < len; i++) {
    h ^= p[i];
    h *= 16777619UL;
  }
  return h;
}

struct ArcadeSnapshot {
  GameModifier selectedMod        = MOD_NONE;
  uint16_t     bestScore3R        = 0;
  uint16_t     bestScore5R        = 0;
  uint16_t     bestBossRushSec    = 0;
  uint16_t     cupsCompleted      = 0;
  uint16_t     p1CupWins          = 0;
  uint16_t     p2CupWins          = 0;
  uint8_t      modClearedMask     = 0;
  bool         secretUnlocked     = false;
  uint8_t      secretDiscoverMask = 0;
  bool         challengeDone      = false;
  bool         dirty              = false;
  uint32_t     nvsWriteCount      = 0;
};

} // namespace ArcadeMod
