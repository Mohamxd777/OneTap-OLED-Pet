#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#ifdef ARDUINO
#include <Arduino.h>
#include <Preferences.h>
#endif

#include "evolution/EvolutionTypes.h"
#include "legacy/LegacyTypes.h"
#include "world/WorldTypes.h"
#include "dimensions/DimensionTypes.h"
#include "timeline/TimelineTypes.h"
#include "contracts/ContractTypes.h"
#include "constellation/ConstellationTypes.h"
#include "customization/CustomizationTypes.h"
#include "customization/FormsTypes.h"
#include "highlights/HighlightTypes.h"
#ifdef ARDUINO
#include "personality/PersonalityTypes.h"
#include "progression/ProgressionTypes.h"
#include "boss/BossTypes.h"
#include "arcade/ArcadeTypes.h"
#include "ghost/GhostTypes.h"
#endif

// ============================================================================
// progression_reset.h
// DeskBuddy Evolution Phase 24 — Safe Confirmed Fresh Progression Reset.
//
// Design Guarantees:
//   - Resets ONLY player-earned progression across 15 progression namespaces
//     + selective progression keys ("cuddles", "hs0".."hs10") in "mini_agent".
//   - NEVER clears entire "mini_agent" namespace; preserves automood, dim,
//     muted, fav_track, w_place, w_tzsec, and desk_v1!
//   - NEVER opens or touches "wifi_cfg", "diag_v1", "rec_v1", "life_cfg",
//     "bak_safe", "bak_stg", or LittleFS creative studio files!
//   - Writes schema-valid, FNV-1a checksummed virgin blobs preserving schema
//     version & migration metadata across every progression namespace.
//   - Deliberate confirmation required (physical GPIO4 1.2s hold OR two-step
//     30s TTL random token via CLI). NEVER triggers on normal boot!
//   - Atomic per-namespace writes -> interruption-safe & idempotently repeatable.
// ============================================================================

namespace ProgressionResetMod {

static constexpr uint32_t CONFIRM_TTL_MS       = 30000UL;
static constexpr uint32_t PHYSICAL_HOLD_MS     = 1200UL;
static constexpr uint8_t  RESET_TARGET_COUNT   = 16; // 15 progression namespaces + mini_agent prog keys
static constexpr uint8_t  GAME_HS_COUNT        = 11;
static constexpr uint8_t  GAME_REACTION_IDX    = 7;
static constexpr int32_t  REACTION_DEFAULT_MS  = 9999;

// Explicit NVS safety classification (used by tests & invariant audits!)
inline bool isPreservedSystemNamespace(const char* ns) {
  if (!ns) return true;
  return strcmp(ns, "wifi_cfg") == 0 ||
         strcmp(ns, "diag_v1")  == 0 ||
         strcmp(ns, "rec_v1")   == 0 ||
         strcmp(ns, "life_cfg") == 0 ||
         strcmp(ns, "bak_safe") == 0 ||
         strcmp(ns, "bak_stg")  == 0;
}

inline bool isPreservedMiniAgentKey(const char* key) {
  if (!key) return true;
  return strcmp(key, "automood")  == 0 ||
         strcmp(key, "dim")       == 0 ||
         strcmp(key, "muted")     == 0 ||
         strcmp(key, "fav_track") == 0 ||
         strcmp(key, "w_place")   == 0 ||
         strcmp(key, "w_tzsec")   == 0 ||
         strcmp(key, "desk_v1")   == 0;
}

inline bool isProgressionMiniAgentKey(const char* key) {
  if (!key) return false;
  if (strcmp(key, "cuddles") == 0) return true;
  if (key[0] == 'h' && key[1] == 's' && key[2] >= '0' && key[2] <= '9') {
    if (key[3] == '\0') return true;
    if (key[2] == '1' && key[3] == '0' && key[4] == '\0') return true;
  }
  return false;
}

// Deliberate two-step confirmation state (zero NVS writes until confirmed!)
struct ResetConfirmation {
  bool     staged      = false;
  uint32_t token       = 0;
  uint32_t stagedAtMs  = 0;

  uint32_t stage(uint32_t nowMs, uint32_t entropy) {
    uint32_t t = 1000UL + ((entropy ^ (nowMs * 2654435761UL)) % 9000UL);
    staged     = true;
    token      = t;
    stagedAtMs = nowMs;
    return token;
  }

  bool isActive(uint32_t nowMs) const {
    if (!staged || token < 1000UL) return false;
    return (uint32_t)(nowMs - stagedAtMs) < CONFIRM_TTL_MS;
  }

  bool validateAndConsume(uint32_t inputToken, uint32_t nowMs) {
    if (!isActive(nowMs)) {
      cancel();
      return false;
    }
    if (inputToken == 0 || inputToken != token) {
      return false;
    }
    cancel();
    return true;
  }

  void cancel() {
    staged     = false;
    token      = 0;
    stagedAtMs = 0;
  }
};

// Schema-valid, checksummed virgin progression blob builders (pure C++17!)
inline LegacyMod::LegacyBlob makeFreshLegacyBlob() {
  LegacyMod::LegacyBlob b{};
  b.version         = 2;
  b.bondLevel       = 0;
  b.bondRewardMask  = 0;
  b.storyMask       = 0; // Fresh player starts with 0 stories unlocked until visiting Cozy Meadow!
  b.storyRewardMask = 0;
  b.checksum        = LegacyMod::computeLegacyChecksum(b);
  return b;
}

inline WorldMod::WorldBlob makeFreshWorldBlob() {
  WorldMod::WorldBlob b{};
  b.version     = 2;
  b.currentArea = 0; // Cozy Meadow
  b.visitedMask = 0; // Zero personal area visits until player explores!
  b.checksum    = WorldMod::computeWorldChecksum(b);
  return b;
}

inline DimensionMod::DimensionBlob makeFreshDimensionBlob() {
  DimensionMod::DimensionBlob b{};
  b.magic    = DimensionMod::DIM_MAGIC_V1;
  b.version  = DimensionMod::DIM_VERSION;
  b.checksum = DimensionMod::computeDimensionChecksum(b);
  return b;
}

inline TimelineMod::TimelineBlob makeFreshTimelineBlob() {
  TimelineMod::TimelineBlob b{};
  b.magic    = TimelineMod::TIMELINE_MAGIC_V1;
  b.version  = TimelineMod::TIMELINE_VERSION;
  b.nextSeq  = 1;
  b.checksum = TimelineMod::computeTimelineChecksum(b);
  return b;
}

inline ContractMod::ContractBlob makeFreshContractBlob() {
  ContractMod::ContractBlob b{};
  b.magic          = ContractMod::CONTRACT_MAGIC_V1;
  b.version        = ContractMod::CONTRACT_VERSION;
  b.nextContractId = 1;
  b.checksum       = ContractMod::computeContractChecksum(b);
  return b;
}

inline ConstellationMod::ConstellationBlob makeFreshConstellationBlob() {
  ConstellationMod::ConstellationBlob b{};
  b.magic    = ConstellationMod::CONST_MAGIC_V1;
  b.version  = ConstellationMod::CONST_VERSION;
  b.checksum = ConstellationMod::computeConstellationChecksum(b);
  return b;
}

inline CustomMod::CustomizationBlob makeFreshCustomizationBlob() {
  CustomMod::CustomizationBlob b{};
  b.version  = 2;
  b.checksum = CustomMod::computeCustomChecksum(b);
  return b;
}

inline CustomMod::FormBlob makeFreshFormBlob() {
  CustomMod::FormBlob b{};
  b.magic        = CustomMod::FORM_MAGIC_V1;
  b.version      = CustomMod::FORM_VERSION;
  b.activeForm   = (uint8_t)CustomMod::FORM_STANDARD;
  b.prevForm     = (uint8_t)CustomMod::FORM_STANDARD;
  b.unlockedMask = 0x01U; // Classic Form only
  b.checksum     = CustomMod::computeFormChecksum(b);
  return b;
}

inline HighlightMod::HighlightBlob makeFreshHighlightBlob() {
  HighlightMod::HighlightBlob b{};
  b.magic    = HighlightMod::HIGHLIGHT_MAGIC_V1;
  b.version  = HighlightMod::HIGHLIGHT_VERSION;
  b.nextId   = 1;
  b.checksum = HighlightMod::computeHighlightChecksum(b);
  return b;
}

struct FreshResetAudit {
  uint16_t passedMask   = 0; // Bits 0..15 for all 16 progression checks
  uint8_t  passedCount  = 0;
  bool     preservedOk  = false;
  bool     allOk        = false;
};

#ifdef ARDUINO

inline PersonalityMod::PersonalityMemoryBlob makeFreshPersonalityBlob() {
  PersonalityMod::PersonalityMemoryBlob b{};
  memset(&b, 0, sizeof(b));
  b.version    = 2;
  b.activeType = (uint8_t)PersonalityMod::PERS_PLAYFUL;
  b.lastGameId = 0xFF;
  b.lastBossId = 0xFF;
  b.lastAchId  = 0xFF;
  b.pattern    = (uint8_t)PersonalityMod::PAT_BALANCED;
  b.checksum   = PersonalityMod::computePersBlobChecksum(b);
  return b;
}

inline ProgressionMod::ProgressionBlob makeFreshProgressionBlob() {
  ProgressionMod::ProgressionBlob b{};
  b.version  = 5;
  b.checksum = ProgressionMod::computeBlobChecksum(b);
  return b;
}

inline BossMod::BossBlob makeFreshBossBlob() {
  BossMod::BossBlob b{};
  b.version  = 1;
  b.checksum = BossMod::computeBossChecksum(b);
  return b;
}

inline ArcadeMod::ArcadeBlob makeFreshArcadeBlob() {
  ArcadeMod::ArcadeBlob b{};
  b.version  = 1;
  b.checksum = ArcadeMod::computeArcadeChecksum(b);
  return b;
}

inline GhostMod::GhostBlob makeFreshGhostBlob() {
  GhostMod::GhostBlob b{};
  b.version  = 1;
  b.checksum = GhostMod::computeGhostChecksum(b);
  return b;
}

template <typename BlobT, BlobT (*MakeFn)()>
__attribute__((noinline)) inline bool resetSingleBlobNamespace(const char* ns, const char* key) {
  if (isPreservedSystemNamespace(ns)) return false; // Hard safety guard!
  BlobT blob = MakeFn();
  Preferences p;
  if (!p.begin(ns, false)) return false;
  size_t w = p.putBytes(key, &blob, sizeof(BlobT));
  p.end();
  return (w == sizeof(BlobT));
}

__attribute__((noinline)) inline bool resetMiniAgentProgKeys(Preferences& miniPrefs, bool miniNvsOk) {
  if (!miniNvsOk) return false;
  miniPrefs.putUInt("cuddles", 0);
  for (uint8_t i = 0; i < GAME_HS_COUNT; i++) {
    char k[8];
    snprintf(k, sizeof(k), "hs%u", (unsigned)i);
    miniPrefs.putInt(k, (i == GAME_REACTION_IDX) ? REACTION_DEFAULT_MS : 0);
  }
  return true;
}

__attribute__((noinline)) inline bool resetEvoCoreNvs() {
  Preferences p;
  if (!p.begin("evo_core", false)) return false;
  p.putUChar("ver",    2);
  p.putUInt("xp",      0);
  p.putUShort("lvl",   1);
  p.putUChar("stg",    (uint8_t)EvolutionMod::EVO_BABY);
  p.putUChar("asc",    (uint8_t)EvolutionMod::ASC_NONE);
  p.putUChar("path",   (uint8_t)EvolutionMod::PATH_NONE);
  p.putUChar("arwd",   0);
  p.putUChar("pseen",  0);
  p.putUShort("amask", 0);
  p.putUShort("asw",   0);
  for (uint8_t i = 0; i < 5; i++) {
    char k[8];
    snprintf(k, sizeof(k), "aday%u", (unsigned)i);
    p.putUInt(k, 0);
  }
  p.end();
  return true;
}

__attribute__((noinline)) inline bool resetPersCfgNvs() {
  PersonalityMod::PersonalityMemoryBlob pb = makeFreshPersonalityBlob();
  Preferences p;
  if (!p.begin("pers_cfg", false)) return false;
  p.putUChar("ver",  2);
  p.putUChar("type", pb.activeType);
  bool w = (p.putBytes("blob", &pb, sizeof(pb)) == sizeof(pb));
  p.end();
  return w;
}

// Writes schema-valid fresh progression state to ALL 16 progression NVS targets.
// Each helper is noinline so only ONE blob exists on the stack at a time (~600 B peak)!
// Interruption-safe & idempotent; NEVER touches preserved config/system namespaces!
__attribute__((noinline)) inline uint8_t writeFreshProgressionToNvs(Preferences& miniPrefs, bool miniNvsOk) {
  uint8_t okCnt = 0;
  if (resetMiniAgentProgKeys(miniPrefs, miniNvsOk)) okCnt++;
  if (resetEvoCoreNvs())                            okCnt++;
  if (resetPersCfgNvs())                            okCnt++;
  if (resetSingleBlobNamespace<ProgressionMod::ProgressionBlob,     makeFreshProgressionBlob>    ("prog_v1",  "blob"))     okCnt++;
  if (resetSingleBlobNamespace<LegacyMod::LegacyBlob,               makeFreshLegacyBlob>         ("leg_v1",   "blob"))     okCnt++;
  if (resetSingleBlobNamespace<WorldMod::WorldBlob,                 makeFreshWorldBlob>          ("world_v1", "blob"))     okCnt++;
  if (resetSingleBlobNamespace<DimensionMod::DimensionBlob,         makeFreshDimensionBlob>      ("dim_v1",   "dim_blob")) okCnt++;
  if (resetSingleBlobNamespace<TimelineMod::TimelineBlob,           makeFreshTimelineBlob>       ("time_v1",  "tl_blob"))  okCnt++;
  if (resetSingleBlobNamespace<BossMod::BossBlob,                   makeFreshBossBlob>           ("boss_v1",  "blob"))     okCnt++;
  if (resetSingleBlobNamespace<ArcadeMod::ArcadeBlob,               makeFreshArcadeBlob>         ("arc_v1",   "blob"))     okCnt++;
  if (resetSingleBlobNamespace<GhostMod::GhostBlob,                 makeFreshGhostBlob>          ("ghost_v1", "blob"))     okCnt++;
  if (resetSingleBlobNamespace<ContractMod::ContractBlob,           makeFreshContractBlob>       ("cnt_v1",   "cnt_blob")) okCnt++;
  if (resetSingleBlobNamespace<ConstellationMod::ConstellationBlob, makeFreshConstellationBlob>  ("cst_v1",   "cst_blob")) okCnt++;
  if (resetSingleBlobNamespace<CustomMod::CustomizationBlob,        makeFreshCustomizationBlob>  ("cust_v1",  "blob"))     okCnt++;
  if (resetSingleBlobNamespace<CustomMod::FormBlob,                 makeFreshFormBlob>           ("form_v1",  "frm_blob")) okCnt++;
  if (resetSingleBlobNamespace<HighlightMod::HighlightBlob,         makeFreshHighlightBlob>      ("hl_v1",    "hl_blob"))  okCnt++;
  return okCnt;
}

#endif // ARDUINO

} // namespace ProgressionResetMod
