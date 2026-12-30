#pragma once
#include <Arduino.h>

// ============================================================================
// progression/ProgressionTypes.h
// DeskBuddy Evolution Phase 4 — 4-Tier Achievement Mastery & Daily Missions.
//
// Every existing achievement (0..13) supports 4 progressive tiers:
//   TIER_NONE (0) -> TIER_BRONZE (1) -> TIER_SILVER (2) -> TIER_GOLD (3) -> TIER_PLATINUM (4)
//
// Zero dynamic heap allocations; all thresholds, XP, and titles reside in const Flash.
// ============================================================================

namespace ProgressionMod {

// --- 4-Tier Mastery Levels ---
enum AchievementTier : uint8_t {
  TIER_NONE     = 0,
  TIER_BRONZE   = 1,
  TIER_SILVER   = 2,
  TIER_GOLD     = 3,
  TIER_PLATINUM = 4,
  TIER_COUNT    = 4 // Number of unlockable tiers per achievement (Bronze..Platinum)
};

inline const char* tierName(AchievementTier t) {
  switch (t) {
    case TIER_BRONZE:   return "Bronze";
    case TIER_SILVER:   return "Silver";
    case TIER_GOLD:     return "Gold";
    case TIER_PLATINUM: return "Platinum";
    default:            return "Locked";
  }
}

inline const char* tierShort(AchievementTier t) {
  switch (t) {
    case TIER_BRONZE:   return "BRZ";
    case TIER_SILVER:   return "SLV";
    case TIER_GOLD:     return "GLD";
    case TIER_PLATINUM: return "PLT";
    default:            return "---";
  }
}

// --- 14 Existing Achievements (Stable IDs 0..13 Preserved 100% Unchanged!) ---
enum AchievementId : uint8_t {
  ACH_FIRST_VICTORY  = 0, // Normal game victories
  ACH_GAME_ADDICT    = 1, // Normal games completed
  ACH_FOCUS_MASTER   = 2, // Pomodoro focus sessions completed
  ACH_PERFECT_REFLEX = 3, // Reaction <280ms or 3-0 Reflex Duel sweep (normal)
  ACH_NIGHT_OWL      = 4, // Distinct local late-night days (22:00-05:59)
  ACH_COLLECTOR      = 5, // Distinct supported DeskBuddy feature categories (max 13)
  ACH_EVOLUTION      = 6, // Evolution progression milestones (Buddy -> Elite -> Master -> Apex)
  ACH_EXPLORER       = 7, // Distinct 1P/2P games & tools tried (max 28)
  ACH_WINTER_FRIEND  = 8, // Visits to Signature Penguin Winter Scene (anti-spam gated)
  ACH_SECRET_SPOTTER = 9, // Rare local Secret Events witnessed on Home
  ACH_BOSS_SLAYER    = 10,// Boss Arena victories
  ACH_DESK_LEGEND    = 11,// All 3 bosses defeated (Bronze) + high-tier boss mastery
  ACH_CUP_CHAMPION   = 12,// Arcade Championships completed
  ACH_SECRET_FOUND   = 13,// Secret Developer Vault & hidden mastery milestones
  ACH_COUNT          = 14
};

static constexpr uint8_t TOTAL_MASTERY_TIERS = static_cast<uint8_t>(ACH_COUNT) * static_cast<uint8_t>(TIER_COUNT); // 56 total tiers!

struct AchievementDef {
  AchievementId id;
  const char*   name;
  const char*   desc;
  uint16_t      xpReward;           // Bronze XP (preserved for backward compatibility)
  uint16_t      thresholds[4];      // [Bronze, Silver, Gold, Platinum]
  uint16_t      tierXp[4];          // Balanced idempotent XP per tier
  const char*   platinumTitle;      // Special Platinum Mastery Title / Future Museum Artifact
  const char*   museumArtifact;     // Future Museum Artifact label (metadata only)
};

// Centralized balanced 4-tier thresholds & reward mapping (Bronze preserves original v0.9/v1.0 goals!)
static const AchievementDef ACHIEVEMENT_DEFS[ACH_COUNT] = {
  { ACH_FIRST_VICTORY,  "First Victory",  "Win normal games",    25, {  1, 10, 35, 100 }, { 25,  45,  75, 120 }, "Arcade Victor",    "Golden Trophy"    },
  { ACH_GAME_ADDICT,    "Game Addict",    "Finish normal games", 40, { 10, 35, 85, 200 }, { 40,  60,  90, 150 }, "Retro Legend",     "CRT Joystick"     },
  { ACH_FOCUS_MASTER,   "Focus Master",   "Finish focus blocks", 45, {  5, 15, 40,  80 }, { 45,  65, 100, 160 }, "Deep Zen Sage",    "Crystal Hourglass"},
  { ACH_PERFECT_REFLEX, "Perfect Reflex", "Reflex wins/sweeps",  35, {  1,  5, 15,  35 }, { 35,  55,  85, 140 }, "Lightning Core",   "Plasma Spark"     },
  { ACH_NIGHT_OWL,      "Night Owl",      "Late-night days",     40, {  5, 12, 25,  50 }, { 40,  60,  90, 150 }, "Midnight Guard",   "Lunar Lantern"    },
  { ACH_COLLECTOR,      "Collector",      "Use unique features", 30, {  5,  8, 11,  13 }, { 30,  50,  80, 130 }, "Grand Curator",    "Omni-Key Relic"   },
  { ACH_EVOLUTION,      "Evolution",      "Reach Evo levels",    50, {  4,  8, 14,  20 }, { 50,  75, 110, 180 }, "Apex DeskBuddy",   "Evolution Prism"  },
  { ACH_EXPLORER,       "Explorer",       "Try games & tools",   35, {  5, 12, 20,  26 }, { 35,  55,  85, 140 }, "Pixel Voyager",    "Starlight Compass"},
  { ACH_WINTER_FRIEND,  "Winter Friend",  "Visit Penguin Snow",  30, {  1,  5, 15,  35 }, { 30,  45,  70, 115 }, "Frost Companion",  "Cozy Scarf Relic" },
  { ACH_SECRET_SPOTTER, "Secret Spotter", "Spot secret events",  40, {  1,  5, 15,  30 }, { 40,  60,  90, 145 }, "Myth Watcher",     "Snowglobe Relic"  },
  { ACH_BOSS_SLAYER,    "Boss Slayer",    "Defeat Arena Bosses", 50, {  1,  5, 15,  35 }, { 50,  75, 110, 170 }, "Titan Breaker",    "Plasma Shield"    },
  { ACH_DESK_LEGEND,    "Desk Legend",    "All 3 Bosses + wins", 80, {  3,  8, 20,  45 }, { 80, 100, 140, 200 }, "Eternal Legend",   "Legend Crown"     },
  { ACH_CUP_CHAMPION,   "Cup Champion",   "Finish Arcade Cups",  50, {  1,  5, 15,  35 }, { 50,  75, 110, 170 }, "Arcade Monarch",   "Champion Cup"     },
  { ACH_SECRET_FOUND,   "Vault Seeker",   "Vault & world secrets",60,{  1,  2,  3,   4 }, { 60,  80, 110, 175 }, "Secret Architect", "Dev Core Chip"    }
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
  MSN_PLAY_3_GAMES  = 0,
  MSN_WIN_2_GAMES   = 1,
  MSN_FOCUS_1       = 2,
  MSN_2_DIFF_GAMES  = 3,
  MSN_2_DIFF_TOOLS  = 4,
  MSN_INTERACT_6    = 5,
  MSN_BEAT_SCORE    = 6,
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
  uint8_t completed  = 0;
};

// Legacy Phase 3 v1 blob (kept strictly for lossless v1 -> v5 NVS migration!)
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

// Legacy Phase 4 v2 blob (kept strictly for lossless v2 -> v5 NVS migration!)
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

// Legacy Phase 6 v3 blob (kept strictly for lossless v3 -> v5 NVS migration!)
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

// Legacy Evo Phase 2 v4 blob (kept strictly for lossless v4 -> v5 NVS migration!)
struct ProgressionBlobV4 {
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
  uint32_t      unlockDay[ACH_COUNT];
  ActiveMission missions[DAILY_MISSION_SLOTS];
  uint32_t      checksum;
};

// Fixed-size persisted blob v5 (isolated NVS namespace "prog_v1")
// tierMask[i] bit layout:
//   bits 0..3 = Bronze(0), Silver(1), Gold(2), Platinum(3) UNLOCKED
//   bits 4..7 = Bronze(4), Silver(5), Gold(6), Platinum(7) REWARD CLAIMED (exact-once!)
struct ProgressionBlob {
  uint8_t       version              = 5;
  uint8_t       bossUniqueMask       = 0;        // Bits 0..2 = unique Bosses defeated
  uint16_t      unlockedMask         = 0;        // Bit i = Bronze+ unlocked (compat mirror)
  uint16_t      gamesCompleted       = 0;        // Normal games only (modified excluded!)
  uint16_t      gamesWon             = 0;        // Normal wins only (modified excluded!)
  uint16_t      focusCompleted       = 0;
  uint8_t       nightOwlDays         = 0;
  uint8_t       vaultMilestones      = 0;        // 0..4 hidden/vault milestones
  uint32_t      lastNightDayKey      = 0;
  uint16_t      featuresMask         = 0;
  uint16_t      dailyToolsMask       = 0;
  uint32_t      explorerMask         = 0;
  uint32_t      dailyGamesMask       = 0;
  uint32_t      missionDayKey        = 0;
  uint32_t      unlockDay[ACH_COUNT] = {0};      // Latest tier unlock YYYYMMDD date
  ActiveMission missions[DAILY_MISSION_SLOTS];
  // Phase 4 Mastery cumulative counters & exact-once per-tier state:
  uint16_t      perfectReflexCount   = 0;        // Normal perfect reflex wins/sweeps
  uint16_t      winterVisits         = 0;        // Deduplicated Penguin Winter visits
  uint16_t      secretsWitnessed     = 0;        // Rare local secret events seen
  uint16_t      bossWins             = 0;        // Total Boss Arena victories
  uint16_t      cupsCompleted        = 0;        // Arcade Championships completed
  uint16_t      highestEvoLevel      = 1;        // Persisted highest observed Evolution level
  uint8_t       tierMask[ACH_COUNT]  = {0};      // 4 unlock bits + 4 reward-claimed bits
  uint32_t      checksum             = 0;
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

struct AchievementProgressView {
  AchievementTier tier        = TIER_NONE;
  uint16_t        current     = 0;
  uint16_t        nextTarget  = 1;
  uint8_t         overallPct  = 0; // 0..100 across all 4 tiers (25% per tier segment)
  uint8_t         tierPct     = 0; // 0..100 toward next tier
  bool            isPlatinum  = false;
};

struct ProgressionSnapshot {
  uint8_t  unlockedCount  = 0; // Achievements with Bronze+ unlocked (0..14)
  uint8_t  tiersUnlocked  = 0; // Total tiers unlocked across all 14 (0..56)
  uint8_t  platinumCount  = 0; // Achievements at Platinum (0..14)
  uint8_t  masteryPct     = 0; // Overall 0..100%
  uint8_t  missionsDone   = 0;
  uint32_t missionDayKey  = 0;
  bool     dirty          = false;
  uint32_t nvsWriteCount  = 0;
};

} // namespace ProgressionMod
