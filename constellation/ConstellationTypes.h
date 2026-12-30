#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

// ============================================================================
// constellation/ConstellationTypes.h
// DeskBuddy Evolution Phase 19 — Interconnected Milestone Constellation System.
//
// Pure C++17 portable DAG model, cycle validator, cross-system unlock engine,
// mutually exclusive build choice pairs, controlled reset rules, FNV-1a
// checksum, and lossless ConstellationBlobV0 -> ConstellationBlob v1 migration.
//
// Distinct from Achievements, Evolution tree, Bond, or XP skill trees:
//   - 12 interconnected milestone stars across 6 authentic categories.
//   - Multi-system cross-domain unlock conditions (never XP-purchase nodes!).
//   - 2 reversible active build-choice pairs (Action Focus & Spirit Focus)
//     with cooldown & zero reward exploitation; unlocked stars stay permanent.
//   - Expressive Home starlight/reaction/idle rewards (zero game cheats!).
// ============================================================================

namespace ConstellationMod {

static constexpr uint32_t CONST_MAGIC_V0     = 0x43535430UL; // 'CST0'
static constexpr uint32_t CONST_MAGIC_V1     = 0x43535431UL; // 'CST1'
static constexpr uint8_t  CONST_VERSION      = 1;
static constexpr uint8_t  CONST_NODE_COUNT   = 12;
static constexpr uint8_t  CONST_NONE         = 0xFF;
static constexpr uint32_t RESET_COOLDOWN_MS  = 60000UL;      // 60s anti-spam cooldown on build reset

enum ConstellationCategory : uint8_t {
  CCAT_ARCADE      = 0, // Bosses, Cups, Arcade Contracts
  CCAT_EXPLORATION = 1, // Living World, World Events, Secret Dimensions
  CCAT_BOND        = 2, // Bond, Bond Resonance, Story Chapters
  CCAT_EVOLUTION   = 3, // Evolution Stages, Ascension, Alternate Forms
  CCAT_LEGACY      = 4, // Achievements, Museum, Memory Timeline, Postcards
  CCAT_SPECIAL     = 5, // Cross-System Secret Convergences
  CCAT_COUNT       = 6
};

enum ConstellationNodeId : uint8_t {
  STAR_FIRST_SPARK      = 0,  // Root origin star
  STAR_ARENA_VANGUARD   = 1,  // Arcade: Boss + Contract
  STAR_HORIZON_WALKER   = 2,  // Exploration: World Secrets + Events
  STAR_HEARTLIGHT       = 3,  // Bond: Trusted Bond + Story Ch.3+
  STAR_CHRONICLE_KEEPER = 4,  // Legacy: 10+ Ach + 3+ Postcards
  STAR_TACTICIAN        = 5,  // Choice Pair 0A (Arcade): 3 Boss + Cup + Master Contract
  STAR_RIFT_VOYAGER     = 6,  // Choice Pair 0B (Exploration): 5 Secrets + 1 Dim Comp + 1 Alt Form
  STAR_HARMONIC_SOUL    = 7,  // Choice Pair 1A (Bond): Resonance R2+ + 12+ Museum
  STAR_ASCENDANT_CORE   = 8,  // Choice Pair 1B (Evolution): Ascension R2+ + 2+ Platinum
  STAR_SECRET_CONVERGE  = 9,  // Special: Secret Vault + 1 Dim + 1 Contract
  STAR_LIVING_CREST     = 10, // Legacy: 5+ Postcards + Story Ch.5 + 15+ Museum
  STAR_APEX_POLARIS     = 11  // Keystone Special: Asc R3+ + Res R3+ + 2 Dims + 2 Contracts
};

enum ConstellationRewardKind : uint8_t {
  CREW_STARLIGHT_GLINT = 0, // Subtle OLED Home starlight twinkle
  CREW_REACTION_CAP    = 1, // Expressive personality caption variation
  CREW_IDLE_CADENCE    = 2, // Calmer / livelier Home idle rhythm nuance
  CREW_CORNER_CREST    = 3, // Miniature 3-star corner constellation crest on Home
  CREW_POLARIS_AURA    = 4  // Signature Polaris keystone starlight ring
};

struct ConstellationNodeDef {
  ConstellationNodeId     id;
  const char*             code;
  const char*             name;
  ConstellationCategory   category;
  uint8_t                 prereqA;       // Required prereq node ID or CONST_NONE
  uint8_t                 prereqB;       // Second prereq node ID or CONST_NONE
  bool                    prereqOrMode;  // false = A AND B; true = A AND (B or B+1) for flexible bridge
  uint8_t                 choiceGroup;   // 0=permanent passive, 1=Action Pair (5 vs 6), 2=Spirit Pair (7 vs 8)
  ConstellationRewardKind rewardKind;
  uint16_t                milestoneXp;   // Balanced one-time milestone XP (0..75, never re-claimable!)
  uint8_t                 sx, sy;        // 128x64 OLED star-map coordinate (x: 8..120, y: 14..38)
  const char*             desc;
  const char*             rewardLabel;
  const char*             caption;       // Expressive Home reaction caption when active
};

static constexpr ConstellationNodeDef CONSTELLATION_NODES[CONST_NODE_COUNT] = {
  { STAR_FIRST_SPARK,      "CST-01", "First Spark",       CCAT_EVOLUTION,   CONST_NONE,          CONST_NONE,          false, 0, CREW_STARLIGHT_GLINT, 25,  14, 26,
    "Buddy Bot or 3+ Ach",        "Origin Starlight",   "First star lit!"    },
  { STAR_ARENA_VANGUARD,   "CST-02", "Arena Vanguard",    CCAT_ARCADE,      STAR_FIRST_SPARK,    CONST_NONE,          false, 0, CREW_REACTION_CAP,    30,  34, 15,
    "1+ Boss & 1+ Contract",      "Victory Salute",     "Vanguard ready!"    },
  { STAR_HORIZON_WALKER,   "CST-03", "Horizon Walker",    CCAT_EXPLORATION, STAR_FIRST_SPARK,    CONST_NONE,          false, 0, CREW_IDLE_CADENCE,    30,  34, 23,
    "3+ Secrets & 2+ World Evt",  "Compass Blink",      "Horizons call!"     },
  { STAR_HEARTLIGHT,       "CST-04", "Heartlight Anchor", CCAT_BOND,        STAR_FIRST_SPARK,    CONST_NONE,          false, 0, CREW_STARLIGHT_GLINT, 30,  34, 31,
    "Trusted Bond & 3+ Stories",  "Warm Pulse Aura",    "Heartlight warm"    },
  { STAR_CHRONICLE_KEEPER, "CST-05", "Chronicle Keeper",  CCAT_LEGACY,      STAR_FIRST_SPARK,    CONST_NONE,          false, 0, CREW_REACTION_CAP,    30,  34, 38,
    "10+ Ach & 3+ Postcards",     "Memory Chime",       "Memories glow!"     },

  // Reversible Choice Pair 1 (Action Focus): Star 5 vs Star 6
  { STAR_TACTICIAN,        "CST-06", "Tactician's Star",  CCAT_ARCADE,      STAR_ARENA_VANGUARD, CONST_NONE,          false, 1, CREW_REACTION_CAP,    45,  58, 14,
    "3 Boss + Cup + Master Cnt",  "Tactician Gleam",    "Calculated!"        },
  { STAR_RIFT_VOYAGER,     "CST-07", "Rift Voyager",      CCAT_EXPLORATION, STAR_HORIZON_WALKER, CONST_NONE,          false, 1, CREW_STARLIGHT_GLINT, 45,  58, 22,
    "5 Sec + 1 DimComp + AltFrm", "Rift Shimmer Halo",  "Rift aligned!"      },

  // Reversible Choice Pair 2 (Spirit Focus): Star 7 vs Star 8
  { STAR_HARMONIC_SOUL,    "CST-08", "Harmonic Soul",     CCAT_BOND,        STAR_HEARTLIGHT,     CONST_NONE,          false, 2, CREW_IDLE_CADENCE,    45,  58, 30,
    "Resonance R2+ & 12 Museum",  "Harmonic Lullaby",   "In harmony"         },
  { STAR_ASCENDANT_CORE,   "CST-09", "Ascendant Core",    CCAT_EVOLUTION,   STAR_HEARTLIGHT,     STAR_CHRONICLE_KEEPER,false,2, CREW_STARLIGHT_GLINT, 45,  58, 38,
    "Ascension R2+ & 2+ Plat",    "Ascendant Orbit",    "Limitless!"         },

  // Cross-System Convergences
  { STAR_SECRET_CONVERGE,  "CST-10", "Secret Converge",   CCAT_SPECIAL,     STAR_ARENA_VANGUARD, STAR_HORIZON_WALKER, false, 0, CREW_REACTION_CAP,    55,  86, 18,
    "Dev Vault + 1 Dim + 1 Cnt",  "Anomaly Wink",       "Secrets align!"     },
  { STAR_LIVING_CREST,     "CST-11", "Living Crest",      CCAT_LEGACY,      STAR_CHRONICLE_KEEPER,STAR_HARMONIC_SOUL, true,  0, CREW_CORNER_CREST,    55,  86, 34,
    "5 Cards + Ch.5 + 15 Museum", "3-Star Corner Crest","Legacy shines!"     },

  // Grand Keystone
  { STAR_APEX_POLARIS,     "CST-12", "Apex Polaris",      CCAT_SPECIAL,     STAR_SECRET_CONVERGE,STAR_LIVING_CREST,   false, 0, CREW_POLARIS_AURA,    75, 114, 26,
    "Asc R3 + Res R3 + 2Dim+2Cnt","Polaris Ring Aura",  "Polaris shines!"    }
};

// Read-only cross-system progression snapshot (ZERO duplicated progression math!)
struct ConstellationInputs {
  uint8_t  evoStage          = 0; // 0=Baby, 1=Buddy, 2=Elite
  uint8_t  ascRank           = 0; // 0..5
  uint8_t  bondLevel         = 0; // 0..4
  uint8_t  resonanceRank     = 0; // 0..5
  uint8_t  storiesUnlocked   = 0; // 0..5
  bool     storyCh5Done      = false;
  uint8_t  exhibitsUnlocked  = 0; // 0..18
  uint8_t  achCount          = 0; // 0..14
  uint8_t  platinumCount     = 0; // 0..14
  uint8_t  bossesCleared     = 0; // 0..3
  uint16_t cupsCompleted     = 0;
  bool     secretVaultOpen   = false;
  uint8_t  worldSecrets      = 0; // 0..5
  uint8_t  worldEventsFound  = 0; // 0..15
  uint8_t  dimsDiscovered    = 0; // 0..4
  uint8_t  dimsCompleted     = 0; // 0..4
  uint8_t  altFormsUnlocked  = 0; // Count of unlocked forms excluding Standard (0..5)
  uint8_t  postcardsUnlocked = 0; // 0..12
  uint32_t contractsDone     = 0;
  uint8_t  masterContracts   = 0;
};

// Legacy V0 blob layout for verified lossless migration safety
struct ConstellationBlobV0 {
  uint32_t magic;
  uint8_t  version;
  uint8_t  choiceAction;
  uint8_t  choiceSpirit;
  uint8_t  reserved;
  uint16_t unlockedMask;
  uint16_t rewardClaimMask;
  uint32_t checksum;
};

// Versioned V1 persisted blob stored atomically in isolated namespace "cst_v1"
struct ConstellationBlob {
  uint32_t magic           = CONST_MAGIC_V1;
  uint8_t  version         = CONST_VERSION;
  uint8_t  choiceAction    = 0; // 0=None, 1=Star 5 (Tactician), 2=Star 6 (Rift Voyager)
  uint8_t  choiceSpirit    = 0; // 0=None, 1=Star 7 (Harmonic), 2=Star 8 (Ascendant)
  uint8_t  reserved0       = 0;
  uint16_t unlockedMask    = 0; // Permanent unlocked stars (bits 0..11)
  uint16_t rewardClaimMask = 0; // Exact-once permanent XP claim guard (NEVER reset!)
  uint16_t resetCount      = 0; // Total build resets performed
  uint16_t reserved1       = 0;
  uint32_t unlockDay[CONST_NODE_COUNT] = {}; // YYYYMMDD per star
  uint32_t checksum        = 0;
};

struct ConstellationSnapshot {
  uint16_t unlockedMask   = 0;
  uint16_t eligibleMask   = 0;
  uint8_t  unlockedCount  = 0;
  uint8_t  choiceAction   = 0;
  uint8_t  choiceSpirit   = 0;
  uint16_t resetCount     = 0;
  bool     polarisActive  = false;
  bool     dirty          = false;
  uint32_t nvsWriteCount  = 0;
};

// ============================================================================
// Labels, DAG Cycle Detector & Strict Prerequisite / Unlock Evaluation
// ============================================================================

inline bool isValidNodeId(int32_t id) {
  return id >= 0 && id < (int32_t)CONST_NODE_COUNT;
}

inline const char* categoryName(ConstellationCategory c) {
  static const char* const NAMES[CCAT_COUNT] = {
    "Arcade", "Exploration", "Bond", "Evolution", "Legacy", "Special"
  };
  return ((uint8_t)c < CCAT_COUNT) ? NAMES[(uint8_t)c] : "Special";
}

inline const char* nodeName(ConstellationNodeId id) {
  return ((uint8_t)id < CONST_NODE_COUNT) ? CONSTELLATION_NODES[(uint8_t)id].name : "Unknown";
}

inline uint8_t popcount16Cst(uint16_t m) {
  uint8_t c = 0;
  while (m) { c += (uint8_t)(m & 1U); m >>= 1; }
  return c;
}

inline uint32_t fnv1aCstBytes(const uint8_t* bytes, size_t len) {
  uint32_t h = 2166136261UL;
  for (size_t i = 0; i < len; i++) {
    h ^= bytes[i];
    h *= 16777619UL;
  }
  return h;
}

inline uint32_t computeConstellationChecksum(const ConstellationBlob& b) {
  return fnv1aCstBytes(reinterpret_cast<const uint8_t*>(&b), offsetof(ConstellationBlob, checksum));
}

inline uint32_t computeConstellationV0Checksum(const ConstellationBlobV0& b) {
  return fnv1aCstBytes(reinterpret_cast<const uint8_t*>(&b), offsetof(ConstellationBlobV0, checksum));
}

// Generic 3-color DFS cycle detector on any node prerequisite array (catches self-loops & cycles!)
struct EdgePair { uint8_t a; uint8_t b; };

inline bool dfsHasCycle(uint8_t u, const EdgePair* edges, uint8_t n, uint8_t* color) {
  color[u] = 1; // Visiting
  uint8_t nexts[2] = { edges[u].a, edges[u].b };
  for (uint8_t k = 0; k < 2; k++) {
    uint8_t v = nexts[k];
    if (v == CONST_NONE) continue;
    if (v >= n) return true; // Invalid out-of-range edge!
    if (color[v] == 1) return true; // Back-edge cycle detected!
    if (color[v] == 0 && dfsHasCycle(v, edges, n, color)) return true;
  }
  color[u] = 2; // Done
  return false;
}

inline bool graphHasCycle(const EdgePair* edges, uint8_t n) {
  if (n == 0 || n > 16) return true;
  uint8_t color[16] = {};
  for (uint8_t i = 0; i < n; i++) {
    if (color[i] == 0 && dfsHasCycle(i, edges, n, color)) return true;
  }
  return false;
}

// Verify production 12-star Constellation graph is a valid acyclic DAG with bounded coordinates
inline bool validateConstellationGraph() {
  EdgePair edges[CONST_NODE_COUNT];
  for (uint8_t i = 0; i < CONST_NODE_COUNT; i++) {
    const ConstellationNodeDef& d = CONSTELLATION_NODES[i];
    if ((uint8_t)d.id != i) return false;
    if (d.sx < 4 || d.sx > 123 || d.sy < 12 || d.sy > 42) return false;
    if (d.prereqA != CONST_NONE && d.prereqA >= CONST_NODE_COUNT) return false;
    if (d.prereqB != CONST_NONE && d.prereqB >= CONST_NODE_COUNT) return false;
    edges[i] = { d.prereqA, d.prereqB };
  }
  return !graphHasCycle(edges, CONST_NODE_COUNT);
}

inline bool arePrerequisitesMet(uint8_t nodeId, uint16_t unlockedMask) {
  if (nodeId >= CONST_NODE_COUNT) return false;
  const ConstellationNodeDef& d = CONSTELLATION_NODES[nodeId];
  bool aOk = (d.prereqA == CONST_NONE) || ((unlockedMask & (uint16_t)(1U << d.prereqA)) != 0);
  if (!aOk) return false;
  if (d.prereqB == CONST_NONE) return true;
  bool bOk = (unlockedMask & (uint16_t)(1U << d.prereqB)) != 0;
  if (d.prereqOrMode && (d.prereqB + 1U) < CONST_NODE_COUNT) {
    bool bAlt = (unlockedMask & (uint16_t)(1U << (d.prereqB + 1U))) != 0;
    return bOk || bAlt;
  }
  return bOk;
}

// Multi-system milestone requirement evaluator (zero XP-purchase nodes!)
inline bool meetsNodeCriteria(ConstellationNodeId id, const ConstellationInputs& in) {
  switch (id) {
    case STAR_FIRST_SPARK:
      return (in.evoStage >= 1U) || (in.achCount >= 3U);
    case STAR_ARENA_VANGUARD:
      return (in.bossesCleared >= 1U) && (in.contractsDone >= 1UL);
    case STAR_HORIZON_WALKER:
      return (in.worldSecrets >= 3U) && (in.worldEventsFound >= 2U);
    case STAR_HEARTLIGHT:
      return (in.bondLevel >= 2U) && (in.storiesUnlocked >= 3U);
    case STAR_CHRONICLE_KEEPER:
      return (in.achCount >= 10U) && (in.postcardsUnlocked >= 3U);
    case STAR_TACTICIAN:
      return (in.bossesCleared >= 3U) && (in.cupsCompleted >= 1U) && (in.masterContracts >= 1U);
    case STAR_RIFT_VOYAGER:
      return (in.worldSecrets >= 5U) && (in.dimsCompleted >= 1U) && (in.altFormsUnlocked >= 1U);
    case STAR_HARMONIC_SOUL:
      return (in.resonanceRank >= 2U) && (in.exhibitsUnlocked >= 12U);
    case STAR_ASCENDANT_CORE:
      return (in.ascRank >= 2U) && (in.platinumCount >= 2U);
    case STAR_SECRET_CONVERGE:
      return in.secretVaultOpen && (in.dimsDiscovered >= 1U) && (in.contractsDone >= 1UL);
    case STAR_LIVING_CREST:
      return (in.postcardsUnlocked >= 5U) && in.storyCh5Done && (in.exhibitsUnlocked >= 15U);
    case STAR_APEX_POLARIS:
      return (in.ascRank >= 3U) && (in.resonanceRank >= 3U) &&
             (in.dimsDiscovered >= 2U) && (in.contractsDone >= 2UL);
    default:
      return false;
  }
}

struct ConstellationEvalResult {
  uint16_t newlyUnlockedMask = 0;
  uint16_t xpAwarded         = 0;
  bool     firstStarLit      = false;
  bool     polarisLit        = false;
  bool     changed           = false;
};

// Evaluate DAG in topological order (0..11) so chained unlocks resolve deterministically,
// claiming exact-once milestone XP and NEVER duplicating rewards!
inline ConstellationEvalResult evaluateConstellationInBlob(ConstellationBlob& b,
                                                           const ConstellationInputs& in,
                                                           uint32_t dayKey) {
  ConstellationEvalResult res{};
  bool hadAnyBefore = (b.unlockedMask != 0);

  for (uint8_t i = 0; i < CONST_NODE_COUNT; i++) {
    uint16_t bit = (uint16_t)(1U << i);
    if ((b.unlockedMask & bit) != 0) continue; // Already permanently unlocked
    if (!arePrerequisitesMet(i, b.unlockedMask)) continue;
    if (!meetsNodeCriteria((ConstellationNodeId)i, in)) continue;

    b.unlockedMask |= bit;
    res.newlyUnlockedMask |= bit;
    res.changed = true;
    if (dayKey > 0 && b.unlockDay[i] == 0) b.unlockDay[i] = dayKey;
    if (!hadAnyBefore) { res.firstStarLit = true; hadAnyBefore = true; }
    if (i == (uint8_t)STAR_APEX_POLARIS) res.polarisLit = true;

    // Exact-once reward claim guard (persists across any build reset!)
    if ((b.rewardClaimMask & bit) == 0) {
      b.rewardClaimMask |= bit;
      res.xpAwarded += CONSTELLATION_NODES[i].milestoneXp;
    }
  }

  if (res.changed) b.checksum = computeConstellationChecksum(b);
  return res;
}

// Mutually exclusive build branch selection (Pair 0: Star 5 vs 6; Pair 1: Star 7 vs 8)
inline bool selectBranchChoiceInBlob(ConstellationBlob& b, uint8_t pairIdx, uint8_t choiceVal) {
  if (pairIdx > 1 || choiceVal > 2) return false;
  if (choiceVal == 0) {
    if (pairIdx == 0) b.choiceAction = 0;
    else              b.choiceSpirit = 0;
    b.checksum = computeConstellationChecksum(b);
    return true;
  }
  uint8_t targetStar = (pairIdx == 0)
                         ? ((choiceVal == 1) ? (uint8_t)STAR_TACTICIAN : (uint8_t)STAR_RIFT_VOYAGER)
                         : ((choiceVal == 1) ? (uint8_t)STAR_HARMONIC_SOUL : (uint8_t)STAR_ASCENDANT_CORE);
  // Star MUST be unlocked before selecting it as active build choice!
  if ((b.unlockedMask & (uint16_t)(1U << targetStar)) == 0) return false;

  if (pairIdx == 0) b.choiceAction = choiceVal;
  else              b.choiceSpirit = choiceVal;
  b.checksum = computeConstellationChecksum(b);
  return true;
}

// Controlled Reversible Build Reset:
//   - Resets ONLY active build selections (choiceAction & choiceSpirit -> 0)
//   - Preserves unlockedMask, unlockDay[], AND rewardClaimMask 100% permanently!
//   - Enforces cooldown to prevent reset spam; NEVER allows reward re-claiming!
inline bool resetBranchChoicesInBlob(ConstellationBlob& b, uint32_t nowMs,
                                     uint32_t& lastResetMs, bool bypassCooldown = false) {
  if (b.choiceAction == 0 && b.choiceSpirit == 0) return false; // Nothing to reset
  if (!bypassCooldown && lastResetMs != 0 && (uint32_t)(nowMs - lastResetMs) < RESET_COOLDOWN_MS) {
    return false;
  }
  b.choiceAction = 0;
  b.choiceSpirit = 0;
  if (b.resetCount < 65000U) b.resetCount++;
  lastResetMs = nowMs;
  b.checksum  = computeConstellationChecksum(b);
  return true;
}

// Strict validator & corruption recovery (rejects invalid prereqs, impossible choice states, bad CRC!)
inline bool validateAndRecoverConstellationBlob(ConstellationBlob& b) {
  const uint16_t validMask = (uint16_t)((1U << CONST_NODE_COUNT) - 1U);
  bool ok = (b.magic == CONST_MAGIC_V1) &&
            (b.version == CONST_VERSION) &&
            ((b.unlockedMask & ~validMask) == 0) &&
            ((b.rewardClaimMask & ~validMask) == 0) &&
            (b.choiceAction <= 2) && (b.choiceSpirit <= 2) &&
            (b.checksum == computeConstellationChecksum(b));

  if (ok) {
    // Verify every unlocked node has valid prerequisites satisfied!
    for (uint8_t i = 0; i < CONST_NODE_COUNT; i++) {
      if ((b.unlockedMask & (uint16_t)(1U << i)) != 0 && !arePrerequisitesMet(i, b.unlockedMask)) {
        ok = false;
        break;
      }
    }
    // Verify active branch choices refer strictly to unlocked stars!
    if (b.choiceAction == 1 && (b.unlockedMask & (1U << STAR_TACTICIAN)) == 0)     ok = false;
    if (b.choiceAction == 2 && (b.unlockedMask & (1U << STAR_RIFT_VOYAGER)) == 0)  ok = false;
    if (b.choiceSpirit == 1 && (b.unlockedMask & (1U << STAR_HARMONIC_SOUL)) == 0) ok = false;
    if (b.choiceSpirit == 2 && (b.unlockedMask & (1U << STAR_ASCENDANT_CORE)) == 0)ok = false;
  }

  if (ok) return true;

  b = ConstellationBlob{};
  b.checksum = computeConstellationChecksum(b);
  return false;
}

inline bool migrateConstellationV0ToV1(const ConstellationBlobV0& v0, ConstellationBlob& outV1) {
  const uint16_t validMask = (uint16_t)((1U << CONST_NODE_COUNT) - 1U);
  if (v0.magic != CONST_MAGIC_V0 || v0.version != 0 ||
      (v0.unlockedMask & ~validMask) != 0 || v0.choiceAction > 2 || v0.choiceSpirit > 2 ||
      v0.checksum != computeConstellationV0Checksum(v0)) {
    outV1 = ConstellationBlob{};
    outV1.checksum = computeConstellationChecksum(outV1);
    return false;
  }
  outV1 = ConstellationBlob{};
  outV1.unlockedMask    = v0.unlockedMask;
  outV1.rewardClaimMask = v0.rewardClaimMask;
  outV1.choiceAction    = v0.choiceAction;
  outV1.choiceSpirit    = v0.choiceSpirit;
  outV1.checksum        = computeConstellationChecksum(outV1);
  return validateAndRecoverConstellationBlob(outV1);
}

} // namespace ConstellationMod
