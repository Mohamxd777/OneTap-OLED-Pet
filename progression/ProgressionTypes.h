#pragma once
#include <Arduino.h>

// ============================================================================
// progression/ProgressionTypes.h
// DeskBuddy v1.0 Phase 3 — Achievements & Daily Missions Fixed-Size Types.
//
// Zero dynamic heap allocations; all metadata is PROGMEM/const-resident.
// ============================================================================

namespace ProgressionMod {

// --- 8 Core Achievements (Stable IDs 0..7) ---
enum AchievementId : uint8_t {
  ACH_FIRST_VICTORY  = 0, // Win 1st game
  ACH_GAME_ADDICT    = 1, // Complete 10 games
  ACH_FOCUS_MASTER   = 2, // Complete 5 Pomodoro focus sessions
  ACH_PERFECT_REFLEX = 3, // Win Reaction Test (<280ms) or 3-0 sweep Reflex Duel
  ACH_NIGHT_OWL      = 4, // Use DeskBuddy during late-night hours on 5 distinct days
  ACH_COLLECTOR      = 5, // Use 5 distinct supported DeskBuddy features
  ACH_EVOLUTION      = 6, // Reach Buddy Bot evolution stage on real transition
  ACH_EXPLORER       = 7, // Try 5 distinct games or supported tools
  ACH_WINTER_FRIEND  = 8, // Discover the Signature Penguin Winter Scene (Phase 4)
  ACH_SECRET_SPOTTER = 9, // Witness a rare local Secret Event (Phase 4)
  ACH_BOSS_SLAYER    = 10,// Defeat your 1st Boss in Boss Arena (Phase 6)
  ACH_DESK_LEGEND    = 11,// Defeat all 3 Bosses to unlock the Grand Ending (Phase 6)
  ACH_CUP_CHAMPION   = 12,// Complete an Arcade Championship Cup (Evo Phase 2)
  ACH_SECRET_FOUND   = 13,// Discover the Secret Developer Vault (Evo Phase 2)
  ACH_COUNT          = 14
};

struct AchievementDef {
  AchievementId id;
  const char*   name;
  const char*   desc;
  uint16_t      xpReward;
};

// Centralized balanced achievement XP rewards (0..7 unchanged from Phase 3!)
static const AchievementDef ACHIEVEMENT_DEFS[ACH_COUNT] = {
  { ACH_FIRST_VICTORY,  "First Victory",  "Win your 1st game",  25 },
  { ACH_GAME_ADDICT,    "Game Addict",    "Complete 10 games",  40 },
  { ACH_FOCUS_MASTER,   "Focus Master",   "5 focus sessions",   45 },
  { ACH_PERFECT_REFLEX, "Perfect Reflex", "Reflex win/sweep",   35 },
  { ACH_NIGHT_OWL,      "Night Owl",      "5 late-night days",  40 },
  { ACH_COLLECTOR,      "Collector",      "Use 5 features",     30 },
  { ACH_EVOLUTION,      "Evolution",      "Reach Buddy Bot",    50 },
  { ACH_EXPLORER,       "Explorer",       "Try 5 games/tools",  35 },
  { ACH_WINTER_FRIEND,  "Winter Friend",  "Visit Penguin Snow", 30 },
  { ACH_SECRET_SPOTTER, "Secret Spotter", "Spot a secret event",40 },
  { ACH_BOSS_SLAYER,    "Boss Slayer",    "Defeat 1st Boss",    50 },
  { ACH_DESK_LEGEND,    "Desk Legend",    "Defeat all 3 Bosses",80 },
  { ACH_CUP_CHAMPION,   "Cup Champion",   "Finish Arcade Cup",  50 },
  { ACH_SECRET_FOUND,   "Vault Seeker",   "Find Secret Vault",  60 }
};

// Supported real feature categories for Collector achievement (13 categories)
enum FeatureCat : uint8_t {
  FEAT_LYRICS      = 0,
  FEAT_MUSIC       = 1,
  FEAT_GAMES       = 2,
  FEAT_SCENES      = 3,
  FEAT_POMODORO    = 4,
  FEAT_STOPWATCH   = 5,
  FEAT_CLOCK       = 6,
  FEAT_QUOTES      = 7,
  FEAT_TOOLS       = 8,
  FEAT_BATTERY     = 9,
  FEAT_WIFI        = 10,
  FEAT_EVOLUTION   = 11,
  FEAT_PERSONALITY = 12,
  FEAT_COUNT       = 13
};

// --- Daily Mission Pool (7 templates, 3 active slots per local calendar day) ---
enum MissionTemplateId : uint8_t {
  MSN_PLAY_3_GAMES  = 0, // Complete 3 games
  MSN_WIN_2_GAMES   = 1, // Win 2 games
  MSN_FOCUS_1       = 2, // Complete 1 Pomodoro focus session
  MSN_2_DIFF_GAMES  = 3, // Play 2 different games
  MSN_2_DIFF_TOOLS  = 4, // Use 2 different tools
  MSN_INTERACT_6    = 5, // 6 pet taps/cuddles
  MSN_BEAT_SCORE    = 6, // New high score or 2P duel win
  MISSION_POOL_COUNT = 7
};

static constexpr uint8_t DAILY_MISSION_SLOTS = 3;

struct MissionDef {
  MissionTemplateId id;
  const char*       title;
  const char*       desc;
  uint8_t           target;
  uint16_t          xpReward;
};

// Centralized balanced daily mission definitions & XP rewards
static const MissionDef MISSION_DEFS[MISSION_POOL_COUNT] = {
  { MSN_PLAY_3_GAMES, "Play 3 Games",  "Complete 3 games",     3, 25 },
  { MSN_WIN_2_GAMES,  "Win 2 Games",   "Win any 2 games",      2, 35 },
  { MSN_FOCUS_1,      "Focus Sprint",  "Finish 1 focus block", 1, 30 },
  { MSN_2_DIFF_GAMES, "Game Hopper",   "Try 2 diff games",     2, 25 },
  { MSN_2_DIFF_TOOLS, "Tool Explorer", "Use 2 diff tools",     2, 25 },
  { MSN_INTERACT_6,   "Desk Buddy",    "6 pet interactions",   6, 20 },
  { MSN_BEAT_SCORE,   "Score Chaser",  "High score or 2P win", 1, 40 }
};

struct ActiveMission {
  uint8_t templateId = 0;
  uint8_t progress   = 0;
  uint8_t completed  = 0; // 0 = active, 1 = completed (idempotent)
};

// Legacy Phase 3 v1 blob (kept strictly for lossless v1 -> v2 NVS migration!)
struct ProgressionBlobV1 {
  uint8_t       version;
  uint8_t       unlockedMask;
  uint16_t      gamesCompleted;
  uint16_t      gamesWon;
  uint16_t      focusCompleted;
  uint8_t       nightOwlDays;
  uint8_t       reserved0;
  uint32_t      lastNightDayKey;
  uint16_t      featuresMask;
  uint16_t      dailyToolsMask;
  uint32_t      explorerMask;
  uint32_t      dailyGamesMask;
  uint32_t      missionDayKey;
  uint32_t      unlockDay[8];
  ActiveMission missions[DAILY_MISSION_SLOTS];
  uint32_t      checksum;
};

// Legacy Phase 4 v2 blob (kept strictly for lossless v2 -> v3 NVS migration!)
struct ProgressionBlobV2 {
  uint8_t       version;
  uint8_t       reserved0;
  uint16_t      unlockedMask;
  uint16_t      gamesCompleted;
  uint16_t      gamesWon;
  uint16_t      focusCompleted;
  uint8_t       nightOwlDays;
  uint8_t       reserved1;
  uint32_t      lastNightDayKey;
  uint16_t      featuresMask;
  uint16_t      dailyToolsMask;
  uint32_t      explorerMask;
  uint32_t      dailyGamesMask;
  uint32_t      missionDayKey;
  uint32_t      unlockDay[10];
  ActiveMission missions[DAILY_MISSION_SLOTS];
  uint32_t      checksum;
};

// Legacy Phase 6 v3 blob (kept strictly for lossless v3 -> v4 NVS migration!)
struct ProgressionBlobV3 {
  uint8_t       version;
  uint8_t       reserved0;
  uint16_t      unlockedMask;
  uint16_t      gamesCompleted;
  uint16_t      gamesWon;
  uint16_t      focusCompleted;
  uint8_t       nightOwlDays;
  uint8_t       reserved1;
  uint32_t      lastNightDayKey;
  uint16_t      featuresMask;
  uint16_t      dailyToolsMask;
  uint32_t      explorerMask;
  uint32_t      dailyGamesMask;
  uint32_t      missionDayKey;
  uint32_t      unlockDay[12];
  ActiveMission missions[DAILY_MISSION_SLOTS];
  uint32_t      checksum;
};

// Fixed-size persisted blob v4 (stored atomically in isolated NVS namespace "prog_v1")
struct ProgressionBlob {
  uint8_t       version             = 4;
  uint8_t       reserved0           = 0;
  uint16_t      unlockedMask        = 0;       // Bit i = ACH i unlocked (supports up to 16)
  uint16_t      gamesCompleted      = 0;
  uint16_t      gamesWon            = 0;
  uint16_t      focusCompleted      = 0;
  uint8_t       nightOwlDays        = 0;
  uint8_t       reserved1           = 0;
  uint32_t      lastNightDayKey     = 0;       // YYYYMMDD last counted late-night day
  uint16_t      featuresMask        = 0;       // Bitmask of FeatureCat used
  uint16_t      dailyToolsMask      = 0;       // Reset daily for MSN_2_DIFF_TOOLS
  uint32_t      explorerMask        = 0;       // Bits 0..10=1P, 11..18=2P, 19..27=Tools
  uint32_t      dailyGamesMask      = 0;       // Reset daily for MSN_2_DIFF_GAMES
  uint32_t      missionDayKey       = 0;       // YYYYMMDD active calendar day
  uint32_t      unlockDay[ACH_COUNT]= {0};     // Optional unlock YYYYMMDD date
  ActiveMission missions[DAILY_MISSION_SLOTS];
  uint32_t      checksum            = 0;
};

inline uint8_t popcount32(uint32_t v) {
  uint8_t c = 0;
  while (v) { v &= (v - 1); c++; }
  return c;
}

template <typename T>
inline uint32_t computeStructChecksum(const T& b) {
  const uint8_t* p = reinterpret_cast<const uint8_t*>(&b);
  size_t len = sizeof(T) - sizeof(b.checksum);
  uint32_t h = 2166136261UL;
  for (size_t i = 0; i < len; i++) {
    h ^= p[i];
    h *= 16777619UL;
  }
  return h;
}

inline uint32_t computeBlobChecksum(const ProgressionBlob& b) {
  return computeStructChecksum(b);
}

struct ProgressionSnapshot {
  uint8_t  unlockedCount  = 0;
  uint8_t  missionsDone   = 0;
  uint32_t missionDayKey  = 0;
  bool     dirty          = false;
  uint32_t nvsWriteCount  = 0;
};

} // namespace ProgressionMod
