#pragma once
#include <stdint.h>
#include <stddef.h>

// ============================================================================
// legacy/LegacyTypes.h
// DeskBuddy Living Legacy (Phase 5) + Bond Resonance & Evo×Bond Synergy (Phase 8):
//   1. Original 5 Bond Levels (preserved 100%)
//   2. Bond Resonance Layer (5 ranks beyond Legendary Bond, 16 unique sources)
//   3. Evolution × Bond Synergy Combinations (4 rare non-circular milestones)
//   4. DeskBuddy Museum (14 original + 4 Phase 8 exhibits = 18 total)
//   5. Living World Story Chapters (5 connected narrative chapters)
//
// Host-testable (zero Arduino dependency); lossless v1 -> v2 NVS migration!
// ============================================================================

namespace LegacyMod {

// ==================== 1. ORIGINAL 5 BOND LEVELS (PRESERVED) ====================
enum BondLevel : uint8_t {
  BOND_NEW         = 0, // 0+   pts: New Companion
  BOND_FAMILIAR    = 1, // 40+  pts: Familiar Pal
  BOND_TRUSTED     = 2, // 120+ pts: Trusted Buddy
  BOND_CLOSE       = 3, // 260+ pts: Close Partner
  BOND_LEGENDARY   = 4, // 480+ pts: Legendary Bond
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

// ==================== 2. PHASE 8: BOND RESONANCE (5 RANKS BEYOND LEGENDARY) ====================
enum ResonanceRank : uint8_t {
  RES_NONE         = 0, // Pre-Resonance (before Legendary or <3 sources)
  RES_CONNECTED    = 1, // Rank 1: Harmonic Link (3+ unique sources)
  RES_SYNCHRONIZED = 2, // Rank 2: Synchronized (6+ unique sources)
  RES_INSEPARABLE  = 3, // Rank 3: Inseparable (9+ unique sources)
  RES_ETERNAL      = 4, // Rank 4: Eternal Connection (12+ unique sources)
  RES_BEYOND       = 5, // Rank 5: Beyond Limits (14+ unique sources)
  RES_RANK_COUNT   = 6
};

struct ResonanceDef {
  ResonanceRank rank;
  const char*   name;
  const char*   shortTag;
  uint8_t       minSources;
  uint16_t      rewardXp;
  const char*   perk;
};

static const ResonanceDef RESONANCE_RANKS[RES_RANK_COUNT] = {
  { RES_NONE,         "Pre-Resonance",      "R0",  0,   0, "Reach Legendary Bond + 3 Sources" },
  { RES_CONNECTED,    "Harmonic Link",      "R1",  3,  45, "Harmonic pulse & warm bond echo"  },
  { RES_SYNCHRONIZED, "Synchronized",       "R2",  6,  60, "Pathfinder bond resonance active" },
  { RES_INSEPARABLE,  "Inseparable",        "R3",  9,  80, "Unlocks Resonance Crystal exhibit"},
  { RES_ETERNAL,      "Eternal Connection", "R4", 12, 100, "Eternal bond aura & world chime"  },
  { RES_BEYOND,       "Beyond Limits",      "R5", 14, 140, "True Beyond Limits soulmate aura" }
};

inline const char* resonanceName(ResonanceRank r) {
  return ((uint8_t)r < RES_RANK_COUNT) ? RESONANCE_RANKS[(uint8_t)r].name : "Pre-Resonance";
}

inline const char* resonanceShort(ResonanceRank r) {
  return ((uint8_t)r < RES_RANK_COUNT) ? RESONANCE_RANKS[(uint8_t)r].shortTag : "R0";
}

static constexpr uint8_t RES_SOURCE_COUNT = 16;

inline ResonanceRank resonanceRankFor(BondLevel bondLvl, uint8_t uniqueSourceCount) {
  if (bondLvl < BOND_LEGENDARY) return RES_NONE;
  ResonanceRank best = RES_NONE;
  for (uint8_t r = 1; r < RES_RANK_COUNT; r++) {
    if (uniqueSourceCount >= RESONANCE_RANKS[r].minSources) best = (ResonanceRank)r;
  }
  return best;
}

// ==================== 3. PHASE 8: EVOLUTION × BOND SYNERGY COMBINATIONS (4) ====================
static constexpr uint8_t SYNERGY_COUNT = 4;

struct SynergyDef {
  uint8_t     id;
  const char* name;
  const char* condition;
  const char* reward;
  uint16_t    rewardXp;
};

static const SynergyDef EVO_BOND_SYNERGIES[SYNERGY_COUNT] = {
  { 0, "Soulbound Awakening",  "Awakened Form + Legendary Bond",       "Soulbound home greeting & halo",   50 },
  { 1, "Pathfinder Resonance", "Any Evolution Path + Synchronized R2", "Path-tuned World & Bond reaction", 65 },
  { 2, "Celestial Harmony",    "Transcendent R3 + Inseparable R3",     "Rare celebration + Crystal Relic", 90 },
  { 3, "Beyond All Limits",    "Eternal Form R5 + Beyond Limits R5",   "Ultimate Beyond Limits Crown Aura",150 }
};

inline uint8_t computeSynergyMask(uint8_t ascRank, uint8_t evoPath, BondLevel bondLvl, ResonanceRank resRank) {
  uint8_t m = 0;
  if (ascRank >= 1 && bondLvl >= BOND_LEGENDARY)    m |= (1U << 0);
  if (evoPath >= 1 && resRank >= RES_SYNCHRONIZED)  m |= (1U << 1);
  if (ascRank >= 3 && resRank >= RES_INSEPARABLE)   m |= (1U << 2);
  if (ascRank >= 5 && resRank >= RES_BEYOND)        m |= (1U << 3);
  return m;
}

// ==================== 4. DESKBUDDY MUSEUM (14 ORIGINAL + 4 PHASE 8 = 18 EXHIBITS) ====================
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
  EXH_BRONZE_CREST      = 0,  // Unlock 5+ Bronze achievements
  EXH_SILVER_MEDAL      = 1,  // Unlock 3+ Silver achievement tiers
  EXH_GOLD_CHALICE      = 2,  // Unlock 2+ Gold achievement tiers
  EXH_PLATINUM_RELIC    = 3,  // Reach Platinum on any achievement
  EXH_CHAMPION_CUP      = 4,  // Complete an Arcade Championship Cup
  EXH_BUG_CORE_SHARD    = 5,  // Defeat Glitch Bug in Boss Arena
  EXH_GLACIER_HEART     = 6,  // Defeat Frost Golem in Boss Arena
  EXH_BASS_CROWN        = 7,  // Defeat all 3 Bosses (Desk Legend)
  EXH_COZY_SCARF        = 8,  // Visit Penguin Winter or Penguin Glacier
  EXH_FIVE_STAR_ATLAS   = 9,  // Discover all 5 Living World secrets
  EXH_EVOLUTION_PRISM   = 10, // Evolve to Buddy Bot or Elite Bot
  EXH_DEV_CORE_CHIP     = 11, // Discover the Secret Developer Vault
  EXH_COMPANION_LOCKET  = 12, // Reach Trusted Buddy Bond (Level 3+)
  EXH_STARLIGHT_BOOK    = 13, // Complete Story Chapter 5
  // Phase 8 Museum Expansions (preserving 0..13 untouched!)
  EXH_ASCENSION_CORE    = 14, // Reach Evolution Ascension Rank 2 (Overclock Form)
  EXH_PATH_CREST        = 15, // Attune any Evolution Path (Path variant!)
  EXH_RESONANCE_CRYSTAL = 16, // Reach Bond Resonance Inseparable (R3) or Celestial Harmony
  EXH_ETERNAL_RELIC     = 17, // Reach Celestial/Eternal Ascension + Eternal Resonance
  EXH_COUNT             = 18
};

static constexpr uint8_t EXH_COUNT_V1 = 14;

struct ExhibitDef {
  ExhibitId       id;
  const char*     name;
  const char*     shortHint; // Crisp OLED 1-line description/condition
  ExhibitCategory category;
  ExhibitRarity   rarity;
  uint16_t        xpReward;
};

static const ExhibitDef MUSEUM_EXHIBITS[EXH_COUNT] = {
  { EXH_BRONZE_CREST,      "Bronze Crest",    "5+ Bronze badges",    ECAT_TROPHY, RAR_COMMON,   20 },
  { EXH_SILVER_MEDAL,      "Silver Medal",    "3+ Silver tiers",     ECAT_TROPHY, RAR_UNCOMMON, 30 },
  { EXH_GOLD_CHALICE,      "Gold Chalice",    "2+ Gold tiers",       ECAT_TROPHY, RAR_RARE,     45 },
  { EXH_PLATINUM_RELIC,    "Platinum Relic",  "Any Platinum tier",   ECAT_TROPHY, RAR_MYTHIC,   80 },
  { EXH_CHAMPION_CUP,      "Champion Cup",    "Finish Arcade Cup",   ECAT_TROPHY, RAR_RARE,     35 },
  { EXH_BUG_CORE_SHARD,    "Bug Core Shard",  "Beat Glitch Bug",     ECAT_COMBAT, RAR_UNCOMMON, 25 },
  { EXH_GLACIER_HEART,     "Glacier Heart",   "Beat Frost Golem",    ECAT_COMBAT, RAR_RARE,     35 },
  { EXH_BASS_CROWN,        "Bass Crown",      "Beat all 3 Bosses",   ECAT_COMBAT, RAR_EPIC,     60 },
  { EXH_COZY_SCARF,        "Scarf Keepsake",  "Visit Penguin Snow",  ECAT_WORLD,  RAR_UNCOMMON, 25 },
  { EXH_FIVE_STAR_ATLAS,   "5-Star Atlas",    "All 5 World secrets", ECAT_WORLD,  RAR_EPIC,     60 },
  { EXH_EVOLUTION_PRISM,   "Evo Prism",       "Reach Buddy Bot",     ECAT_LEGACY, RAR_RARE,     35 },
  { EXH_DEV_CORE_CHIP,     "Dev Core Chip",   "Unlock Secret Vault", ECAT_LEGACY, RAR_EPIC,     55 },
  { EXH_COMPANION_LOCKET,  "Bond Locket",     "Reach Trusted Bond",  ECAT_LEGACY, RAR_RARE,     40 },
  { EXH_STARLIGHT_BOOK,    "Starlight Tome",  "Finish Story Ch.5",   ECAT_STORY,  RAR_MYTHIC,   75 },
  { EXH_ASCENSION_CORE,    "Ascension Core",  "Ascension Rank 2+",   ECAT_LEGACY, RAR_EPIC,     55 },
  { EXH_PATH_CREST,        "Path Crest",      "Attune an Evo Path",  ECAT_LEGACY, RAR_RARE,     45 },
  { EXH_RESONANCE_CRYSTAL, "Resonance Gem",   "Inseparable Bond R3", ECAT_LEGACY, RAR_EPIC,     65 },
  { EXH_ETERNAL_RELIC,     "Eternal Relic",   "Asc4+ & Eternal R4+", ECAT_STORY,  RAR_MYTHIC,  100 }
};

// ==================== 5. LIVING WORLD STORY CHAPTERS (5) ====================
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

// ==================== LEGACY V1 BLOB (KEPT STRICTLY FOR LOSSLESS V1 -> V2 MIGRATION!) ====================
struct LegacyBlobV1 {
  uint8_t  version;
  uint8_t  bondLevel;
  uint8_t  bondRewardMask;
  uint8_t  storyMask;
  uint8_t  storyRewardMask;
  uint8_t  reserved0;
  uint16_t bondPoints;
  uint16_t qualityInteractions;
  uint16_t exhibitMask;
  uint16_t exhibitRewardMask;
  uint32_t exhibitDay[EXH_COUNT_V1];
  uint32_t storyDay[STORY_CHAPTER_COUNT];
  uint32_t checksum;
};

// ==================== PERSISTED BLOB V2 (NVS "leg_v1") ====================
struct LegacyBlob {
  uint8_t  version              = 2;
  uint8_t  bondLevel            = 0;        // 0..4 (original 5 Bond Levels)
  uint8_t  bondRewardMask       = 0;        // Bit i = BondLevel i XP claimed
  uint8_t  storyMask            = 1;        // Bit 0..4 = Story chapters unlocked
  uint8_t  storyRewardMask      = 0;        // Bit 0..4 = Story chapter XP claimed
  uint8_t  resonanceRank        = 0;        // Phase 8: 0..5 Bond Resonance rank
  uint8_t  resonanceRewardMask  = 0;        // Phase 8: Bit 1..5 Resonance XP claimed exact-once
  uint8_t  synergyMask          = 0;        // Phase 8: Bit 0..3 Evo×Bond combos unlocked
  uint8_t  synergyRewardMask    = 0;        // Phase 8: Bit 0..3 Evo×Bond XP claimed exact-once
  uint8_t  reserved0            = 0;
  uint16_t bondPoints           = 0;        // Monotonic accumulated bond history
  uint16_t qualityInteractions  = 0;        // Cooldown-gated genuine interactions (5-min gate)
  uint16_t resonanceSourceMask  = 0;        // Phase 8: Bit 0..15 unique non-farmable Resonance sources
  uint32_t exhibitMask          = 0;        // Bit 0..17 = 18 Museum exhibits unlocked
  uint32_t exhibitRewardMask    = 0;        // Bit 0..17 = 18 Museum exhibits XP claimed
  uint32_t exhibitDay[EXH_COUNT]= {0};      // Real YYYYMMDD unlock dates (0 if offline)
  uint32_t storyDay[STORY_CHAPTER_COUNT] = {0};
  uint32_t resDay[5]            = {0};      // Real YYYYMMDD Resonance R1..R5 unlock dates
  uint32_t checksum             = 0;
};

inline uint8_t popcount16(uint32_t v) {
  uint8_t c = 0;
  while (v) { v &= (v - 1U); c++; }
  return c;
}

template <typename T>
inline uint32_t computeLegacyStructChecksum(const T& b) {
  const uint8_t* p = reinterpret_cast<const uint8_t*>(&b);
  size_t len = sizeof(T) - sizeof(b.checksum);
  uint32_t h = 2166136261UL;
  for (size_t i = 0; i < len; i++) {
    h ^= p[i];
    h *= 16777619UL;
  }
  return h;
}

inline uint32_t computeLegacyChecksum(const LegacyBlob& b) {
  return computeLegacyStructChecksum(b);
}

inline void migrateLegacyV1ToV2(const LegacyBlobV1& v1, LegacyBlob& v2) {
  v2 = LegacyBlob{};
  v2.version             = 2;
  v2.bondLevel           = v1.bondLevel;
  v2.bondRewardMask      = v1.bondRewardMask;
  v2.storyMask           = v1.storyMask | 0x01U;
  v2.storyRewardMask     = v1.storyRewardMask;
  v2.bondPoints          = v1.bondPoints;
  v2.qualityInteractions = v1.qualityInteractions;
  v2.exhibitMask         = (uint32_t)v1.exhibitMask;
  v2.exhibitRewardMask   = (uint32_t)v1.exhibitRewardMask;
  for (uint8_t i = 0; i < EXH_COUNT_V1; i++) v2.exhibitDay[i] = v1.exhibitDay[i];
  for (uint8_t i = 0; i < STORY_CHAPTER_COUNT; i++) v2.storyDay[i] = v1.storyDay[i];
  v2.checksum            = computeLegacyChecksum(v2);
}

struct LegacySnapshot {
  BondLevel     bondLevel        = BOND_NEW;
  ResonanceRank resonanceRank    = RES_NONE;
  uint16_t      bondPoints       = 0;
  uint16_t      nextBondPoints   = 40;
  uint8_t       bondPct          = 0;
  uint8_t       resSources       = 0;
  uint16_t      resSourceMask    = 0;
  uint8_t       synergyCount     = 0;
  uint8_t       synergyMask      = 0;
  uint8_t       exhibitsUnlocked = 0;
  uint8_t       storiesUnlocked  = 1;
  bool          dirty            = false;
  uint32_t      nvsWriteCount    = 0;
};

} // namespace LegacyMod
