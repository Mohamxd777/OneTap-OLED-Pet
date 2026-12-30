#pragma once
#include <Arduino.h>
#include <stdint.h>

// ============================================================================
// legacy/LegacyTypes.h
// DeskBuddy Evolution Phase 5 — The Living Legacy:
//   1. DeskBuddy Bond System (5 Bond Levels, anti-farm points, exact-once rewards)
//   2. DeskBuddy Museum (14 curated collectible exhibits across 5 categories)
//   3. Living World Story Chapters (5 connected narrative chapters + world evolution)
//
// Zero dynamic heap allocations; all definitions live in const Flash.
// ============================================================================

namespace LegacyMod {

// ==================== 1. DESKBUDDY BOND SYSTEM ====================
enum BondLevel : uint8_t {
  BOND_NEW       = 0, // 0+   pts: New Companion
  BOND_FAMILIAR  = 1, // 40+  pts: Familiar Pal
  BOND_TRUSTED   = 2, // 120+ pts: Trusted Buddy
  BOND_CLOSE     = 3, // 260+ pts: Close Partner
  BOND_LEGENDARY = 4, // 480+ pts: Legendary Bond
  BOND_LEVEL_COUNT = 5
};

struct BondLevelDef {
  BondLevel   level;
  const char* name;
  const char* perk;
  uint16_t    minPoints;
  uint16_t    milestoneXp;
};

static const BondLevelDef BOND_LEVELS[BOND_LEVEL_COUNT] = {
  { BOND_NEW,       "New Companion",  "Warm hello greetings",        0,   0 },
  { BOND_FAMILIAR,  "Familiar Pal",   "Playful idle winks & notes", 40,  30 },
  { BOND_TRUSTED,   "Trusted Buddy",  "Heartfelt bond captions",   120,  45 },
  { BOND_CLOSE,     "Close Partner",  "Rare starry bond emotes",   260,  65 },
  { BOND_LEGENDARY, "Legendary Bond", "Soulmate greetings & aura", 480, 100 }
};

inline const char* bondLevelName(BondLevel lv) {
  return ((uint8_t)lv < BOND_LEVEL_COUNT) ? BOND_LEVELS[(uint8_t)lv].name : "Companion";
}

// ==================== 2. DESKBUDDY MUSEUM (14 EXHIBITS) ====================
enum ExhibitCategory : uint8_t {
  ECAT_TROPHY = 0,
  ECAT_COMBAT = 1,
  ECAT_WORLD  = 2,
  ECAT_LEGACY = 3,
  ECAT_STORY  = 4,
  ECAT_COUNT  = 5
};

enum ExhibitRarity : uint8_t {
  RAR_COMMON   = 0,
  RAR_UNCOMMON = 1,
  RAR_RARE     = 2,
  RAR_EPIC     = 3,
  RAR_MYTHIC   = 4
};

inline const char* categoryName(ExhibitCategory c) {
  switch (c) {
    case ECAT_TROPHY: return "Trophy";
    case ECAT_COMBAT: return "Combat";
    case ECAT_WORLD:  return "World";
    case ECAT_LEGACY: return "Legacy";
    case ECAT_STORY:  return "Story";
    default:          return "Exhibit";
  }
}

inline const char* rarityName(ExhibitRarity r) {
  switch (r) {
    case RAR_UNCOMMON: return "Uncommon";
    case RAR_RARE:     return "Rare";
    case RAR_EPIC:     return "Epic";
    case RAR_MYTHIC:   return "Mythic";
    default:           return "Common";
  }
}

inline const char* rarityShort(ExhibitRarity r) {
  switch (r) {
    case RAR_UNCOMMON: return "UNC";
    case RAR_RARE:     return "RARE";
    case RAR_EPIC:     return "EPIC";
    case RAR_MYTHIC:   return "MYTH";
    default:           return "CMN";
  }
}

enum ExhibitId : uint8_t {
  EXH_BRONZE_CREST     = 0,  // Unlock 5+ Bronze achievements
  EXH_SILVER_MEDAL     = 1,  // Unlock 3+ Silver achievement tiers
  EXH_GOLD_CHALICE     = 2,  // Unlock 2+ Gold achievement tiers
  EXH_PLATINUM_RELIC   = 3,  // Reach Platinum on any achievement
  EXH_CHAMPION_CUP     = 4,  // Complete an Arcade Championship Cup
  EXH_BUG_CORE_SHARD   = 5,  // Defeat Glitch Bug in Boss Arena
  EXH_GLACIER_HEART    = 6,  // Defeat Frost Golem in Boss Arena
  EXH_BASS_CROWN       = 7,  // Defeat all 3 Bosses (Desk Legend)
  EXH_COZY_SCARF       = 8,  // Visit Penguin Winter or Penguin Glacier
  EXH_FIVE_STAR_ATLAS  = 9,  // Discover all 5 Living World secrets
  EXH_EVOLUTION_PRISM  = 10, // Evolve to Buddy Bot or Elite Bot
  EXH_DEV_CORE_CHIP    = 11, // Discover the Secret Developer Vault
  EXH_COMPANION_LOCKET = 12, // Reach Trusted Buddy Bond (Level 3+)
  EXH_STARLIGHT_BOOK   = 13, // Complete Story Chapter 5
  EXH_COUNT            = 14
};

struct ExhibitDef {
  ExhibitId       id;
  const char*     name;
  const char*     shortHint; // Crisp OLED 1-line description/condition
  ExhibitCategory category;
  ExhibitRarity   rarity;
  uint16_t        xpReward;
};

static const ExhibitDef MUSEUM_EXHIBITS[EXH_COUNT] = {
  { EXH_BRONZE_CREST,     "Bronze Crest",    "5+ Bronze badges",    ECAT_TROPHY, RAR_COMMON,   20 },
  { EXH_SILVER_MEDAL,     "Silver Medal",    "3+ Silver tiers",     ECAT_TROPHY, RAR_UNCOMMON, 30 },
  { EXH_GOLD_CHALICE,     "Gold Chalice",    "2+ Gold tiers",       ECAT_TROPHY, RAR_RARE,     45 },
  { EXH_PLATINUM_RELIC,   "Platinum Relic",  "Any Platinum tier",   ECAT_TROPHY, RAR_MYTHIC,   80 },
  { EXH_CHAMPION_CUP,     "Champion Cup",    "Finish Arcade Cup",   ECAT_TROPHY, RAR_RARE,     35 },
  { EXH_BUG_CORE_SHARD,   "Bug Core Shard",  "Beat Glitch Bug",     ECAT_COMBAT, RAR_UNCOMMON, 25 },
  { EXH_GLACIER_HEART,    "Glacier Heart",   "Beat Frost Golem",    ECAT_COMBAT, RAR_RARE,     35 },
  { EXH_BASS_CROWN,       "Bass Crown",      "Beat all 3 Bosses",   ECAT_COMBAT, RAR_EPIC,     60 },
  { EXH_COZY_SCARF,       "Scarf Keepsake",  "Visit Penguin Snow",  ECAT_WORLD,  RAR_UNCOMMON, 25 },
  { EXH_FIVE_STAR_ATLAS,  "5-Star Atlas",    "All 5 World secrets", ECAT_WORLD,  RAR_EPIC,     60 },
  { EXH_EVOLUTION_PRISM,  "Evo Prism",       "Reach Buddy Bot",     ECAT_LEGACY, RAR_RARE,     35 },
  { EXH_DEV_CORE_CHIP,    "Dev Core Chip",   "Unlock Secret Vault", ECAT_LEGACY, RAR_EPIC,     55 },
  { EXH_COMPANION_LOCKET, "Bond Locket",     "Reach Trusted Bond",  ECAT_LEGACY, RAR_RARE,     40 },
  { EXH_STARLIGHT_BOOK,   "Starlight Tome",  "Finish Story Ch.5",   ECAT_STORY,  RAR_MYTHIC,   75 }
};

// ==================== 3. LIVING WORLD STORY CHAPTERS (5) ====================
static constexpr uint8_t STORY_CHAPTER_COUNT = 5;

struct StoryChapterDef {
  uint8_t     chapterIdx; // 0..4 mapped to Living World Areas 0..4
  uint8_t     areaId;
  const char* title;
  const char* areaName;
  const char* oledLine1;
  const char* oledLine2;
  const char* worldEffect;
  uint16_t    xpReward;
};

static const StoryChapterDef STORY_CHAPTERS[STORY_CHAPTER_COUNT] = {
  { 0, 0, "Meadow Awakening",  "Cozy Meadow",     "DeskBuddy wakes up",  "with meadow friends", "Meadow sparkflies",  30 },
  { 1, 1, "The Frozen Echo",   "Penguin Glacier", "Ice sealed old songs","Penguins keep warm",  "Polar aurora sky",   40 },
  { 2, 2, "Woodland Lanterns", "Whisper Woods",   "Fireflies guide the", "lost melodies home",  "Glowing lantern",    50 },
  { 3, 3, "Rhythm Overdrive",  "Neon DJ Plaza",   "Bosses cleared! The", "plaza beat returns",  "Stage spotlights",   65 },
  { 4, 4, "Starlight Legacy",  "Starlight Peak",  "All 5 realms shine",  "as your legacy sky",  "Twin star halo",    100 }
};

// ==================== PERSISTED BLOB (NVS "leg_v1") ====================
struct LegacyBlob {
  uint8_t  version              = 1;
  uint8_t  bondLevel            = 0;        // 0..4
  uint8_t  bondRewardMask       = 0;        // Bit i = BondLevel i milestone XP claimed
  uint8_t  storyMask            = 1;        // Bit 0..4 = Story chapters unlocked (Ch.1 open)
  uint8_t  storyRewardMask      = 0;        // Bit 0..4 = Story chapter XP claimed
  uint8_t  reserved0            = 0;
  uint16_t bondPoints           = 0;        // Monotonic accumulated bond history
  uint16_t qualityInteractions  = 0;        // Cooldown-gated genuine interactions (5-min gate)
  uint16_t exhibitMask          = 0;        // Bit 0..13 = Museum exhibit unlocked
  uint16_t exhibitRewardMask    = 0;        // Bit 0..13 = Museum exhibit XP claimed
  uint32_t exhibitDay[EXH_COUNT]= {0};      // YYYYMMDD unlock date (0 if offline/unknown)
  uint32_t storyDay[STORY_CHAPTER_COUNT] = {0};
  uint32_t checksum             = 0;
};

inline uint8_t popcount16(uint16_t v) {
  uint8_t c = 0;
  while (v) { v &= (v - 1U); c++; }
  return c;
}

inline uint32_t computeLegacyChecksum(const LegacyBlob& b) {
  const uint8_t* p = reinterpret_cast<const uint8_t*>(&b);
  size_t len = sizeof(LegacyBlob) - sizeof(b.checksum);
  uint32_t h = 2166136261UL;
  for (size_t i = 0; i < len; i++) {
    h ^= p[i];
    h *= 16777619UL;
  }
  return h;
}

struct LegacySnapshot {
  BondLevel bondLevel        = BOND_NEW;
  uint16_t  bondPoints       = 0;
  uint16_t  nextBondPoints   = 40;
  uint8_t   bondPct          = 0;
  uint8_t   exhibitsUnlocked = 0;
  uint8_t   storiesUnlocked  = 1;
  bool      dirty            = false;
  uint32_t  nvsWriteCount    = 0;
};

} // namespace LegacyMod
