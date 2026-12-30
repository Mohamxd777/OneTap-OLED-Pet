#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

// ============================================================================
// dimensions/DimensionTypes.h
// DeskBuddy Evolution Phase 16 — Secret Dimensions.
//
// Pure C++17 portable types, deterministic multi-system unlock rules,
// discovery/interaction/completion state engine, FNV-1a checksum, and
// lossless DimensionBlobV0 -> DimensionBlob v1 migration & recovery.
//
// Zero Arduino/OLED dependencies so both ESP32-C3 firmware and host C++17 CI
// unit tests execute identical unlock & persistence logic!
// ============================================================================

namespace DimensionMod {

static constexpr uint32_t DIM_MAGIC_V0       = 0x44494D30UL; // 'DIM0' (legacy migration compat)
static constexpr uint32_t DIM_MAGIC_V1       = 0x44494D31UL; // 'DIM1'
static constexpr uint8_t  DIM_VERSION        = 1;
static constexpr uint8_t  DIM_COUNT          = 4;
static constexpr uint8_t  DIM_POINTS_PER_DIM = 3; // 3 unique discovery points per dimension
static constexpr uint8_t  DIM_ALL_POINTS_MASK= 0x07U; // bits 0..2

enum DimensionId : uint8_t {
  DIM_ASTRAL_VAULT = 0, // Astral Clockwork  (Host: Starlight Peak)
  DIM_CRYSTAL_ECHO = 1, // Glacier Mirror    (Host: Penguin Glacier)
  DIM_NEON_NULL    = 2, // Nullspace Arcade  (Host: Neon DJ Plaza)
  DIM_DREAM_GARDEN = 3  // Whisper Sanctum   (Host: Whisper Woods)
};

enum DimensionAtmosphere : uint8_t {
  DATM_CLOCKWORK = 0, // Rotating concentric gears & pendulum ticks
  DATM_MIRROR    = 1, // Symmetric crystal prism shards & vertical reflection
  DATM_NULLSPACE = 2, // Glitch scanlines & wireframe perspective grid
  DATM_SANCTUM   = 3  // Twin moons, drifting spores & harmonic ripples
};

struct DimensionDef {
  DimensionId         id;
  const char*         code;           // Compact unique code ("DIM-AST", etc.)
  const char*         name;           // Display name once discovered
  uint8_t             hostWorldArea;  // Linked Living World area (0..4)
  DimensionAtmosphere atmosphere;
  const char*         subtleClue;     // Cryptic pre-unlock hint (never spoils full rule)
  const char*         unlockSummary;  // Revealed only after discovery / Phase 23 docs
  const char*         points[DIM_POINTS_PER_DIM];
  const char*         specialAction;  // Special dimension interaction label
  const char*         discoveryEvent; // Memorable event title on full resonance
  const char*         collectible;    // Unique permanent souvenir/relic reward
  uint16_t            discoverXp;     // Exact-once discovery XP
  uint16_t            completeXp;     // Exact-once completion XP
};

static constexpr DimensionDef DIMENSION_DEFS[DIM_COUNT] = {
  {
    DIM_ASTRAL_VAULT, "DIM-AST", "Astral Clockwork", 4, DATM_CLOCKWORK,
    "Gears hum above the peak...",
    "Explorer Path + Resonance R1+ + 3 World Secrets",
    { "Chrono Pendulum", "Star Escapement", "Zero-Tick Core" },
    "Sync Pendulum", "Temporal Harmony", "Chrono Gear",
    55, 90
  },
  {
    DIM_CRYSTAL_ECHO, "DIM-ICE", "Glacier Mirror", 1, DATM_MIRROR,
    "Ice reflects another sky...",
    "Winter Friend Silver+ + Rare World Evt + Glacier Secret",
    { "Prism Arch", "Frozen Echo Well", "Aurora Lens" },
    "Refract Beam", "Twin Aurora Flash", "Mirror Shard",
    50, 85
  },
  {
    DIM_NEON_NULL, "DIM-NUL", "Nullspace Arcade", 3, DATM_NULLSPACE,
    "Static flickers past neon...",
    "(Champion or 3Boss+Vault) + BossSlayer Slv+ + 1 Cup",
    { "Wireframe Gate", "Scanline Obelisk", "8-Bit Singularity" },
    "Stabilize Glitch", "Signal Singularity", "Null Cartridge",
    60, 100
  },
  {
    DIM_DREAM_GARDEN, "DIM-DRM", "Whisper Sanctum", 2, DATM_SANCTUM,
    "Lanterns echo two moons...",
    "Resonance R2+ + Story Ch.5 + (Dreamer/Guard or Spotter Slv)",
    { "Moonlit Pond", "Resonance Tree", "Lantern Shrine" },
    "Chime the Bell", "Sanctum Awakening", "Dream Lantern",
    65, 110
  }
};

// Aggregated read-only snapshot from existing DeskBuddy systems (zero duplication!)
struct DimensionUnlockInputs {
  uint8_t  evoPath              = 0; // EvolutionMod::EvolutionPath (0..4)
  uint8_t  ascRank              = 0; // EvolutionMod::AscensionRank (0..5)
  uint8_t  bondLevel            = 0; // LegacyMod::BondLevel (0..4)
  uint8_t  resonanceRank        = 0; // LegacyMod::ResonanceRank (0..5)
  bool     storyCh5Done         = false;
  uint8_t  worldSecretMask      = 0; // WorldMod discoveryMask (bits 0..4)
  uint8_t  worldSecretCount     = 0; // count of discovered world secrets (0..5)
  uint8_t  rareWorldEventsFound = 0; // count of Rare/Epic/Legendary world events discovered
  uint8_t  bossesCleared        = 0; // 0..3
  uint16_t cupsCompleted        = 0;
  bool     secretVaultUnlocked  = false;
  uint8_t  winterAchTier        = 0; // ACH_WINTER_FRIEND tier (0..4)
  uint8_t  bossAchTier          = 0; // ACH_BOSS_SLAYER tier (0..4)
  uint8_t  secretSpotterTier    = 0; // ACH_SECRET_SPOTTER tier (0..4)
};

// Legacy V0 blob layout for verified lossless migration safety
struct DimensionBlobV0 {
  uint32_t magic;
  uint8_t  version;
  uint8_t  discoveredMask;
  uint8_t  completedMask;
  uint8_t  rewardClaimMask;
  uint8_t  pointMask[DIM_COUNT];
  uint32_t checksum;
};

// Versioned V1 persisted NVS blob stored atomically in isolated namespace "dim_v1"
struct DimensionBlob {
  uint32_t magic              = DIM_MAGIC_V1;
  uint8_t  version            = DIM_VERSION;
  uint8_t  discoveredMask     = 0; // Permanently unlocked & discovered dimensions (bits 0..3)
  uint8_t  completedMask      = 0; // Permanently completed dimensions (bits 0..3)
  uint8_t  specialDoneMask    = 0; // Special interaction completed per dimension (bits 0..3)
  uint8_t  discoverRewardMask = 0; // Exact-once discovery XP claim guard (bits 0..3)
  uint8_t  completeRewardMask = 0; // Exact-once completion XP claim guard (bits 0..3)
  uint8_t  collectibleMask    = 0; // Permanent unique collectibles earned (bits 0..3)
  uint8_t  reserved           = 0;
  uint8_t  pointMask[DIM_COUNT]    = {0, 0, 0, 0}; // Bits 0..2 per dimension (3 discovery points)
  uint16_t visitCount[DIM_COUNT]   = {0, 0, 0, 0};
  uint32_t discoverDay[DIM_COUNT]  = {0, 0, 0, 0}; // YYYYMMDD
  uint32_t completeDay[DIM_COUNT]  = {0, 0, 0, 0}; // YYYYMMDD
  uint32_t checksum           = 0;
};

struct DimensionSnapshot {
  uint8_t  eligibleMask    = 0;
  uint8_t  discoveredMask  = 0;
  uint8_t  completedMask   = 0;
  uint8_t  collectibleMask = 0;
  uint8_t  discoveredCount = 0;
  uint8_t  completedCount  = 0;
  uint8_t  totalPoints     = 0; // 0..12
  bool     dirty           = false;
  uint32_t nvsWriteCount   = 0;
};

// ============================================================================
// Helpers & Deterministic Multi-System Unlock Rules
// ============================================================================

inline bool isValidDimensionId(int32_t id) {
  return id >= 0 && id < (int32_t)DIM_COUNT;
}

inline uint8_t popcount8Dim(uint8_t m) {
  uint8_t c = 0;
  while (m) { c += (uint8_t)(m & 1U); m >>= 1; }
  return c;
}

inline const char* dimensionName(DimensionId id) {
  return ((uint8_t)id < DIM_COUNT) ? DIMENSION_DEFS[(uint8_t)id].name : "Unknown";
}

inline const char* atmosphereName(DimensionAtmosphere a) {
  switch (a) {
    case DATM_CLOCKWORK: return "Clockwork";
    case DATM_MIRROR:    return "Mirror Ice";
    case DATM_NULLSPACE: return "Nullspace";
    case DATM_SANCTUM:   return "Sanctum";
    default:             return "Anomaly";
  }
}

inline uint32_t fnv1aDimBytes(const uint8_t* bytes, size_t len) {
  uint32_t h = 2166136261UL;
  for (size_t i = 0; i < len; i++) {
    h ^= bytes[i];
    h *= 16777619UL;
  }
  return h;
}

inline uint32_t computeDimensionChecksum(const DimensionBlob& b) {
  return fnv1aDimBytes(reinterpret_cast<const uint8_t*>(&b), offsetof(DimensionBlob, checksum));
}

inline uint32_t computeDimensionV0Checksum(const DimensionBlobV0& b) {
  return fnv1aDimBytes(reinterpret_cast<const uint8_t*>(&b), offsetof(DimensionBlobV0, checksum));
}

// Deterministic, multi-system unlock evaluator (zero XP-only unlocks!).
// Note: Once permanently discovered (discoveredMask bit set), access persists even
// if the user later switches Evolution Path!
inline bool meetsUnlockCondition(DimensionId id, const DimensionUnlockInputs& in) {
  switch (id) {
    case DIM_ASTRAL_VAULT:
      // Explorer Path (2) + Bond Resonance R1+ + 3+ Living World Secrets
      return (in.evoPath == 2U) &&
             (in.resonanceRank >= 1U) &&
             (in.worldSecretCount >= 3U);

    case DIM_CRYSTAL_ECHO:
      // Winter Friend Silver+ (tier >= 2) + 1+ Rare World Event + Glacier Secret (bit 1)
      return (in.winterAchTier >= 2U) &&
             (in.rareWorldEventsFound >= 1U) &&
             ((in.worldSecretMask & (1U << 1)) != 0);

    case DIM_NEON_NULL: {
      // (Champion Path (3) OR (All 3 Bosses + Secret Dev Vault)) + Boss Slayer Silver+ + 1+ Cup
      bool arenaPath = (in.evoPath == 3U) || (in.bossesCleared >= 3U && in.secretVaultUnlocked);
      return arenaPath && (in.bossAchTier >= 2U) && (in.cupsCompleted >= 1U);
    }

    case DIM_DREAM_GARDEN: {
      // Bond Resonance R2+ + Story Ch.5 + (Dreamer (4) or Guardian (1) Path OR Secret Spotter Silver+)
      bool attune = (in.evoPath == 4U) || (in.evoPath == 1U) || (in.secretSpotterTier >= 2U);
      return (in.resonanceRank >= 2U) && in.storyCh5Done && attune;
    }

    default:
      return false;
  }
}

inline uint8_t computeEligibleMask(const DimensionUnlockInputs& in) {
  uint8_t m = 0;
  for (uint8_t i = 0; i < DIM_COUNT; i++) {
    if (meetsUnlockCondition((DimensionId)i, in)) m |= (uint8_t)(1U << i);
  }
  return m;
}

inline bool isDimensionAccessible(const DimensionBlob& b, DimensionId id, const DimensionUnlockInputs& in) {
  if (!isValidDimensionId((int32_t)id)) return false;
  uint8_t bit = (uint8_t)(1U << (uint8_t)id);
  if ((b.discoveredMask & bit) != 0) return true; // Permanently discovered -> stays unlocked!
  return meetsUnlockCondition(id, in);
}

// Progress proximity (0..3) used strictly to display subtle environmental anomaly hints
// in Living World host areas before discovery — never reveals exact unlock formulas!
inline uint8_t clueProximityForArea(uint8_t worldAreaIdx, const DimensionBlob& b, const DimensionUnlockInputs& in) {
  for (uint8_t i = 0; i < DIM_COUNT; i++) {
    if (DIMENSION_DEFS[i].hostWorldArea != worldAreaIdx) continue;
    uint8_t bit = (uint8_t)(1U << i);
    if ((b.discoveredMask & bit) != 0) return 3; // Rift already discovered
    if (meetsUnlockCondition((DimensionId)i, in)) return 2; // Rift shimmering & ready to discover!
    // Partial progress -> faint anomaly flicker (1)
    if (i == DIM_ASTRAL_VAULT && (in.worldSecretCount >= 2 || in.evoPath == 2)) return 1;
    if (i == DIM_CRYSTAL_ECHO && ((in.worldSecretMask & (1U << 1)) != 0 || in.winterAchTier >= 1)) return 1;
    if (i == DIM_NEON_NULL    && (in.bossesCleared >= 1 || in.cupsCompleted >= 1)) return 1;
    if (i == DIM_DREAM_GARDEN && (in.storyCh5Done || in.resonanceRank >= 1)) return 1;
  }
  return 0;
}

// ============================================================================
// Pure State Mutations (Exact-Once Discovery, Points, Special & Completion)
// ============================================================================

inline bool discoverDimensionInBlob(DimensionBlob& b, DimensionId id,
                                    const DimensionUnlockInputs& in, uint32_t dayKey,
                                    uint16_t* xpOut = nullptr, bool* firstDiscoverOut = nullptr) {
  if (xpOut) *xpOut = 0;
  if (firstDiscoverOut) *firstDiscoverOut = false;
  if (!isValidDimensionId((int32_t)id)) return false;
  if (!isDimensionAccessible(b, id, in)) return false;

  uint8_t idx = (uint8_t)id;
  uint8_t bit = (uint8_t)(1U << idx);
  if (b.visitCount[idx] < 65000U) b.visitCount[idx]++;

  bool newlyDiscovered = ((b.discoveredMask & bit) == 0);
  if (newlyDiscovered) {
    b.discoveredMask |= bit;
    if (dayKey > 0 && b.discoverDay[idx] == 0) b.discoverDay[idx] = dayKey;
    if (firstDiscoverOut) *firstDiscoverOut = true;
  }
  if ((b.discoverRewardMask & bit) == 0) {
    b.discoverRewardMask |= bit; // Exact-once claim BEFORE XP award!
    if (xpOut) *xpOut = DIMENSION_DEFS[idx].discoverXp;
  }

  b.checksum = computeDimensionChecksum(b);
  return true;
}

inline bool inspectPointInBlob(DimensionBlob& b, DimensionId id, uint8_t pointIdx,
                               uint32_t dayKey, uint16_t* completeXpOut = nullptr,
                               bool* newlyCompletedOut = nullptr) {
  if (completeXpOut) *completeXpOut = 0;
  if (newlyCompletedOut) *newlyCompletedOut = false;
  if (!isValidDimensionId((int32_t)id) || pointIdx >= DIM_POINTS_PER_DIM) return false;

  uint8_t idx = (uint8_t)id;
  uint8_t dimBit = (uint8_t)(1U << idx);
  if ((b.discoveredMask & dimBit) == 0) return false; // Must be discovered first!

  uint8_t ptBit = (uint8_t)(1U << pointIdx);
  bool changed = ((b.pointMask[idx] & ptBit) == 0);
  b.pointMask[idx] |= ptBit;

  // Check if all 3 discovery points + special interaction are now complete
  if ((b.pointMask[idx] & DIM_ALL_POINTS_MASK) == DIM_ALL_POINTS_MASK &&
      (b.specialDoneMask & dimBit) != 0) {
    if ((b.completedMask & dimBit) == 0) {
      b.completedMask |= dimBit;
      b.collectibleMask |= dimBit;
      if (dayKey > 0 && b.completeDay[idx] == 0) b.completeDay[idx] = dayKey;
      if (newlyCompletedOut) *newlyCompletedOut = true;
      changed = true;
    }
    if ((b.completeRewardMask & dimBit) == 0) {
      b.completeRewardMask |= dimBit; // Exact-once guard!
      if (completeXpOut) *completeXpOut = DIMENSION_DEFS[idx].completeXp;
      changed = true;
    }
  }

  if (changed) b.checksum = computeDimensionChecksum(b);
  return changed;
}

inline bool performSpecialInteractionInBlob(DimensionBlob& b, DimensionId id,
                                            uint32_t dayKey, uint16_t* completeXpOut = nullptr,
                                            bool* newlyCompletedOut = nullptr) {
  if (completeXpOut) *completeXpOut = 0;
  if (newlyCompletedOut) *newlyCompletedOut = false;
  if (!isValidDimensionId((int32_t)id)) return false;

  uint8_t idx = (uint8_t)id;
  uint8_t dimBit = (uint8_t)(1U << idx);
  if ((b.discoveredMask & dimBit) == 0) return false;

  bool changed = ((b.specialDoneMask & dimBit) == 0);
  b.specialDoneMask |= dimBit;

  if ((b.pointMask[idx] & DIM_ALL_POINTS_MASK) == DIM_ALL_POINTS_MASK &&
      (b.specialDoneMask & dimBit) != 0) {
    if ((b.completedMask & dimBit) == 0) {
      b.completedMask |= dimBit;
      b.collectibleMask |= dimBit;
      if (dayKey > 0 && b.completeDay[idx] == 0) b.completeDay[idx] = dayKey;
      if (newlyCompletedOut) *newlyCompletedOut = true;
      changed = true;
    }
    if ((b.completeRewardMask & dimBit) == 0) {
      b.completeRewardMask |= dimBit; // Exact-once guard!
      if (completeXpOut) *completeXpOut = DIMENSION_DEFS[idx].completeXp;
      changed = true;
    }
  }

  if (changed) b.checksum = computeDimensionChecksum(b);
  return changed;
}

// ============================================================================
// Validation, Safe Recovery & Lossless V0 -> V1 Migration
// ============================================================================

inline bool validateAndRecoverDimensionBlob(DimensionBlob& b) {
  const uint8_t validMask = (uint8_t)((1U << DIM_COUNT) - 1U); // 0x0F
  if (b.magic == DIM_MAGIC_V1 &&
      b.version == DIM_VERSION &&
      (b.discoveredMask & ~validMask) == 0 &&
      (b.completedMask & ~b.discoveredMask) == 0 &&
      (b.collectibleMask & ~validMask) == 0 &&
      b.checksum == computeDimensionChecksum(b)) {
    bool ptsOk = true;
    for (uint8_t i = 0; i < DIM_COUNT; i++) {
      if ((b.pointMask[i] & ~DIM_ALL_POINTS_MASK) != 0) ptsOk = false;
    }
    if (ptsOk) return true;
  }

  // Safe recovery to clean empty v1 state
  b = DimensionBlob{};
  b.magic    = DIM_MAGIC_V1;
  b.version  = DIM_VERSION;
  b.checksum = computeDimensionChecksum(b);
  return false;
}

inline bool migrateDimensionV0ToV1(const DimensionBlobV0& v0, DimensionBlob& outV1) {
  const uint8_t validMask = (uint8_t)((1U << DIM_COUNT) - 1U);
  if (v0.magic != DIM_MAGIC_V0 || v0.version != 0 ||
      (v0.discoveredMask & ~validMask) != 0 ||
      (v0.completedMask & ~v0.discoveredMask) != 0 ||
      v0.checksum != computeDimensionV0Checksum(v0)) {
    outV1 = DimensionBlob{};
    outV1.checksum = computeDimensionChecksum(outV1);
    return false;
  }

  outV1 = DimensionBlob{};
  outV1.magic              = DIM_MAGIC_V1;
  outV1.version            = DIM_VERSION;
  outV1.discoveredMask     = v0.discoveredMask;
  outV1.completedMask      = v0.completedMask;
  outV1.specialDoneMask    = v0.completedMask;
  outV1.discoverRewardMask = v0.rewardClaimMask & v0.discoveredMask;
  outV1.completeRewardMask = v0.rewardClaimMask & v0.completedMask;
  outV1.collectibleMask    = v0.completedMask;
  for (uint8_t i = 0; i < DIM_COUNT; i++) {
    outV1.pointMask[i]  = v0.pointMask[i] & DIM_ALL_POINTS_MASK;
    outV1.visitCount[i] = ((v0.discoveredMask & (1U << i)) != 0) ? 1U : 0U;
  }
  outV1.checksum = computeDimensionChecksum(outV1);
  return true;
}

} // namespace DimensionMod
