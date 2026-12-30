#pragma once
#include <stdint.h>
#include <stddef.h>

// ============================================================================
// evolution/EvolutionTypes.h
// DeskBuddy Evolution Core (Phase 1) + Evolution Ascension & Paths (Phase 8).
//
// Host-testable (zero Arduino dependency inside core enums/math helpers!) so
// CI unit tests can directly verify Ascension rank math and overflow guards.
// ============================================================================

namespace EvolutionMod {

// ==================== ORIGINAL CORE STAGES (PRESERVED) ====================
enum EvolutionStage : uint8_t {
  EVO_BABY  = 0, // Levels 1..4
  EVO_BUDDY = 1, // Levels 5..9
  EVO_ELITE = 2  // Levels 10+
};

inline const char* stageName(EvolutionStage st) {
  switch (st) {
    case EVO_BABY:  return "Baby Bot";
    case EVO_BUDDY: return "Buddy Bot";
    case EVO_ELITE: return "Elite Bot";
    default:        return "Baby Bot";
  }
}

// ==================== PHASE 8: EVOLUTION ASCENSION (5 RANKS) ====================
enum AscensionRank : uint8_t {
  ASC_NONE         = 0, // Pre-Ascension (Baby/Buddy/Elite)
  ASC_AWAKENED     = 1, // Rank 1: Awakened Form (Lvl 12+ & 2+ milestones)
  ASC_ENHANCED     = 2, // Rank 2: Overclock Form (Lvl 15+ & 4+ milestones)
  ASC_TRANSCENDENT = 3, // Rank 3: Transcendent Form (Lvl 18+ & 6+ milestones)
  ASC_CELESTIAL    = 4, // Rank 4: Celestial Form (Lvl 22+ & 8+ milestones)
  ASC_ETERNAL      = 5, // Rank 5: Eternal Form (Lvl 26+ & 10/10 milestones)
  ASC_RANK_COUNT   = 6
};

struct AscensionDef {
  AscensionRank rank;
  const char*   name;
  const char*   shortTag;
  uint16_t      minLevel;
  uint8_t       minMilestones;
  uint16_t      rewardXp;
  const char*   rewardSummary;
  const char*   greeting;
};

static const AscensionDef ASCENSION_RANKS[ASC_RANK_COUNT] = {
  { ASC_NONE,         "Pre-Ascension",     "CORE",  1,  0,   0, "Reach Lvl 12 + 2 Milestones",         "Ready to grow!" },
  { ASC_AWAKENED,     "Awakened Form",     "ASC1", 12,  2,  60, "Unlocks Evolution Paths + Star Halo", "Awakened & synced!" },
  { ASC_ENHANCED,     "Overclock Form",    "ASC2", 15,  4,  80, "Overclock Sparkle + Ascension Core",  "Overclock engaged!" },
  { ASC_TRANSCENDENT, "Transcendent Form", "ASC3", 18,  6, 110, "Twin-Orbital Crown + World Aura",     "Beyond normal code!" },
  { ASC_CELESTIAL,    "Celestial Form",    "ASC4", 22,  8, 140, "Constellation Ring + Rare Emotes",    "Starlight resonance!" },
  { ASC_ETERNAL,      "Eternal Form",      "ASC5", 26, 10, 200, "Eternal Crest + Beyond Limits Aura",  "Eternal DeskBuddy!" }
};

inline const char* ascensionName(AscensionRank r) {
  return ((uint8_t)r < ASC_RANK_COUNT) ? ASCENSION_RANKS[(uint8_t)r].name : "Pre-Ascension";
}

inline const char* ascensionShort(AscensionRank r) {
  return ((uint8_t)r < ASC_RANK_COUNT) ? ASCENSION_RANKS[(uint8_t)r].shortTag : "CORE";
}

// ==================== PHASE 8: EVOLUTION PATHS (4 SPECIALIZATIONS) ====================
enum EvolutionPath : uint8_t {
  PATH_NONE     = 0, // Unbound (Balanced)
  PATH_GUARDIAN = 1, // World & Companionship
  PATH_EXPLORER = 2, // Discoveries & Secrets
  PATH_CHAMPION = 3, // Games, Cups & Bosses
  PATH_DREAMER  = 4, // Personality & Rare Reactions
  PATH_COUNT    = 5
};

struct EvolutionPathDef {
  EvolutionPath id;
  const char*   name;
  const char*   focus;
  const char*   rewardPerk;
  const char*   oledTag;
};

static const EvolutionPathDef EVOLUTION_PATHS[PATH_COUNT] = {
  { PATH_NONE,     "Unbound",  "Balanced Core",         "Switch any Path at Awakened+", "BALANCED" },
  { PATH_GUARDIAN, "Guardian", "World & Companionship", "Shield Aura + Warm Greetings", "SHIELD"   },
  { PATH_EXPLORER, "Explorer", "Secrets & Discovery",   "Compass Spark + Secret Hints", "COMPASS"  },
  { PATH_CHAMPION, "Champion", "Arcade, Cups & Bosses", "Victory Wings + Arena Hype",   "WINGS"    },
  { PATH_DREAMER,  "Dreamer",  "Personality & Emotes",  "Astral Moon + Rare Captions",  "ASTRAL"   }
};

inline bool isValidPath(int32_t v) {
  return v >= 0 && v < (int32_t)PATH_COUNT;
}

inline const char* pathName(EvolutionPath p) {
  return ((uint8_t)p < PATH_COUNT) ? EVOLUTION_PATHS[(uint8_t)p].name : "Unbound";
}

// ==================== 10 MILESTONE-BASED ASCENSION CRITERIA ====================
static constexpr uint8_t ASC_MILESTONE_COUNT = 10;

static const char* const ASC_MILESTONE_NAMES[ASC_MILESTONE_COUNT] = {
  "Reach Elite Bot (Lvl 10+)",
  "Reach Evolution Level 15+",
  "Reach Evolution Level 20+",
  "Defeat All 3 Bosses",
  "Discover All 5 World Secrets",
  "Complete 3+ Arcade Cups",
  "Unlock 20+ Mastery Tiers",
  "Earn 2+ Platinum Badges",
  "10+ Museum Exhibits & Story Ch.5",
  "Beat Personal Ghost Rival 2+"
};

struct AscensionInputs {
  uint8_t  bossesCleared    = 0;
  uint8_t  worldSecrets     = 0;
  uint16_t cupsCompleted    = 0;
  uint8_t  tiersUnlocked    = 0;
  uint8_t  platinumCount    = 0;
  uint8_t  exhibitsUnlocked = 0;
  bool     storyCh5Done     = false;
  uint16_t ghostWins        = 0;
};

inline uint8_t popcount16Evo(uint16_t v) {
  uint8_t c = 0;
  while (v) { v &= (uint16_t)(v - 1U); c++; }
  return c;
}

inline uint16_t computeAscensionMilestoneMask(uint16_t level, const AscensionInputs& in) {
  uint16_t m = 0;
  if (level >= 10)                                 m |= (1U << 0);
  if (level >= 15)                                 m |= (1U << 1);
  if (level >= 20)                                 m |= (1U << 2);
  if (in.bossesCleared >= 3)                       m |= (1U << 3);
  if (in.worldSecrets >= 5)                        m |= (1U << 4);
  if (in.cupsCompleted >= 3)                       m |= (1U << 5);
  if (in.tiersUnlocked >= 20)                      m |= (1U << 6);
  if (in.platinumCount >= 2)                       m |= (1U << 7);
  if (in.exhibitsUnlocked >= 10 && in.storyCh5Done)m |= (1U << 8);
  if (in.ghostWins >= 2)                           m |= (1U << 9);
  return m;
}

inline AscensionRank ascensionRankFor(uint16_t level, uint8_t milestoneCount) {
  AscensionRank best = ASC_NONE;
  for (uint8_t r = 1; r < ASC_RANK_COUNT; r++) {
    if (level >= ASCENSION_RANKS[r].minLevel &&
        milestoneCount >= ASCENSION_RANKS[r].minMilestones) {
      best = (AscensionRank)r;
    }
  }
  return best;
}

// ==================== EXTENSIBLE XP EVENT API (PRESERVED) ====================
enum XpEvent : uint8_t {
  XP_EVT_PET_TAP      = 0,
  XP_EVT_CUDDLE       = 1,
  XP_EVT_GAME_PLAYED  = 2,
  XP_EVT_LYRICS_TRACK = 3,
  XP_EVT_TOOL_USE     = 4,
  XP_EVT_CUSTOM       = 5
};

inline uint16_t defaultXpForEvent(XpEvent evt) {
  switch (evt) {
    case XP_EVT_PET_TAP:      return 2;
    case XP_EVT_CUDDLE:       return 8;
    case XP_EVT_GAME_PLAYED:  return 10;
    case XP_EVT_LYRICS_TRACK: return 5;
    case XP_EVT_TOOL_USE:     return 4;
    default:                  return 0;
  }
}

inline const char* xpEventName(XpEvent evt) {
  switch (evt) {
    case XP_EVT_PET_TAP:      return "PetTap";
    case XP_EVT_CUDDLE:       return "Cuddle";
    case XP_EVT_GAME_PLAYED:  return "GamePlay";
    case XP_EVT_LYRICS_TRACK: return "LyricsDJ";
    case XP_EVT_TOOL_USE:     return "ToolUse";
    default:                  return "Custom";
  }
}

// Read-only zero-heap snapshot for OLED rendering, WebUI, and /api/status
struct EvolutionSnapshot {
  EvolutionStage stage            = EVO_BABY;
  uint16_t       level            = 1;
  uint32_t       totalXp          = 0;
  uint32_t       xpIntoLevel      = 0;
  uint32_t       xpForNextLevel   = 50;
  uint8_t        progressPct      = 0;
  AscensionRank  ascension        = ASC_NONE;
  EvolutionPath  path             = PATH_NONE;
  uint16_t       ascMilestoneMask = 0;
  uint8_t        ascMilestones    = 0;
  uint8_t        pathsVisitedMask = 0;
  uint16_t       pathSwitches     = 0;
  bool           dirty            = false;
  uint32_t       nvsWriteCount    = 0;
};

} // namespace EvolutionMod
