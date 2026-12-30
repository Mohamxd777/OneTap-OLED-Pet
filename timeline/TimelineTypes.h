#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

// ============================================================================
// timeline/TimelineTypes.h
// DeskBuddy Evolution Phase 15 — Memory Timeline & Digital Postcards.
//
// Pure C++17 portable types, retention engine, deduplication, postcard catalog,
// and migration/checksum helpers (zero Arduino/OLED dependencies so both
// ESP32-C3 firmware and host C++17 CI tests execute identical logic!).
//
// Distinct from Museum (trophies), Achievements (tiered challenges), and Story
// Chapters (narrative beats): Timeline captures chronological life moments and
// generates collectible Digital Postcard souvenirs from landmark events.
// ============================================================================

namespace TimelineMod {

static constexpr uint32_t TIMELINE_MAGIC_V0  = 0x544C4D30UL; // 'TLM0' (legacy migration test/compat)
static constexpr uint32_t TIMELINE_MAGIC_V1  = 0x544C4D31UL; // 'TLM1'
static constexpr uint8_t  TIMELINE_VERSION   = 1;
static constexpr uint8_t  TIMELINE_CAPACITY  = 32;           // Bounded chronological store
static constexpr uint8_t  POSTCARD_COUNT     = 12;           // Collectible event souvenirs

// Memory record flags
static constexpr uint8_t  MFLAG_PERMANENT    = 0x01U;        // Protected from eviction
static constexpr uint8_t  MFLAG_FIRST_TIME   = 0x02U;        // First-time life milestone
static constexpr uint8_t  MFLAG_HAS_POSTCARD = 0x04U;        // Linked to a Digital Postcard

enum MemoryCategory : uint8_t {
  MEM_CAT_EVOLUTION = 0,
  MEM_CAT_BOSS      = 1,
  MEM_CAT_WORLD     = 2,
  MEM_CAT_BOND      = 3,
  MEM_CAT_ARCADE    = 4,
  MEM_CAT_MILESTONE = 5,
  MEM_CAT_COUNT     = 6
};

enum MemorySystem : uint8_t {
  MEM_SYS_EVOLUTION   = 0,
  MEM_SYS_BOSS        = 1,
  MEM_SYS_WORLD       = 2,
  MEM_SYS_LEGACY      = 3,
  MEM_SYS_PROGRESSION = 4,
  MEM_SYS_ARCADE      = 5,
  MEM_SYS_CUSTOM      = 6,
  MEM_SYS_GHOST       = 7,
  MEM_SYS_FOCUS       = 8,
  MEM_SYS_COUNT       = 9
};

enum MemoryRarity : uint8_t {
  MEM_RAR_COMMON    = 0,
  MEM_RAR_RARE      = 1,
  MEM_RAR_EPIC      = 2,
  MEM_RAR_LEGENDARY = 3,
  MEM_RAR_COUNT     = 4
};

enum MemoryVisualId : uint8_t {
  MVIS_SPARK  = 0,
  MVIS_CROWN  = 1,
  MVIS_SWORD  = 2,
  MVIS_GLOBE  = 3,
  MVIS_HEART  = 4,
  MVIS_TROPHY = 5,
  MVIS_STAR   = 6,
  MVIS_SNOW   = 7,
  MVIS_PORTAL = 8,
  MVIS_GHOST  = 9,
  MVIS_FLAME  = 10,
  MVIS_BOOK   = 11,
  MVIS_COUNT  = 12
};

enum MemoryFilter : uint8_t {
  FILTER_ALL           = 0,
  FILTER_FIRST_TIME    = 1,
  FILTER_RARE          = 2,
  FILTER_PERMANENT     = 3,
  FILTER_CAT_EVOLUTION = 4,
  FILTER_CAT_BOSS      = 5,
  FILTER_CAT_WORLD     = 6,
  FILTER_CAT_BOND      = 7,
  FILTER_CAT_ARCADE    = 8,
  FILTER_CAT_MILESTONE = 9,
  FILTER_COUNT         = 10
};

// Canonical Permanent Milestone Event IDs (1..26) — bit-indexed in permanentMask!
// Ordinary / non-permanent repeatable events use IDs >= 100 (subject to bounded eviction).
enum MemoryEventId : uint16_t {
  EVT_NONE                = 0,

  // --- Permanent Milestones (1..26, protected from eviction, recorded once) ---
  EVT_FIRST_BOSS_WIN      = 1,
  EVT_BOSS_GLITCH_CLEAR   = 2,
  EVT_BOSS_FROST_CLEAR    = 3,
  EVT_BOSS_MEGADJ_CLEAR   = 4,
  EVT_ALL_BOSSES_CLEAR    = 5,

  EVT_FIRST_EVO_BUDDY     = 6,
  EVT_EVO_ELITE           = 7,
  EVT_FIRST_ASCENSION     = 8,
  EVT_ASC_ETERNAL         = 9,
  EVT_FIRST_EVO_PATH      = 10,

  EVT_FIRST_WORLD_SECRET  = 11,
  EVT_ALL_WORLD_SECRETS   = 12,
  EVT_FIRST_RARE_WEVT     = 13,
  EVT_WINTER_DISCOVERY    = 14,
  EVT_SECRET_VAULT_OPEN   = 15,
  EVT_FIRST_SECRET_EVENT  = 16,

  EVT_FIRST_GAME_WIN      = 17,
  EVT_FIRST_CUP_WIN       = 18,
  EVT_FIRST_BOSS_RUSH     = 19,
  EVT_FIRST_GHOST_WIN     = 20,
  EVT_FIRST_FOCUS_DONE    = 21,

  EVT_FIRST_GOLD_ACH      = 22,
  EVT_FIRST_PLATINUM_ACH  = 23,

  EVT_BOND_TRUSTED        = 24,
  EVT_BOND_LEGENDARY      = 25,
  EVT_FIRST_RESONANCE     = 26,
  EVT_STORY_FINALE        = 27,
  EVT_FIRST_SECRET_DIM    = 28,
  EVT_ALL_SECRET_DIMS     = 29,
  EVT_FIRST_CONTRACT_DONE = 30,
  EVT_MASTER_CONTRACT     = 31,
  EVT_FIRST_CONSTELLATION = 32,
  EVT_POLARIS_KEYSTONE    = 33,

  EVT_PERM_MAX            = 33,

  // --- Ordinary / Non-Permanent Event ID Ranges (100..255) ---
  // Used for notable non-permanent moments (secondary achievements, extra world
  // events, arena replays, level milestones); safely evicted when capacity fills.
  EVT_ORD_LEVEL_BASE      = 100, // + level bucket (e.g. L3, L6, L12...)
  EVT_ORD_WORLD_EVT_BASE  = 140, // + world event id (0..14)
  EVT_ORD_ACH_BASE        = 170, // + achievement id (0..13)
  EVT_ORD_CUSTOM_BASE     = 200  // + dynamic ordinary test/runtime events
};

enum PostcardId : uint8_t {
  PC_FIRST_BOSS      = 0,
  PC_ALL_BOSSES      = 1,
  PC_FIRST_EVO       = 2,
  PC_ELITE_EVO       = 3,
  PC_FIRST_ASC       = 4,
  PC_SECRET_VAULT    = 5,
  PC_FIRST_WORLD_SEC = 6,
  PC_WINTER_MAGIC    = 7,
  PC_RARE_ACH        = 8,
  PC_SPECIAL_BOND    = 9,
  PC_BOND_RESONANCE  = 10,
  PC_FIRST_CUP       = 11
};

struct MemoryCatalogEntry {
  uint16_t       eventId;
  MemoryCategory category;
  MemorySystem   system;
  MemoryRarity   rarity;
  MemoryVisualId visualId;
  uint8_t        flags;
  uint8_t        postcardId; // 0..POSTCARD_COUNT-1 or 0xFF if none
  const char*    title;
  const char*    desc;
};

struct PostcardDef {
  PostcardId     id;
  const char*    code;       // Compact unique string code ("PC-01".."PC-12")
  uint16_t       eventId;    // Triggering Timeline event reference
  const char*    title;
  MemoryRarity   rarity;
  MemoryVisualId visualId;
  const char*    stampCode;  // Visual postal stamp tag
  const char*    themeTag;   // Compact visual palette hint for Phase 23
  const char*    unlockCond; // Human-readable unlock condition
};

// Compact 16-byte persisted Memory Record (zero heap strings!)
struct MemoryRecord {
  uint16_t eventId;
  uint8_t  category;
  uint8_t  system;
  uint8_t  rarity;
  uint8_t  visualId;
  uint8_t  flags;
  uint8_t  param;
  uint32_t dayKey;   // YYYYMMDD (0 when recorded offline without NTP sync)
  uint32_t seq;      // Monotonic strictly increasing chronological sequence
};

// Legacy V0 blob layout (pre-postcard schema) for verified migration safety
struct TimelineBlobV0 {
  uint32_t     magic;
  uint8_t      version;
  uint8_t      count;
  uint16_t     reserved;
  uint32_t     nextSeq;
  uint32_t     evictedCount;
  uint64_t     permanentMask;
  MemoryRecord records[16];
  uint32_t     checksum;
};

// Versioned V1 persisted NVS blob stored atomically in isolated namespace "time_v1"
struct TimelineBlob {
  uint32_t     magic         = TIMELINE_MAGIC_V1;
  uint8_t      version       = TIMELINE_VERSION;
  uint8_t      count         = 0;
  uint16_t     postcardMask  = 0;
  uint32_t     nextSeq       = 0;
  uint32_t     evictedCount  = 0;
  uint64_t     permanentMask = 0;
  uint32_t     postcardDay[POSTCARD_COUNT] = {};
  uint32_t     postcardSeq[POSTCARD_COUNT] = {};
  MemoryRecord records[TIMELINE_CAPACITY]  = {};
  uint32_t     checksum      = 0;
};

struct TimelineSnapshot {
  uint8_t  memoryCount       = 0;
  uint8_t  permanentCount    = 0;
  uint8_t  postcardCount     = 0;
  uint16_t postcardMask      = 0;
  uint32_t totalRecorded     = 0;
  uint32_t evictedCount      = 0;
  bool     dirty             = false;
  uint32_t nvsWriteCount     = 0;
};

// ============================================================================
// Static Catalogs (Flash/ROM — Zero RAM Bloat)
// ============================================================================

static constexpr MemoryCatalogEntry MEMORY_CATALOG[] = {
  { EVT_FIRST_BOSS_WIN,     MEM_CAT_BOSS,      MEM_SYS_BOSS,        MEM_RAR_RARE,      MVIS_SWORD,  MFLAG_PERMANENT | MFLAG_FIRST_TIME | MFLAG_HAS_POSTCARD, PC_FIRST_BOSS,      "First Boss Victory",   "Won your first Boss Arena battle"     },
  { EVT_BOSS_GLITCH_CLEAR,  MEM_CAT_BOSS,      MEM_SYS_BOSS,        MEM_RAR_COMMON,    MVIS_SWORD,  MFLAG_PERMANENT | MFLAG_FIRST_TIME,                      0xFF,               "Glitch Bug Defeated",  "Cleared Glitch Bug in Boss Arena"     },
  { EVT_BOSS_FROST_CLEAR,   MEM_CAT_BOSS,      MEM_SYS_BOSS,        MEM_RAR_RARE,      MVIS_SNOW,   MFLAG_PERMANENT | MFLAG_FIRST_TIME,                      0xFF,               "Frost Golem Shattered","Defeated the icy Frost Golem"         },
  { EVT_BOSS_MEGADJ_CLEAR,  MEM_CAT_BOSS,      MEM_SYS_BOSS,        MEM_RAR_EPIC,      MVIS_FLAME,  MFLAG_PERMANENT | MFLAG_FIRST_TIME,                      0xFF,               "Mega DJ Outplayed",    "Silenced Mega DJ Bot in combat"       },
  { EVT_ALL_BOSSES_CLEAR,   MEM_CAT_BOSS,      MEM_SYS_BOSS,        MEM_RAR_LEGENDARY, MVIS_CROWN,  MFLAG_PERMANENT | MFLAG_FIRST_TIME | MFLAG_HAS_POSTCARD, PC_ALL_BOSSES,      "Arena Grand Victory",  "Cleared every Boss Arena guardian"    },

  { EVT_FIRST_EVO_BUDDY,    MEM_CAT_EVOLUTION, MEM_SYS_EVOLUTION,   MEM_RAR_RARE,      MVIS_SPARK,  MFLAG_PERMANENT | MFLAG_FIRST_TIME | MFLAG_HAS_POSTCARD, PC_FIRST_EVO,       "First Evolution!",     "Evolved from Baby Bot to Buddy Bot"   },
  { EVT_EVO_ELITE,          MEM_CAT_EVOLUTION, MEM_SYS_EVOLUTION,   MEM_RAR_EPIC,      MVIS_FLAME,  MFLAG_PERMANENT | MFLAG_FIRST_TIME | MFLAG_HAS_POSTCARD, PC_ELITE_EVO,       "Elite Bot Awakened",   "Reached Elite Bot evolution stage"    },
  { EVT_FIRST_ASCENSION,    MEM_CAT_EVOLUTION, MEM_SYS_EVOLUTION,   MEM_RAR_LEGENDARY, MVIS_STAR,   MFLAG_PERMANENT | MFLAG_FIRST_TIME | MFLAG_HAS_POSTCARD, PC_FIRST_ASC,       "First Ascension",      "Transcended max level to Awakened"    },
  { EVT_ASC_ETERNAL,        MEM_CAT_EVOLUTION, MEM_SYS_EVOLUTION,   MEM_RAR_LEGENDARY, MVIS_CROWN,  MFLAG_PERMANENT | MFLAG_FIRST_TIME,                      0xFF,               "Eternal Form",         "Reached pinnacle Eternal Ascension"   },
  { EVT_FIRST_EVO_PATH,     MEM_CAT_EVOLUTION, MEM_SYS_EVOLUTION,   MEM_RAR_RARE,      MVIS_SPARK,  MFLAG_PERMANENT | MFLAG_FIRST_TIME,                      0xFF,               "Path Chosen",          "Selected an Evolution specialization" },

  { EVT_FIRST_WORLD_SECRET, MEM_CAT_WORLD,     MEM_SYS_WORLD,       MEM_RAR_RARE,      MVIS_GLOBE,  MFLAG_PERMANENT | MFLAG_FIRST_TIME | MFLAG_HAS_POSTCARD, PC_FIRST_WORLD_SEC, "First World Secret",   "Uncovered a hidden Living World relic"},
  { EVT_ALL_WORLD_SECRETS,  MEM_CAT_WORLD,     MEM_SYS_WORLD,       MEM_RAR_LEGENDARY, MVIS_GLOBE,  MFLAG_PERMANENT | MFLAG_FIRST_TIME,                      0xFF,               "Atlas Complete",       "Found all 5 Living World secrets"     },
  { EVT_FIRST_RARE_WEVT,    MEM_CAT_WORLD,     MEM_SYS_WORLD,       MEM_RAR_EPIC,      MVIS_STAR,   MFLAG_PERMANENT | MFLAG_FIRST_TIME,                      0xFF,               "Rare World Phenomenon","Experienced a rare Living World event"},
  { EVT_WINTER_DISCOVERY,   MEM_CAT_WORLD,     MEM_SYS_PROGRESSION, MEM_RAR_RARE,      MVIS_SNOW,   MFLAG_PERMANENT | MFLAG_FIRST_TIME | MFLAG_HAS_POSTCARD, PC_WINTER_MAGIC,    "Penguin Winter Day",   "First snowfall with Penguin friends"  },
  { EVT_SECRET_VAULT_OPEN,  MEM_CAT_MILESTONE, MEM_SYS_ARCADE,      MEM_RAR_EPIC,      MVIS_PORTAL, MFLAG_PERMANENT | MFLAG_FIRST_TIME | MFLAG_HAS_POSTCARD, PC_SECRET_VAULT,    "Secret Vault Found",   "Entered the hidden Developer Vault"   },
  { EVT_FIRST_SECRET_EVENT, MEM_CAT_MILESTONE, MEM_SYS_CUSTOM,      MEM_RAR_RARE,      MVIS_STAR,   MFLAG_PERMANENT | MFLAG_FIRST_TIME,                      0xFF,               "First Secret Event",   "Witnessed a rare home surprise"       },

  { EVT_FIRST_GAME_WIN,     MEM_CAT_ARCADE,    MEM_SYS_ARCADE,      MEM_RAR_COMMON,    MVIS_TROPHY, MFLAG_PERMANENT | MFLAG_FIRST_TIME,                      0xFF,               "First Arcade Win",     "Scored your very first game victory"  },
  { EVT_FIRST_CUP_WIN,      MEM_CAT_ARCADE,    MEM_SYS_ARCADE,      MEM_RAR_EPIC,      MVIS_TROPHY, MFLAG_PERMANENT | MFLAG_FIRST_TIME | MFLAG_HAS_POSTCARD, PC_FIRST_CUP,       "First Cup Champion",   "Completed an Arcade Championship Cup" },
  { EVT_FIRST_BOSS_RUSH,    MEM_CAT_ARCADE,    MEM_SYS_ARCADE,      MEM_RAR_LEGENDARY, MVIS_SWORD,  MFLAG_PERMANENT | MFLAG_FIRST_TIME,                      0xFF,               "Boss Rush Cleared",    "Conquered the 3-Boss Rush Gauntlet"   },
  { EVT_FIRST_GHOST_WIN,    MEM_CAT_ARCADE,    MEM_SYS_GHOST,       MEM_RAR_RARE,      MVIS_GHOST,  MFLAG_PERMANENT | MFLAG_FIRST_TIME,                      0xFF,               "Outran Your Ghost",    "Beat your Personal Ghost Rival"       },
  { EVT_FIRST_FOCUS_DONE,   MEM_CAT_MILESTONE, MEM_SYS_FOCUS,       MEM_RAR_COMMON,    MVIS_BOOK,   MFLAG_PERMANENT | MFLAG_FIRST_TIME,                      0xFF,               "First Focus Session",  "Finished a full Pomodoro deep work"   },

  { EVT_FIRST_GOLD_ACH,     MEM_CAT_MILESTONE, MEM_SYS_PROGRESSION, MEM_RAR_EPIC,      MVIS_TROPHY, MFLAG_PERMANENT | MFLAG_FIRST_TIME | MFLAG_HAS_POSTCARD, PC_RARE_ACH,        "Rare Mastery Earned",  "Unlocked your first Gold mastery tier"},
  { EVT_FIRST_PLATINUM_ACH, MEM_CAT_MILESTONE, MEM_SYS_PROGRESSION, MEM_RAR_LEGENDARY, MVIS_CROWN,  MFLAG_PERMANENT | MFLAG_FIRST_TIME,                      0xFF,               "Platinum Legend",      "Reached Platinum tier mastery"        },

  { EVT_BOND_TRUSTED,       MEM_CAT_BOND,      MEM_SYS_LEGACY,      MEM_RAR_RARE,      MVIS_HEART,  MFLAG_PERMANENT | MFLAG_FIRST_TIME | MFLAG_HAS_POSTCARD, PC_SPECIAL_BOND,    "Trusted Companion",    "Deepened Bond to Trusted Partner"     },
  { EVT_BOND_LEGENDARY,     MEM_CAT_BOND,      MEM_SYS_LEGACY,      MEM_RAR_LEGENDARY, MVIS_HEART,  MFLAG_PERMANENT | MFLAG_FIRST_TIME,                      0xFF,               "Legendary Bond",       "Reached maximum Legendary Bond"       },
  { EVT_FIRST_RESONANCE,    MEM_CAT_BOND,      MEM_SYS_LEGACY,      MEM_RAR_LEGENDARY, MVIS_HEART,  MFLAG_PERMANENT | MFLAG_FIRST_TIME | MFLAG_HAS_POSTCARD, PC_BOND_RESONANCE,  "Resonance Awakened",   "Unlocked first Bond Resonance tier"   },
  { EVT_STORY_FINALE,       MEM_CAT_BOND,      MEM_SYS_LEGACY,      MEM_RAR_EPIC,      MVIS_BOOK,   MFLAG_PERMANENT | MFLAG_FIRST_TIME,                      0xFF,               "Starlight Finale",     "Unlocked Story Chapter 5 finale"      },
  { EVT_FIRST_SECRET_DIM,   MEM_CAT_WORLD,     MEM_SYS_WORLD,       MEM_RAR_LEGENDARY, MVIS_PORTAL, MFLAG_PERMANENT | MFLAG_FIRST_TIME | MFLAG_HAS_POSTCARD, PC_SECRET_VAULT,    "First Secret Dimension","Stepped through a hidden world rift" },
  { EVT_ALL_SECRET_DIMS,    MEM_CAT_WORLD,     MEM_SYS_WORLD,       MEM_RAR_LEGENDARY, MVIS_CROWN,  MFLAG_PERMANENT | MFLAG_FIRST_TIME,                      0xFF,               "Dimensions Mastered",  "Completed all 4 Secret Dimensions"    },
  { EVT_FIRST_CONTRACT_DONE,MEM_CAT_ARCADE,    MEM_SYS_ARCADE,      MEM_RAR_RARE,      MVIS_TROPHY, MFLAG_PERMANENT | MFLAG_FIRST_TIME,                      0xFF,               "First Contract Done",  "Completed an Arcade Challenge Contract"},
  { EVT_MASTER_CONTRACT,    MEM_CAT_ARCADE,    MEM_SYS_ARCADE,      MEM_RAR_EPIC,      MVIS_CROWN,  MFLAG_PERMANENT | MFLAG_FIRST_TIME,                      0xFF,               "Master Contractor",    "Cleared a Master Arcade Contract"     },
  { EVT_FIRST_CONSTELLATION,MEM_CAT_MILESTONE, MEM_SYS_LEGACY,      MEM_RAR_RARE,      MVIS_STAR,   MFLAG_PERMANENT | MFLAG_FIRST_TIME,                      0xFF,               "First Star Lit",       "Lit your first Constellation star"    },
  { EVT_POLARIS_KEYSTONE,   MEM_CAT_MILESTONE, MEM_SYS_LEGACY,      MEM_RAR_LEGENDARY, MVIS_CROWN,  MFLAG_PERMANENT | MFLAG_FIRST_TIME,                      0xFF,               "Apex Polaris Lit",     "Completed the Apex Polaris keystone"  }
};
static constexpr uint8_t MEMORY_CATALOG_COUNT =
  (uint8_t)(sizeof(MEMORY_CATALOG) / sizeof(MEMORY_CATALOG[0]));

static constexpr PostcardDef POSTCARD_DEFS[POSTCARD_COUNT] = {
  { PC_FIRST_BOSS,      "PC-01", EVT_FIRST_BOSS_WIN,     "Boss Busters",       MEM_RAR_RARE,      MVIS_SWORD,  "ARENA-01", "crimson",   "Win first Boss Battle"      },
  { PC_ALL_BOSSES,      "PC-02", EVT_ALL_BOSSES_CLEAR,   "Arena Champions",    MEM_RAR_LEGENDARY, MVIS_CROWN,  "ARENA-MX", "gold",      "Defeat all 3 Bosses"        },
  { PC_FIRST_EVO,       "PC-03", EVT_FIRST_EVO_BUDDY,    "Growing Up!",        MEM_RAR_RARE,      MVIS_SPARK,  "EVO-01",   "cyan",      "Evolve to Buddy Bot"        },
  { PC_ELITE_EVO,       "PC-04", EVT_EVO_ELITE,          "Elite Horizon",      MEM_RAR_EPIC,      MVIS_FLAME,  "EVO-ELT",  "violet",    "Reach Elite Bot stage"      },
  { PC_FIRST_ASC,       "PC-05", EVT_FIRST_ASCENSION,    "Beyond Limits",      MEM_RAR_LEGENDARY, MVIS_STAR,   "ASC-01",   "celestial", "Unlock Awakened Ascension"  },
  { PC_SECRET_VAULT,    "PC-06", EVT_SECRET_VAULT_OPEN,  "Secret Dimension",   MEM_RAR_EPIC,      MVIS_PORTAL, "DEV-DIM",  "matrix",    "Unlock Secret Dev Vault"    },
  { PC_FIRST_WORLD_SEC, "PC-07", EVT_FIRST_WORLD_SECRET, "Hidden Trail",       MEM_RAR_RARE,      MVIS_GLOBE,  "WLD-01",   "emerald",   "Find first World Secret"    },
  { PC_WINTER_MAGIC,    "PC-08", EVT_WINTER_DISCOVERY,   "Glacier Greetings",  MEM_RAR_RARE,      MVIS_SNOW,   "ICE-01",   "frost",     "Visit Penguin Winter"       },
  { PC_RARE_ACH,        "PC-09", EVT_FIRST_GOLD_ACH,     "Golden Triumph",     MEM_RAR_EPIC,      MVIS_TROPHY, "ACH-GLD",  "amber",     "Earn Gold/Plat Mastery"     },
  { PC_SPECIAL_BOND,    "PC-10", EVT_BOND_TRUSTED,       "Kindred Spirits",    MEM_RAR_RARE,      MVIS_HEART,  "BND-01",   "rose",      "Reach Trusted Bond"         },
  { PC_BOND_RESONANCE,  "PC-11", EVT_FIRST_RESONANCE,    "Harmonic Echo",      MEM_RAR_LEGENDARY, MVIS_HEART,  "RES-01",   "aurora",    "Unlock Bond Resonance"      },
  { PC_FIRST_CUP,       "PC-12", EVT_FIRST_CUP_WIN,      "Cup Souvenir",       MEM_RAR_EPIC,      MVIS_TROPHY, "CUP-01",   "neon",      "Win first Arcade Cup"       }
};

// ============================================================================
// Label & Catalog Lookups
// ============================================================================

inline const char* categoryName(MemoryCategory c) {
  static const char* const NAMES[MEM_CAT_COUNT] = {
    "Evolution", "Boss", "World", "Bond", "Arcade", "Milestone"
  };
  return ((uint8_t)c < MEM_CAT_COUNT) ? NAMES[(uint8_t)c] : "Milestone";
}

inline const char* systemName(MemorySystem s) {
  static const char* const NAMES[MEM_SYS_COUNT] = {
    "Evolution", "Boss", "World", "Legacy", "Progression", "Arcade", "Custom", "Ghost", "Focus"
  };
  return ((uint8_t)s < MEM_SYS_COUNT) ? NAMES[(uint8_t)s] : "System";
}

inline const char* rarityName(MemoryRarity r) {
  static const char* const NAMES[MEM_RAR_COUNT] = {
    "Common", "Rare", "Epic", "Legendary"
  };
  return ((uint8_t)r < MEM_RAR_COUNT) ? NAMES[(uint8_t)r] : "Common";
}

inline const char* rarityShort(MemoryRarity r) {
  static const char* const SHORT[MEM_RAR_COUNT] = { "CMN", "RARE", "EPIC", "LGND" };
  return ((uint8_t)r < MEM_RAR_COUNT) ? SHORT[(uint8_t)r] : "CMN";
}

inline const char* filterName(MemoryFilter f) {
  static const char* const NAMES[FILTER_COUNT] = {
    "All", "First-Time", "Rare+", "Permanent",
    "Evolution", "Boss", "World", "Bond", "Arcade", "Milestone"
  };
  return ((uint8_t)f < FILTER_COUNT) ? NAMES[(uint8_t)f] : "All";
}

inline const MemoryCatalogEntry* findCatalogEntry(uint16_t eventId) {
  for (uint8_t i = 0; i < MEMORY_CATALOG_COUNT; i++) {
    if (MEMORY_CATALOG[i].eventId == eventId) return &MEMORY_CATALOG[i];
  }
  return nullptr;
}

inline const char* memoryTitleFor(const MemoryRecord& r) {
  const MemoryCatalogEntry* e = findCatalogEntry(r.eventId);
  if (e) return e->title;
  if (r.eventId >= EVT_ORD_WORLD_EVT_BASE && r.eventId < EVT_ORD_ACH_BASE) return "World Event Memory";
  if (r.eventId >= EVT_ORD_ACH_BASE && r.eventId < EVT_ORD_CUSTOM_BASE)    return "Achievement Note";
  if (r.eventId >= EVT_ORD_LEVEL_BASE && r.eventId < EVT_ORD_WORLD_EVT_BASE) return "Level Milestone";
  return "DeskBuddy Moment";
}

inline const char* memoryDescFor(const MemoryRecord& r) {
  const MemoryCatalogEntry* e = findCatalogEntry(r.eventId);
  if (e) return e->desc;
  if (r.eventId >= EVT_ORD_WORLD_EVT_BASE && r.eventId < EVT_ORD_ACH_BASE) return "Logged a Living World occurrence";
  if (r.eventId >= EVT_ORD_ACH_BASE && r.eventId < EVT_ORD_CUSTOM_BASE)    return "Unlocked an Achievement tier";
  if (r.eventId >= EVT_ORD_LEVEL_BASE && r.eventId < EVT_ORD_WORLD_EVT_BASE) return "Reached a new Evolution level";
  return "Recorded a DeskBuddy activity";
}

inline uint8_t popcount16TL(uint16_t v) {
  uint8_t c = 0;
  while (v) { c += (uint8_t)(v & 1U); v >>= 1; }
  return c;
}

// ============================================================================
// Pure Checksum, Validation, Migration & Bounded Priority Retention Engine
// ============================================================================

inline uint32_t fnv1aBytes(const uint8_t* bytes, size_t len) {
  uint32_t h = 2166136261UL;
  for (size_t i = 0; i < len; i++) {
    h ^= bytes[i];
    h *= 16777619UL;
  }
  return h;
}

inline uint32_t computeTimelineChecksum(const TimelineBlob& b) {
  return fnv1aBytes(reinterpret_cast<const uint8_t*>(&b), offsetof(TimelineBlob, checksum));
}

inline uint32_t computeTimelineV0Checksum(const TimelineBlobV0& b) {
  return fnv1aBytes(reinterpret_cast<const uint8_t*>(&b), offsetof(TimelineBlobV0, checksum));
}

inline bool isPermanentEventId(uint16_t eventId) {
  return (eventId >= 1 && eventId <= (uint16_t)EVT_PERM_MAX);
}

inline bool hasRecordedEvent(const TimelineBlob& b, uint16_t eventId) {
  if (eventId == EVT_NONE) return true;
  if (isPermanentEventId(eventId)) {
    uint64_t bit = 1ULL << (uint64_t)(eventId - 1U);
    if ((b.permanentMask & bit) != 0) return true;
  }
  uint8_t cnt = (b.count <= TIMELINE_CAPACITY) ? b.count : TIMELINE_CAPACITY;
  for (uint8_t i = 0; i < cnt; i++) {
    if (b.records[i].eventId == eventId) return true;
  }
  return false;
}

inline bool isPostcardUnlocked(const TimelineBlob& b, PostcardId id) {
  if ((uint8_t)id >= POSTCARD_COUNT) return false;
  return (b.postcardMask & (uint16_t)(1U << (uint8_t)id)) != 0;
}

inline bool unlockPostcardInBlob(TimelineBlob& b, PostcardId id, uint32_t dayKey, uint32_t seq) {
  if ((uint8_t)id >= POSTCARD_COUNT) return false;
  uint16_t bit = (uint16_t)(1U << (uint8_t)id);
  if ((b.postcardMask & bit) != 0) return false; // Exact-once duplicate prevention!
  b.postcardMask |= bit;
  b.postcardDay[(uint8_t)id] = dayKey;
  b.postcardSeq[(uint8_t)id] = seq;
  return true;
}

// Find the lowest-priority evictable slot (NEVER returns a PERMANENT record!).
// Priority order for eviction: non-permanent only -> lowest rarity -> oldest seq.
inline int8_t findEvictionCandidate(const TimelineBlob& b) {
  uint8_t cnt = (b.count <= TIMELINE_CAPACITY) ? b.count : TIMELINE_CAPACITY;
  int8_t  bestIdx = -1;
  uint8_t bestRar = 255;
  uint32_t bestSeq = 0xFFFFFFFFUL;

  for (uint8_t i = 0; i < cnt; i++) {
    const MemoryRecord& r = b.records[i];
    if ((r.flags & MFLAG_PERMANENT) != 0) continue; // HARD PROTECTION: NEVER evict permanent milestones!
    if (r.rarity < bestRar || (r.rarity == bestRar && r.seq < bestSeq)) {
      bestIdx = (int8_t)i;
      bestRar = r.rarity;
      bestSeq = r.seq;
    }
  }
  return bestIdx;
}

// Record a memory into TimelineBlob with strict deduplication, monotonic chronology,
// bounded storage, priority protection, and automatic linked Digital Postcard unlock.
inline bool recordMemoryInBlob(TimelineBlob& b,
                               uint16_t eventId,
                               MemoryCategory cat,
                               MemorySystem sys,
                               MemoryRarity rar,
                               MemoryVisualId vis,
                               uint8_t flags,
                               uint8_t param,
                               uint32_t dayKey,
                               uint8_t linkedPostcardId = 0xFF,
                               bool* postcardUnlockedOut = nullptr) {
  if (postcardUnlockedOut) *postcardUnlockedOut = false;
  if (eventId == EVT_NONE) return false;

  // 1. Duplicate prevention (both permanent bitmask and active timeline scan)
  if (hasRecordedEvent(b, eventId)) return false;

  // 2. Enforce bounded capacity with strict permanent-milestone retention protection
  if (b.count >= TIMELINE_CAPACITY) {
    int8_t evictIdx = findEvictionCandidate(b);
    if (evictIdx < 0) {
      // All slots are occupied by PERMANENT milestones — refuse eviction!
      return false;
    }
    // Shift left to preserve strict chronological ordering
    for (uint8_t i = (uint8_t)evictIdx; i + 1U < b.count; i++) {
      b.records[i] = b.records[i + 1U];
    }
    b.count--;
    b.evictedCount++;
  }

  // 3. Assign strictly increasing monotonic sequence for guaranteed chronology
  b.nextSeq++;
  MemoryRecord& dst = b.records[b.count++];
  dst.eventId  = eventId;
  dst.category = (uint8_t)cat;
  dst.system   = (uint8_t)sys;
  dst.rarity   = (uint8_t)rar;
  dst.visualId = (uint8_t)vis;
  dst.flags    = flags;
  dst.param    = param;
  dst.dayKey   = dayKey;
  dst.seq      = b.nextSeq;

  if (isPermanentEventId(eventId)) {
    b.permanentMask |= (1ULL << (uint64_t)(eventId - 1U));
  }

  // 4. Automatically generate linked Digital Postcard souvenir (exact-once!)
  if (linkedPostcardId < POSTCARD_COUNT) {
    bool pcNew = unlockPostcardInBlob(b, (PostcardId)linkedPostcardId, dayKey, dst.seq);
    if (postcardUnlockedOut) *postcardUnlockedOut = pcNew;
  }

  b.checksum = computeTimelineChecksum(b);
  return true;
}

inline bool recordCatalogEventInBlob(TimelineBlob& b,
                                     MemoryEventId eventId,
                                     uint32_t dayKey,
                                     uint8_t param = 0,
                                     bool* postcardUnlockedOut = nullptr) {
  const MemoryCatalogEntry* e = findCatalogEntry((uint16_t)eventId);
  if (!e) return false;
  return recordMemoryInBlob(b, e->eventId, e->category, e->system, e->rarity,
                            e->visualId, e->flags, param, dayKey,
                            e->postcardId, postcardUnlockedOut);
}

inline bool matchesFilter(const MemoryRecord& r, MemoryFilter f) {
  switch (f) {
    case FILTER_ALL:           return true;
    case FILTER_FIRST_TIME:    return (r.flags & MFLAG_FIRST_TIME) != 0;
    case FILTER_RARE:          return r.rarity >= (uint8_t)MEM_RAR_RARE;
    case FILTER_PERMANENT:     return (r.flags & MFLAG_PERMANENT) != 0;
    case FILTER_CAT_EVOLUTION: return r.category == (uint8_t)MEM_CAT_EVOLUTION;
    case FILTER_CAT_BOSS:      return r.category == (uint8_t)MEM_CAT_BOSS;
    case FILTER_CAT_WORLD:     return r.category == (uint8_t)MEM_CAT_WORLD;
    case FILTER_CAT_BOND:      return r.category == (uint8_t)MEM_CAT_BOND;
    case FILTER_CAT_ARCADE:    return r.category == (uint8_t)MEM_CAT_ARCADE;
    case FILTER_CAT_MILESTONE: return r.category == (uint8_t)MEM_CAT_MILESTONE;
    default:                   return true;
  }
}

// Retrieve filtered indices (newest-first if newestFirst=true, else chronological oldest-first)
inline uint8_t queryMemoryIndices(const TimelineBlob& b, MemoryFilter filter,
                                  uint8_t* outIdx, uint8_t maxOut,
                                  bool newestFirst = true) {
  uint8_t cnt = (b.count <= TIMELINE_CAPACITY) ? b.count : TIMELINE_CAPACITY;
  uint8_t matched = 0;
  if (newestFirst) {
    for (int16_t i = (int16_t)cnt - 1; i >= 0 && matched < maxOut; i--) {
      if (matchesFilter(b.records[i], filter)) outIdx[matched++] = (uint8_t)i;
    }
  } else {
    for (uint8_t i = 0; i < cnt && matched < maxOut; i++) {
      if (matchesFilter(b.records[i], filter)) outIdx[matched++] = i;
    }
  }
  return matched;
}

inline uint8_t countPermanentMemories(const TimelineBlob& b) {
  uint8_t cnt = (b.count <= TIMELINE_CAPACITY) ? b.count : TIMELINE_CAPACITY;
  uint8_t p = 0;
  for (uint8_t i = 0; i < cnt; i++) {
    if ((b.records[i].flags & MFLAG_PERMANENT) != 0) p++;
  }
  return p;
}

// Validate & safely recover V1 blob (corrupted/truncated blobs reset cleanly!)
inline bool validateAndRecoverTimelineBlob(TimelineBlob& b) {
  if (b.magic == TIMELINE_MAGIC_V1 &&
      b.version == TIMELINE_VERSION &&
      b.count <= TIMELINE_CAPACITY &&
      b.checksum == computeTimelineChecksum(b)) {
    // Verify monotonic sequence & valid enums
    uint32_t prevSeq = 0;
    bool seqOk = true;
    for (uint8_t i = 0; i < b.count; i++) {
      if (b.records[i].eventId == EVT_NONE || b.records[i].seq <= prevSeq ||
          b.records[i].category >= MEM_CAT_COUNT || b.records[i].rarity >= MEM_RAR_COUNT) {
        seqOk = false;
        break;
      }
      prevSeq = b.records[i].seq;
    }
    if (seqOk && prevSeq <= b.nextSeq) return true;
  }

  // Safe recovery to clean empty v1 state
  b = TimelineBlob{};
  b.magic    = TIMELINE_MAGIC_V1;
  b.version  = TIMELINE_VERSION;
  b.checksum = computeTimelineChecksum(b);
  return false;
}

// Lossless V0 -> V1 schema migration: preserves all valid V0 records, sequence,
// permanentMask, and auto-backfills linked Digital Postcards from migrated events!
inline bool migrateTimelineV0ToV1(const TimelineBlobV0& v0, TimelineBlob& outV1) {
  if (v0.magic != TIMELINE_MAGIC_V0 || v0.version != 0 ||
      v0.count > 16 || v0.checksum != computeTimelineV0Checksum(v0)) {
    outV1 = TimelineBlob{};
    outV1.checksum = computeTimelineChecksum(outV1);
    return false;
  }

  outV1 = TimelineBlob{};
  outV1.magic         = TIMELINE_MAGIC_V1;
  outV1.version       = TIMELINE_VERSION;
  outV1.count         = v0.count;
  outV1.nextSeq       = v0.nextSeq;
  outV1.evictedCount  = v0.evictedCount;
  outV1.permanentMask = v0.permanentMask;

  for (uint8_t i = 0; i < v0.count; i++) {
    outV1.records[i] = v0.records[i];
    const MemoryCatalogEntry* cat = findCatalogEntry(v0.records[i].eventId);
    if (cat && cat->postcardId < POSTCARD_COUNT) {
      unlockPostcardInBlob(outV1, (PostcardId)cat->postcardId,
                           v0.records[i].dayKey, v0.records[i].seq);
    }
  }
  outV1.checksum = computeTimelineChecksum(outV1);
  return true;
}

} // namespace TimelineMod
