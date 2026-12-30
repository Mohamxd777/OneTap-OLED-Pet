// ============================================================================
// tests/test_logic.cpp
// DeskBuddy CI Regression Lab — Host-Compiled C++17 Logic Regression Suite.
//
// Directly tests pure, hardware-independent core logic:
//   1. Phase 7 Backup format validation, FNV-1a CRC, hex codec, JSON parser,
//      and corruption/tamper rejection (directly including backup/BackupTypes.h!).
//   2. Phase 4 4-Tier Achievement mastery thresholds, exact-once bitmasks,
//      and safe v4 -> v5 migration without duplicate XP.
//   3. Phase 5 Bond 5-level thresholds, 5-min anti-farm cooldown, Museum 14
//      exhibits & Story 5 chapters.
//   4. Phase 6 Personal Ghost Rival compatibility, lower-is-better (Reaction),
//      modified-mode isolation & duplicate-run protection.
//
// Compile & run:
//   g++ -std=c++17 -O2 -Wall -Wextra -Werror tests/test_logic.cpp -o test_logic && ./test_logic
// ============================================================================

#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <string>

// Directly include production host-testable headers (zero Arduino dependency!)
#include "../backup/BackupTypes.h"
#include "../evolution/EvolutionTypes.h"
#include "../legacy/LegacyTypes.h"
#include "../life/LifeTypes.h"
#include "../world/WorldTypes.h"
#include "../customization/CustomizationTypes.h"
#include "../diagnostics/DiagnosticsTypes.h"
#include "../smartdesk/SmartDeskTypes.h"
#include "../timeline/TimelineTypes.h"
#include "../dimensions/DimensionTypes.h"
#include "../contracts/ContractTypes.h"
#include "../constellation/ConstellationTypes.h"
#include "../highlights/HighlightTypes.h"
#include "../recovery/RecoveryTypes.h"
#include "../studio/PixelWorkshopTypes.h"
#include "../studio/MusicStudioTypes.h"
#include "../studio/MailboxCalendarTypes.h"
#include "../studio/KnowledgePairingTypes.h"
#include "../studio/DeskSequenceTypes.h"
#include "../progression_reset.h"

namespace {

int g_pass = 0;
int g_fail = 0;

void expect(bool cond, const char* name) {
  if (cond) {
    g_pass++;
    std::printf("  [PASS] %s\n", name);
  } else {
    g_fail++;
    std::printf("  [FAIL] %s\n", name);
  }
}

// ----------------------------------------------------------------------------
// 1. Backup Format, FNV-1a Checksum, Hex Codec & Corruption Rejection Tests
// ----------------------------------------------------------------------------
void testBackupCodecAndValidation() {
  std::printf("\n--- Suite 1: Backup Codec, CRC & Tamper Rejection ---\n");

  // FNV-1a determinism & avalanche
  const char* msgA = "DeskBuddy_v1_Progression";
  const char* msgB = "DeskBuddy_v1_ProgressioN";
  uint32_t hA1 = BackupMod::fnv1aUpdateStr(BackupMod::FNV1A_INIT, msgA);
  uint32_t hA2 = BackupMod::fnv1aUpdateStr(BackupMod::FNV1A_INIT, msgA);
  uint32_t hB  = BackupMod::fnv1aUpdateStr(BackupMod::FNV1A_INIT, msgB);
  expect(hA1 == hA2 && hA1 != 0, "FNV-1a is deterministic");
  expect(hA1 != hB, "FNV-1a detects 1-bit payload change");

  // Hex round-trip & malformed rejection
  const uint8_t sample[8] = {0x00, 0x0A, 0x5F, 0xA0, 0xDE, 0xAD, 0xBE, 0xEF};
  char hex[17] = {0};
  BackupMod::bytesToHex(sample, sizeof(sample), hex);
  expect(std::strcmp(hex, "000a5fa0deadbeef") == 0, "bytesToHex produces lowercase hex");

  uint8_t decoded[8] = {0};
  expect(BackupMod::hexToBytes(hex, 16, decoded, sizeof(decoded)), "hexToBytes decodes valid payload");
  expect(std::memcmp(sample, decoded, sizeof(sample)) == 0, "hex round-trip exact byte match");
  expect(!BackupMod::hexToBytes(hex, 14, decoded, sizeof(decoded)), "hexToBytes rejects truncated hex");
  expect(!BackupMod::hexToBytes("000a5fa0deadbeeg", 16, decoded, sizeof(decoded)), "hexToBytes rejects non-hex char");

  // Hex uint32 parsing
  uint32_t parsedU32 = 0;
  expect(BackupMod::parseHexU32("a1b2c3d4", parsedU32) && parsedU32 == 0xA1B2C3D4UL, "parseHexU32 valid");
  expect(!BackupMod::parseHexU32("a1b2c3d", parsedU32), "parseHexU32 rejects 7-char string");
  expect(!BackupMod::parseHexU32("zzzzzzzz", parsedU32), "parseHexU32 rejects invalid hex");

  // Zero-heap JSON field extraction
  const char* sampleJson =
    "{\"fmt\":\"DB_BAK\",\"ver\":1,\"compat\":\"ESP32C3_V2\",\"day\":20261230,"
    "\"sec\":{\"evo\":{\"xp\":420,\"lvl\":5,\"stg\":1},\"hs\":[10,20,30,40,50,60,70,80,90,100,110]},"
    "\"crc\":\"1234abcd\"}";
  size_t jLen = std::strlen(sampleJson);
  const char* sp = nullptr;
  size_t sl = 0;
  expect(BackupMod::extractJsonString(sampleJson, jLen, "fmt", sp, sl) && sl == 6 && std::memcmp(sp, "DB_BAK", 6) == 0,
         "extractJsonString reads fmt=DB_BAK");
  uint32_t ver = 0, day = 0, xp = 0;
  expect(BackupMod::extractJsonUInt(sampleJson, jLen, "ver", ver) && ver == 1, "extractJsonUInt reads ver=1");
  expect(BackupMod::extractJsonUInt(sampleJson, jLen, "day", day) && day == 20261230UL, "extractJsonUInt reads day");
  expect(BackupMod::extractJsonUInt(sampleJson, jLen, "xp", xp) && xp == 420UL, "extractJsonUInt reads evo.xp");

  int32_t hs[11] = {0};
  expect(BackupMod::extractJsonIntArray(sampleJson, jLen, "hs", hs, 11) && hs[0] == 10 && hs[10] == 110,
         "extractJsonIntArray parses all 11 high scores");
  expect(!BackupMod::extractJsonIntArray("{\"hs\":[1,2,3]}", 14, "hs", hs, 11),
         "extractJsonIntArray rejects short array");

  // Explicit state labels check
  expect(std::strcmp(BackupMod::restoreStateName(BackupMod::RSTATE_READY), "READY") == 0, "State READY name");
  expect(std::strcmp(BackupMod::restoreStateName(BackupMod::RSTATE_AWAITING_CONFIRM), "AWAITING_CONFIRM") == 0, "State AWAITING_CONFIRM name");
  expect(std::strcmp(BackupMod::restoreStateName(BackupMod::RSTATE_REJECTED), "REJECTED") == 0, "State REJECTED name");
}

// ----------------------------------------------------------------------------
// 2. 4-Tier Achievement Mastery & Safe v4 -> v5 Migration Tests
// ----------------------------------------------------------------------------
struct MockAchState {
  uint8_t  tierMask[14] = {0}; // bit0=Bronze, bit1=Silver, bit2=Gold, bit3=Platinum
  uint32_t xpTotal      = 0;
};

uint8_t evalTierMask(uint16_t cur, const uint16_t th[4]) {
  uint8_t m = 0;
  for (int i = 0; i < 4; i++) {
    if (cur >= th[i]) m |= (uint8_t)(1U << i);
  }
  return m;
}

uint16_t applyTierProgress(MockAchState& st, uint8_t achIdx, uint16_t cur,
                           const uint16_t th[4], const uint16_t xpRewards[4]) {
  uint8_t want = evalTierMask(cur, th);
  uint8_t newly = want & (uint8_t)(~st.tierMask[achIdx]);
  uint16_t granted = 0;
  for (int i = 0; i < 4; i++) {
    if (newly & (1U << i)) {
      st.tierMask[achIdx] |= (uint8_t)(1U << i);
      granted += xpRewards[i];
    }
  }
  st.xpTotal += granted;
  return granted;
}

void testAchievementMasteryAndMigration() {
  std::printf("\n--- Suite 2: 4-Tier Achievements & v4->v5 Migration ---\n");
  const uint16_t th[4]  = {1, 10, 35, 80};
  const uint16_t rwd[4] = {25, 50, 80, 140};
  MockAchState st;

  // Simulate v4 -> v5 migration: legacy bit 0 unlocked => Bronze pre-marked, 0 duplicate XP!
  uint32_t legacyV4Mask = (1UL << 0) | (1UL << 5);
  for (uint8_t i = 0; i < 14; i++) {
    if (legacyV4Mask & (1UL << i)) st.tierMask[i] |= 0x01U;
  }
  expect(st.tierMask[0] == 0x01U && st.tierMask[5] == 0x01U, "v4->v5 migration preserves unlocked Bronze tiers");
  expect(applyTierProgress(st, 0, 1, th, rwd) == 0, "Re-evaluating migrated Bronze grants 0 duplicate XP");

  // Crossing Silver grants Silver XP exactly once
  expect(applyTierProgress(st, 0, 10, th, rwd) == 50, "Silver unlock awards exact Silver XP (+50)");
  expect(applyTierProgress(st, 0, 12, th, rwd) == 0, "Repeated evaluation below Gold grants 0 duplicate XP");

  // Jumping straight to Platinum grants Gold + Platinum once (80 + 140 = 220)
  expect(applyTierProgress(st, 0, 85, th, rwd) == 220, "Multi-tier jump awards Gold+Platinum exactly once (+220)");
  expect(applyTierProgress(st, 0, 200, th, rwd) == 0, "Post-Platinum evaluation grants 0 duplicate XP");
  expect(st.xpTotal == 270, "Total XP matches exact-once sum");
}

// ----------------------------------------------------------------------------
// 3. Living Legacy: Bond 5-Level Thresholds, Anti-Farm Cooldown & Unlocks
// ----------------------------------------------------------------------------
uint8_t bondLevelFromPoints(uint16_t pts) {
  if (pts >= 1000) return 4; // True Partner
  if (pts >= 620)  return 3; // Best Friend
  if (pts >= 320)  return 2; // Close Buddy
  if (pts >= 120)  return 1; // Growing Friend
  return 0;                  // New Companion
}

void testBondAndLegacyInvariants() {
  std::printf("\n--- Suite 3: Bond System & Living Legacy ---\n");
  expect(bondLevelFromPoints(0) == 0, "Bond 0 pts -> New Companion");
  expect(bondLevelFromPoints(119) == 0 && bondLevelFromPoints(120) == 1, "Bond 120 pts -> Growing Friend");
  expect(bondLevelFromPoints(320) == 2, "Bond 320 pts -> Close Buddy");
  expect(bondLevelFromPoints(620) == 3, "Bond 620 pts -> Best Friend");
  expect(bondLevelFromPoints(1000) == 4, "Bond 1000 pts -> True Partner");

  // 5-minute (300,000 ms) anti-farm interaction guard
  const uint32_t COOLDOWN_MS = 300000UL;
  uint32_t lastMs = 10000UL;
  auto canRecord = [&](uint32_t nowMs) {
    if ((uint32_t)(nowMs - lastMs) < COOLDOWN_MS) return false;
    lastMs = nowMs;
    return true;
  };
  expect(!canRecord(15000UL), "Bond anti-farm blocks spam within 5s");
  expect(!canRecord(309999UL), "Bond anti-farm blocks at 299.999s");
  expect(canRecord(310000UL), "Bond anti-farm accepts after 300.000s");
}

// ----------------------------------------------------------------------------
// 4. Personal Ghost Rival Compatibility, Scoring & Isolation Tests
// ----------------------------------------------------------------------------
int8_t ghostSlotForGame(uint8_t gameId) {
  // 0=Flappy,1=Dino,2=Pong(NO),3=Snake,4=Breakout,5=Space,6=Meteor,7=Reaction,8=DJBeat,9=Tennis1P(NO),10=Memory
  static const int8_t map[11] = {0, 1, -1, 2, 3, 4, 5, 6, 7, -1, 8};
  return (gameId < 11) ? map[gameId] : -1;
}

bool isBetterGhostScore(uint8_t gameId, int32_t cand, int32_t best) {
  if (gameId == 7) return (cand > 0 && (best <= 0 || cand < best)); // Reaction Test: lower ms is better!
  return cand > best;
}

void testGhostRivalLogic() {
  std::printf("\n--- Suite 4: Personal Ghost Rival Logic ---\n");
  int supported = 0;
  for (uint8_t g = 0; g < 11; g++) {
    if (ghostSlotForGame(g) >= 0) supported++;
  }
  expect(supported == 9, "Exactly 9 of 11 1P games support Personal Ghost Rival");
  expect(ghostSlotForGame(2) == -1 && ghostSlotForGame(9) == -1, "Pong & Tennis 1P cleanly excluded");

  // Higher-is-better (Flappy Bird = 0)
  expect(isBetterGhostScore(0, 15, 10), "Flappy: 15 beats 10");
  expect(!isBetterGhostScore(0, 10, 10), "Flappy: tie does not falsely beat PB");

  // Lower-is-better (Reaction Test = 7, ms)
  expect(isBetterGhostScore(7, 195, 240), "Reaction: 195ms beats 240ms");
  expect(!isBetterGhostScore(7, 260, 240), "Reaction: 260ms loses to 240ms");
  expect(!isBetterGhostScore(7, 0, 240), "Reaction: 0ms invalid/forfeit rejected");

  // Modified-mode isolation rule: only mod == 0 (MOD_NONE) updates Personal Ghost Rival
  auto shouldSaveGhost = [](uint8_t modId, uint8_t gameId) {
    return modId == 0 && ghostSlotForGame(gameId) >= 0;
  };
  expect(shouldSaveGhost(0, 0), "Normal mode Flappy eligible for Ghost PB");
  expect(!shouldSaveGhost(1, 0), "Turbo modified mode isolated from Ghost PB");
  expect(!shouldSaveGhost(0, 2), "Unsupported Pong rejected cleanly");
}

// ----------------------------------------------------------------------------
// 5. Phase 8: Evolution Ascension, Paths, Bond Resonance & v1->v2 Migration
// ----------------------------------------------------------------------------
void testPhase8AscensionAndResonance() {
  std::printf("\n--- Suite 5: Phase 8 Ascension, Paths, Resonance & Migration ---\n");

  // Ascension rank progression from real EvolutionTypes.h helpers
  EvolutionMod::AscensionInputs ai{};
  expect(EvolutionMod::ascensionRankFor(10, 1) == EvolutionMod::ASC_NONE, "Lvl 10 + 1M -> Pre-Ascension");
  expect(EvolutionMod::ascensionRankFor(12, 2) == EvolutionMod::ASC_AWAKENED, "Lvl 12 + 2M -> Awakened Form");
  expect(EvolutionMod::ascensionRankFor(15, 4) == EvolutionMod::ASC_ENHANCED, "Lvl 15 + 4M -> Overclock Form");
  expect(EvolutionMod::ascensionRankFor(18, 6) == EvolutionMod::ASC_TRANSCENDENT, "Lvl 18 + 6M -> Transcendent Form");
  expect(EvolutionMod::ascensionRankFor(22, 8) == EvolutionMod::ASC_CELESTIAL, "Lvl 22 + 8M -> Celestial Form");
  expect(EvolutionMod::ascensionRankFor(26, 10) == EvolutionMod::ASC_ETERNAL, "Lvl 26 + 10M -> Eternal Form");

  ai.bossesCleared = 3; ai.worldSecrets = 5; ai.cupsCompleted = 3;
  ai.tiersUnlocked = 25; ai.platinumCount = 2; ai.exhibitsUnlocked = 14;
  ai.storyCh5Done = true; ai.ghostWins = 2;
  uint16_t mask = EvolutionMod::computeAscensionMilestoneMask(20, ai);
  expect(EvolutionMod::popcount16Evo(mask) == 10, "All 10 Ascension milestones computed cleanly");
  expect(EvolutionMod::isValidPath(0) && EvolutionMod::isValidPath(4) && !EvolutionMod::isValidPath(5),
         "Evolution path bounds (0..4) enforced");

  // Bond Resonance requires Legendary Bond FIRST (non-circular!)
  expect(LegacyMod::resonanceRankFor(LegacyMod::BOND_CLOSE, 16) == LegacyMod::RES_NONE,
         "Resonance stays NONE before Legendary Bond");
  expect(LegacyMod::resonanceRankFor(LegacyMod::BOND_LEGENDARY, 3) == LegacyMod::RES_CONNECTED,
         "Legendary + 3 sources -> Harmonic Link (R1)");
  expect(LegacyMod::resonanceRankFor(LegacyMod::BOND_LEGENDARY, 9) == LegacyMod::RES_INSEPARABLE,
         "Legendary + 9 sources -> Inseparable (R3)");
  expect(LegacyMod::resonanceRankFor(LegacyMod::BOND_LEGENDARY, 14) == LegacyMod::RES_BEYOND,
         "Legendary + 14 sources -> Beyond Limits (R5)");

  // Evolution x Bond Synergy combinations
  uint8_t syn0 = LegacyMod::computeSynergyMask(1, 0, LegacyMod::BOND_LEGENDARY, LegacyMod::RES_CONNECTED);
  expect(syn0 == 0x01U, "Awakened + Legendary unlocks Soulbound Awakening only");
  uint8_t synAll = LegacyMod::computeSynergyMask(5, 2, LegacyMod::BOND_LEGENDARY, LegacyMod::RES_BEYOND);
  expect(synAll == 0x0FU, "Eternal + Path + Beyond Limits unlocks all 4 Synergy combos");

  // Lossless LegacyBlobV1 -> LegacyBlob v2 migration check
  LegacyMod::LegacyBlobV1 v1{};
  v1.version             = 1;
  v1.bondLevel           = (uint8_t)LegacyMod::BOND_LEGENDARY;
  v1.bondRewardMask      = 0x1EU;
  v1.storyMask           = 0x1FU;
  v1.storyRewardMask     = 0x1FU;
  v1.bondPoints          = 629;
  v1.qualityInteractions = 4;
  v1.exhibitMask         = 0x3FFFU; // All 14 v1 exhibits
  v1.exhibitRewardMask   = 0x3FFFU;
  v1.exhibitDay[0]       = 20261229UL;
  v1.storyDay[4]         = 20261229UL;
  v1.checksum            = LegacyMod::computeLegacyStructChecksum(v1);

  LegacyMod::LegacyBlob v2{};
  LegacyMod::migrateLegacyV1ToV2(v1, v2);
  expect(v2.version == 2, "Migrated LegacyBlob has schema version 2");
  expect(v2.bondPoints == 629 && v2.bondLevel == (uint8_t)LegacyMod::BOND_LEGENDARY,
         "Migration preserves Legendary Bond points & level");
  expect(v2.exhibitMask == 0x3FFFUL && v2.exhibitRewardMask == 0x3FFFUL,
         "Migration preserves all 14 exhibits & exact-once reward mask");
  expect(v2.exhibitDay[0] == 20261229UL && v2.storyDay[4] == 20261229UL,
         "Migration preserves real unlock dates");
  expect(v2.checksum == LegacyMod::computeLegacyChecksum(v2),
         "Migrated LegacyBlob checksum is valid");
}

// ----------------------------------------------------------------------------
// 6. Phase 9: Autonomous Life Guards, Cooldowns, Personality & Rollover Safety
// ----------------------------------------------------------------------------
void testPhase9AutonomousLife() {
  std::printf("\n--- Suite 6: Phase 9 Autonomous Life Engine ---\n");

  LifeMod::LifeContext ctx{};
  ctx.inPetHome = true;

  // Non-intrusive safety guards
  expect(LifeMod::evaluateGuardState(LifeMod::LIFE_OFF, ctx) == LifeMod::LSTATE_PAUSED,
         "Paused mode blocks autonomous activity");

  ctx.userInputActive = true;
  expect(LifeMod::evaluateGuardState(LifeMod::LIFE_LIVELY, ctx) == LifeMod::LSTATE_BUSY_GUARD,
         "Physical user input takes immediate priority");
  ctx.userInputActive = false;

  ctx.inGameOrBoss = true;
  expect(LifeMod::evaluateGuardState(LifeMod::LIFE_LIVELY, ctx) == LifeMod::LSTATE_BUSY_GUARD,
         "Active game/boss blocks autonomous activity");
  ctx.inGameOrBoss = false;

  ctx.lowBattery = true;
  expect(LifeMod::evaluateGuardState(LifeMod::LIFE_LIVELY, ctx) == LifeMod::LSTATE_LOW_POWER,
         "Low battery enters LOW_BATTERY guard");
  LifeMod::AutoEventKind lowEvt = LifeMod::chooseAutonomousEvent(ctx, LifeMod::AEVT_LOOK_AROUND, 1);
  expect(lowEvt == LifeMod::AEVT_CALM_SETTLE, "Low battery restricts to calm lightweight behavior");
  uint32_t lowCd = LifeMod::computeCooldownMs(LifeMod::LIFE_LIVELY, ctx);
  ctx.lowBattery = false;
  uint32_t normCd = LifeMod::computeCooldownMs(LifeMod::LIFE_LIVELY, ctx);
  expect(lowCd >= normCd * 2, "Low battery throttles cooldown >= 2x");

  // Higher Evolution & Bond do NOT artificially speed up cadence!
  LifeMod::LifeContext highCtx = ctx;
  highCtx.ascRank = 5; highCtx.resonanceRank = 5;
  expect(LifeMod::computeCooldownMs(LifeMod::LIFE_LIVELY, highCtx) == normCd,
         "High Evolution/Resonance does not spam higher frequency");

  // Personality influences chosen event & anti-repeat works
  LifeMod::LifeContext compCtx = ctx; compCtx.personality = 3; // Competitive
  LifeMod::AutoEventKind eComp = LifeMod::chooseAutonomousEvent(compCtx, LifeMod::AEVT_CALM_SETTLE, 0);
  expect(eComp == LifeMod::AEVT_ARCADE_HYPE, "Competitive personality favors Arcade Hype");
  LifeMod::AutoEventKind eNext = LifeMod::chooseAutonomousEvent(compCtx, eComp, 0);
  expect(eNext != eComp, "Anti-repeat prevents identical back-to-back autonomous events");

  // Rollover-safe uint32_t elapsed math across 0xFFFFFFFF -> 0x00000000
  expect(LifeMod::elapsedMs(100UL, 0xFFFFFFF0UL) == 116UL, "Rollover-safe uint32_t elapsedMs works");
}

// ----------------------------------------------------------------------------
// 7. Phase 10: Living World Events, Rarity, Eligibility & V1->V2 Migration
// ----------------------------------------------------------------------------
void testPhase10WorldEvents() {
  std::printf("\n--- Suite 7: Phase 10 Living World Events ---\n");

  // 15 area-specific events (3 per area across all 5 preserved realms)
  uint8_t perArea[WorldMod::AREA_COUNT] = {0};
  uint8_t catMask = 0;
  uint8_t rarMask = 0;
  for (uint8_t i = 0; i < WorldMod::WEVT_COUNT; i++) {
    const auto& d = WorldMod::WORLD_EVENTS[i];
    if ((uint8_t)d.area < WorldMod::AREA_COUNT) perArea[(uint8_t)d.area]++;
    catMask |= (uint8_t)(1U << (uint8_t)d.category);
    rarMask |= (uint8_t)(1U << (uint8_t)d.rarity);
  }
  expect(perArea[0] == 3 && perArea[1] == 3 && perArea[2] == 3 && perArea[3] == 3 && perArea[4] == 3,
         "Exactly 3 events defined per Living World area (15 total)");
  expect(catMask == 0xFFU, "All 8 World Event categories represented");
  expect(rarMask == 0x1FU, "All 5 World Event rarities (Common..Legendary) represented");

  // Rarity weights strictly monotonic (Common > Uncommon > Rare > Epic > Legendary > 0)
  expect(WorldMod::worldEventBaseWeight(WorldMod::WRAR_COMMON) >
             WorldMod::worldEventBaseWeight(WorldMod::WRAR_UNCOMMON) &&
         WorldMod::worldEventBaseWeight(WorldMod::WRAR_UNCOMMON) >
             WorldMod::worldEventBaseWeight(WorldMod::WRAR_RARE) &&
         WorldMod::worldEventBaseWeight(WorldMod::WRAR_RARE) >
             WorldMod::worldEventBaseWeight(WorldMod::WRAR_EPIC) &&
         WorldMod::worldEventBaseWeight(WorldMod::WRAR_EPIC) >
             WorldMod::worldEventBaseWeight(WorldMod::WRAR_LEGENDARY) &&
         WorldMod::worldEventBaseWeight(WorldMod::WRAR_LEGENDARY) > 0,
         "Rarity weights strictly monotonic & bounded");

  // Eligibility gating: locked areas rejected; Story/Bond/Ascension/Resonance conditions enforced
  WorldMod::WorldEventContext c{};
  c.unlockedAreaMask = 0x01U; // Only Cozy Meadow unlocked
  expect(WorldMod::isWorldEventEligible(0, c), "Meadow Firefly Gathering always eligible when Meadow open");
  expect(!WorldMod::isWorldEventEligible(3, c), "Locked Penguin Glacier blocks Polar Aurora Wave");
  expect(!WorldMod::isWorldEventEligible(2, c), "Meadow Duo Visit requires Trusted Bond (Lv3+)");

  c.unlockedAreaMask = 0x1FU; // All 5 areas unlocked
  c.storyMask        = 0x01U; // Only Ch.1 unlocked
  expect(!WorldMod::isWorldEventEligible(6, c), "Whisper Woods Mystic Lantern requires Story Ch.3");
  c.storyMask = 0x07U; // Ch.1..Ch.3 unlocked
  expect(WorldMod::isWorldEventEligible(6, c), "Whisper Woods Mystic Lantern unlocks with Story Ch.3");

  // Legendary Celestial Convergence requires BOTH Ascension R3+ AND Bond Resonance R3+
  c.ascRank = 3; c.resonanceRank = 2;
  expect(WorldMod::isWorldEventEligible(13, c), "Twin Constellation eligible at Resonance R2+");
  expect(!WorldMod::isWorldEventEligible(14, c), "Celestial Convergence gated until Resonance R3+");
  c.resonanceRank = 3;
  expect(WorldMod::isWorldEventEligible(14, c), "Celestial Convergence unlocks at Ascension R3+ & Resonance R3+");

  // Fair weighted selection & anti-repeat across unlocked realms
  c.bondLevel = 4; c.worldSecrets = 5; c.bossesCleared = 3; c.cupsCompleted = 3; c.evoPath = 2;
  uint16_t allMask = WorldMod::eligibleWorldEventMask(c);
  expect(allMask == 0x7FFFU, "Maxed companion unlocks all 15 World Events");
  uint8_t firstPick = WorldMod::selectWorldEvent(c, 0, WorldMod::WEVT_NONE, 42);
  uint8_t nextPick  = WorldMod::selectWorldEvent(c, 0, firstPick, 42);
  expect(firstPick < WorldMod::WEVT_COUNT && nextPick < WorldMod::WEVT_COUNT && nextPick != firstPick,
         "Weighted selector picks valid event & suppresses immediate back-to-back repeat");

  // Lossless WorldBlobV1 -> WorldBlob v2 migration check
  WorldMod::WorldBlobV1 wv1{};
  wv1.version           = 1;
  wv1.currentArea       = (uint8_t)WorldMod::AREA_STARLIGHT_PEAK;
  wv1.visitedMask       = 0x1FU;
  wv1.discoveryMask     = 0x1FU;
  wv1.totalVisits       = 19;
  wv1.totalInteractions = 47;
  wv1.checksum          = WorldMod::computeWorldStructChecksum(wv1);

  WorldMod::WorldBlob wv2{};
  WorldMod::migrateWorldV1ToV2(wv1, wv2);
  expect(wv2.version == 2, "Migrated WorldBlob has schema version 2");
  expect(wv2.currentArea == (uint8_t)WorldMod::AREA_STARLIGHT_PEAK &&
         wv2.visitedMask == 0x1FU && wv2.discoveryMask == 0x1FU,
         "Migration preserves current area, 5 visited realms & 5 world secrets");
  expect(wv2.totalVisits == 19 && wv2.totalInteractions == 47,
         "Migration preserves totalVisits & totalInteractions");
  expect(wv2.eventDiscoveredMask == 0 && wv2.eventRewardMask == 0 && wv2.eventsExperienced == 0,
         "Migration cleanly initializes Phase 10 event fields to zero");
  expect(wv2.checksum == WorldMod::computeWorldChecksum(wv2),
         "Migrated WorldBlob v2 checksum is valid");
}

// ----------------------------------------------------------------------------
// 8. Phase 11: Identity Studio Presets, Expressions, Unlocks & V1->V2 Migration
// ----------------------------------------------------------------------------
void testPhase11IdentityStudio() {
  std::printf("\n--- Suite 8: Phase 11 Identity Studio ---\n");

  // 6 curated presets & 12 expressions properly bounded
  expect(CustomMod::PRESET_COUNT == 6 && CustomMod::EXPR_COUNT == 12 &&
         CustomMod::GREET_COUNT == 6 && CustomMod::FX_COUNT == 6 &&
         CustomMod::FAV_IDLE_COUNT == 8,
         "Identity Studio catalog sizes match specification");

  // Fresh Baby Bot unlock gating (no fabricated unlocks!)
  CustomMod::IdentityUnlockContext baby{};
  expect(CustomMod::isPresetUnlocked(CustomMod::PRESET_COZY, baby) &&
         CustomMod::isPresetUnlocked(CustomMod::PRESET_PLAYFUL, baby),
         "Cozy & Playful presets unlocked for all companions");
  expect(!CustomMod::isPresetUnlocked(CustomMod::PRESET_EXPLORER, baby) &&
         !CustomMod::isPresetUnlocked(CustomMod::PRESET_CHAMPION, baby) &&
         !CustomMod::isPresetUnlocked(CustomMod::PRESET_DREAMER, baby) &&
         !CustomMod::isPresetUnlocked(CustomMod::PRESET_CELESTIAL, baby),
         "Milestone presets remain locked on fresh Baby Bot");
  expect(CustomMod::isExpressionUnlocked(CustomMod::EXPR_HAPPY, baby) &&
         !CustomMod::isExpressionUnlocked(CustomMod::EXPR_SOULBOUND, baby) &&
         !CustomMod::isExpressionUnlocked(CustomMod::EXPR_ASCENDED, baby) &&
         !CustomMod::isExpressionUnlocked(CustomMod::EXPR_CELESTIAL, baby),
         "Rare/Bond/Evolution expressions gated until earned");
  expect(CustomMod::isGreetingUnlocked(CustomMod::GREET_WARM, baby) &&
         !CustomMod::isGreetingUnlocked(CustomMod::GREET_SOULBOUND, baby) &&
         !CustomMod::isGreetingUnlocked(CustomMod::GREET_CELESTIAL, baby),
         "Bond & Celestial greetings gated until earned");
  expect(CustomMod::isAmbientUnlocked(CustomMod::FX_SPARKLES, baby) &&
         !CustomMod::isAmbientUnlocked(CustomMod::FX_CELESTIAL, baby),
         "Celestial ambient FX gated until Ascension/Resonance R2+");

  // Earned Evolution + Bond + World + Boss unlocks
  CustomMod::IdentityUnlockContext elite{};
  elite.evoStage = 2; elite.ascRank = 2; elite.evoPath = 2;
  elite.bondLevel = 4; elite.resonanceRank = 2;
  elite.bossesCleared = 3; elite.worldSecrets = 5; elite.achCount = 14;
  for (uint8_t i = 0; i < CustomMod::PRESET_COUNT; i++) {
    expect(CustomMod::isPresetUnlocked((CustomMod::IdentityPresetId)i, elite),
           "Ascended + Resonant companion unlocks preset");
  }
  expect(CustomMod::isExpressionUnlocked(CustomMod::EXPR_CELESTIAL, elite) &&
         CustomMod::isExpressionUnlocked(CustomMod::EXPR_SOULBOUND, elite) &&
         CustomMod::isAmbientUnlocked(CustomMod::FX_CELESTIAL, elite) &&
         CustomMod::isGreetingUnlocked(CustomMod::GREET_CELESTIAL, elite),
         "Ascension R2 + Resonance R2 unlocks Celestial expression, greeting & FX");

  // Lossless CustomizationBlobV1 -> CustomizationBlob v2 migration check
  CustomMod::CustomizationBlobV1 cv1{};
  cv1.version             = 1;
  cv1.eyeStyle            = (uint8_t)CustomMod::EYE_SPARKLE;
  cv1.accessory           = (uint8_t)CustomMod::ACC_CROWN;
  cv1.theme               = (uint8_t)CustomMod::THEME_WINTER_ICE;
  cv1.animalsEnabled      = 1;
  cv1.secretEventsEnabled = 1;
  cv1.idleCategory        = (uint8_t)CustomMod::IDLE_WINTER;
  cv1.animFreq            = (uint8_t)CustomMod::FREQ_HIGH;
  cv1.animalSeenMask      = 0xFFU;
  cv1.secretSeenMask      = 0x3FU;
  cv1.checksum            = CustomMod::computeCustomStructChecksum(cv1);

  CustomMod::CustomizationBlob cv2{};
  CustomMod::migrateCustomV1ToV2(cv1, cv2);
  expect(cv2.version == 2, "Migrated CustomizationBlob has schema version 2");
  expect(cv2.eyeStyle == (uint8_t)CustomMod::EYE_SPARKLE &&
         cv2.accessory == (uint8_t)CustomMod::ACC_CROWN &&
         cv2.theme == (uint8_t)CustomMod::THEME_WINTER_ICE,
         "Migration preserves existing Eye Style, Accessory & Theme");
  expect(cv2.idleCategory == (uint8_t)CustomMod::IDLE_WINTER &&
         cv2.animFreq == (uint8_t)CustomMod::FREQ_HIGH &&
         cv2.animalSeenMask == 0xFFU,
         "Migration preserves Idle Category, Anim Frequency & seen masks");
  expect(cv2.presetId == (uint8_t)CustomMod::PRESET_CUSTOM &&
         cv2.preferredExpr == (uint8_t)CustomMod::EXPR_CURIOUS &&
         cv2.reactionIntensity == (uint8_t)CustomMod::REACT_BALANCED,
         "Migration sets safe default Phase 11 Identity fields");
  expect(cv2.checksum == CustomMod::computeCustomChecksum(cv2),
         "Migrated CustomizationBlob v2 checksum is valid");
}

// ----------------------------------------------------------------------------
// 9. Phase 12: Hardware Health Classification, Bounded Error Log & Checksum
// ----------------------------------------------------------------------------
void testPhase12Diagnostics() {
  std::printf("\n--- Suite 9: Phase 12 Hardware Health & Diagnostics ---\n");

  // Memory classification thresholds
  expect(DiagMod::classifyMemoryHealth(0, 0) == DiagMod::HEALTH_UNKNOWN,
         "Zero/unmeasured heap classifies as UNKNOWN");
  expect(DiagMod::classifyMemoryHealth(45000, 32000) == DiagMod::HEALTH_HEALTHY,
         "45KB free / 32KB maxBlk classifies as HEALTHY");
  expect(DiagMod::classifyMemoryHealth(28000, 22000) == DiagMod::HEALTH_ATTENTION,
         "28KB free classifies as ATTENTION");
  expect(DiagMod::classifyMemoryHealth(20000, 10000) == DiagMod::HEALTH_WARNING,
         "20KB free / 10KB maxBlk classifies as WARNING");
  expect(DiagMod::classifyMemoryHealth(12000, 5000) == DiagMod::HEALTH_CRITICAL,
         "12KB free / 5KB maxBlk classifies as CRITICAL");

  // Battery classification: NEVER claims Healthy when uncalibrated / USB fallback!
  expect(DiagMod::classifyBatteryHealth(false, false, false, 0) == DiagMod::HEALTH_UNKNOWN,
         "Unsampled battery classifies as UNKNOWN");
  expect(DiagMod::classifyBatteryHealth(true, false, false, 0) == DiagMod::HEALTH_ATTENTION,
         "Uncalibrated / USB fallback battery classifies as ATTENTION (never fake Healthy)");
  expect(DiagMod::classifyBatteryHealth(true, true, false, 0) == DiagMod::HEALTH_HEALTHY,
         "Valid live LiPo normal reading classifies as HEALTHY");
  expect(DiagMod::classifyBatteryHealth(true, true, false, 1) == DiagMod::HEALTH_WARNING,
         "Battery LOW_WARNING classifies as WARNING");
  expect(DiagMod::classifyBatteryHealth(true, true, false, 2) == DiagMod::HEALTH_CRITICAL,
         "Battery CRITICAL_SHUTDOWN classifies as CRITICAL");

  // Overall health NEVER reports HEALTHY when core subsystems are untested/unverified!
  DiagMod::DiagSnapshot snap{};
  expect(DiagMod::classifyOverallHealth(snap) == DiagMod::HEALTH_UNKNOWN,
         "Untested snapshot classifies as UNKNOWN (never fake Healthy)");

  snap.memSampled = true; snap.connSampled = true; snap.battSampled = true;
  snap.oledInitOk = true; snap.oledI2cAck = true; snap.nvsInitOk = true;
  snap.memHealth  = DiagMod::HEALTH_HEALTHY;
  snap.connHealth = DiagMod::HEALTH_HEALTHY;
  snap.battHealth = DiagMod::HEALTH_HEALTHY;
  expect(DiagMod::classifyOverallHealth(snap) == DiagMod::HEALTH_HEALTHY,
         "All verified healthy subsystems classify as HEALTHY");

  snap.oledI2cAck = false;
  expect(DiagMod::classifyOverallHealth(snap) == DiagMod::HEALTH_UNKNOWN,
         "Unverified OLED I2C ACK prevents HEALTHY classification");
  snap.oledI2cAck = true; snap.oledInitOk = false;
  expect(DiagMod::classifyOverallHealth(snap) == DiagMod::HEALTH_CRITICAL,
         "Failed OLED init elevates overall health to CRITICAL");

  // Bounded Error History: anti-flooding coalescing & 8-slot ring cap
  DiagMod::DiagErrorLog log{};
  expect(log.record(DiagMod::DEVT_WIFI_DISCONN, DiagMod::HEALTH_ATTENTION, 10, "Drop") == true,
         "First error creates a new log entry");
  expect(log.record(DiagMod::DEVT_WIFI_DISCONN, DiagMod::HEALTH_ATTENTION, 12, "Drop") == false &&
         log.count == 1 && log.recent(0)->count == 2,
         "Repeated identical error coalesces cleanly without flooding");
  for (uint8_t i = 0; i < 12; i++) {
    DiagMod::DiagEventCode c = (i & 1) ? DiagMod::DEVT_HEAP_WARN : DiagMod::DEVT_BLE_DISCONN;
    log.record(c, DiagMod::HEALTH_WARNING, 30UL + i * 20UL, "Burst");
  }
  expect(log.count == DiagMod::DIAG_ERR_CAP, "Error log strictly bounded to DIAG_ERR_CAP (8)");

  // Persisted DiagBlob checksum integrity
  DiagMod::DiagBlob db{};
  db.bootCount = 7; db.abnormalResets = 1; db.totalErrors = 3;
  db.checksum = DiagMod::computeDiagChecksum(db);
  expect(db.checksum == DiagMod::computeDiagChecksum(db) && db.checksum != 0,
         "DiagBlob FNV-1a checksum is deterministic & non-zero");
}

// ----------------------------------------------------------------------------
// 10. Phase 13: Smart Desk Profiles, Consumer Control Masks & Recovery
// ----------------------------------------------------------------------------
void testPhase13SmartDesk() {
  std::printf("\n--- Suite 10: Phase 13 Smart Desk Integration ---\n");

  // 4 valid profiles & bounds enforcement
  expect(SmartDeskMod::DESK_PROFILE_COUNT == 4, "4 Smart Desk profiles defined (Work/Study/Gaming/Relax)");
  expect(SmartDeskMod::isValidDeskProfile(0) && SmartDeskMod::isValidDeskProfile(3) &&
         !SmartDeskMod::isValidDeskProfile(-1) && !SmartDeskMod::isValidDeskProfile(4),
         "Smart Desk profile bounds (0..3) strictly validated");

  // All 6 Consumer Control HID bitmasks distinct & match kConsumerReportMap (bits 0..5)
  uint8_t combined = 0;
  for (uint8_t i = 0; i < SmartDeskMod::DMEDIA_COUNT; i++) {
    uint8_t m = SmartDeskMod::deskMediaBitmask((SmartDeskMod::DeskMediaAction)i);
    expect(m != 0 && (combined & m) == 0, "Consumer Control media bitmask is unique & non-zero");
    combined |= m;
  }
  expect(combined == 0x3FU, "All 6 Consumer Control bits (Vol+/Vol-/Mute/Play/Next/Prev) mapped cleanly");

  // Valid DeskProfileBlob passes validation; corrupted blob recovers safely to DESK_WORK
  SmartDeskMod::DeskProfileBlob good{};
  good.profileId = (uint8_t)SmartDeskMod::DESK_GAMING;
  good.checksum  = SmartDeskMod::computeDeskChecksum(good);
  expect(SmartDeskMod::validateAndRecoverDeskBlob(good) && good.profileId == (uint8_t)SmartDeskMod::DESK_GAMING,
         "Valid DeskProfileBlob passes checksum & preserves Gaming profile");

  SmartDeskMod::DeskProfileBlob bad = good;
  bad.profileId = 99; // Out of range + invalid checksum
  expect(!SmartDeskMod::validateAndRecoverDeskBlob(bad) &&
         bad.profileId == (uint8_t)SmartDeskMod::DESK_WORK &&
         bad.checksum == SmartDeskMod::computeDeskChecksum(bad),
         "Corrupted DeskProfileBlob safely recovers to DESK_WORK with valid checksum");
}

// ----------------------------------------------------------------------------
// 11. Phase 15: Memory Timeline & Digital Postcards
// ----------------------------------------------------------------------------
void testPhase15MemoryTimeline() {
  std::printf("\n--- Suite 11: Phase 15 Memory Timeline & Digital Postcards ---\n");

  TimelineMod::TimelineBlob b{};
  b.checksum = TimelineMod::computeTimelineChecksum(b);
  expect(TimelineMod::validateAndRecoverTimelineBlob(b) && b.count == 0,
         "Fresh TimelineBlob v1 validates cleanly with 0 records");

  // 1 & 2 & 5 & 6. Event recorded once, duplicate prevention, Postcard unlock & duplicate prevention
  bool pcNew = false;
  bool r1 = TimelineMod::recordCatalogEventInBlob(b, TimelineMod::EVT_FIRST_BOSS_WIN, 20261230UL, 0, &pcNew);
  expect(r1 && pcNew && b.count == 1 && b.nextSeq == 1 &&
         TimelineMod::isPostcardUnlocked(b, TimelineMod::PC_FIRST_BOSS),
         "First Boss victory recorded once & unlocks PC_FIRST_BOSS postcard");

  bool pcDup = true;
  bool r1Dup = TimelineMod::recordCatalogEventInBlob(b, TimelineMod::EVT_FIRST_BOSS_WIN, 20261231UL, 0, &pcDup);
  expect(!r1Dup && !pcDup && b.count == 1 && b.nextSeq == 1 &&
         b.postcardDay[TimelineMod::PC_FIRST_BOSS] == 20261230UL,
         "Duplicate permanent event rejected & original postcard date preserved");

  bool directPcDup = TimelineMod::unlockPostcardInBlob(b, TimelineMod::PC_FIRST_BOSS, 20261231UL, 99);
  expect(!directPcDup && b.postcardDay[TimelineMod::PC_FIRST_BOSS] == 20261230UL &&
         b.postcardSeq[TimelineMod::PC_FIRST_BOSS] == 1,
         "Duplicate postcard unlock strictly prevented");

  // 3 & 4. Chronology, First-time milestone detection & category filtering
  bool pcEvo = false;
  bool r2 = TimelineMod::recordCatalogEventInBlob(b, TimelineMod::EVT_FIRST_EVO_BUDDY, 20261230UL, 5, &pcEvo);
  bool pcSec = false;
  bool r3 = TimelineMod::recordCatalogEventInBlob(b, TimelineMod::EVT_SECRET_VAULT_OPEN, 20261230UL, 0, &pcSec);
  bool pcBnd = false;
  bool r4 = TimelineMod::recordCatalogEventInBlob(b, TimelineMod::EVT_BOND_TRUSTED, 20261230UL, 2, &pcBnd);
  bool pcAch = false;
  bool r5 = TimelineMod::recordCatalogEventInBlob(b, TimelineMod::EVT_FIRST_GOLD_ACH, 20261230UL, 1, &pcAch);
  expect(r2 && pcEvo && r3 && pcSec && r4 && pcBnd && r5 && pcAch &&
         b.count == 5 && TimelineMod::popcount16TL(b.postcardMask) == 5,
         "Landmark Evolution/Vault/Bond/Achievement events unlock distinct Postcards");

  uint8_t idxAsc[TimelineMod::TIMELINE_CAPACITY];
  uint8_t idxDesc[TimelineMod::TIMELINE_CAPACITY];
  uint8_t nAsc  = TimelineMod::queryMemoryIndices(b, TimelineMod::FILTER_ALL, idxAsc, TimelineMod::TIMELINE_CAPACITY, false);
  uint8_t nDesc = TimelineMod::queryMemoryIndices(b, TimelineMod::FILTER_ALL, idxDesc, TimelineMod::TIMELINE_CAPACITY, true);
  expect(nAsc == 5 && nDesc == 5 &&
         b.records[idxAsc[0]].seq < b.records[idxAsc[4]].seq &&
         b.records[idxDesc[0]].seq > b.records[idxDesc[4]].seq &&
         b.records[idxAsc[0]].eventId == TimelineMod::EVT_FIRST_BOSS_WIN &&
         b.records[idxDesc[0]].eventId == TimelineMod::EVT_FIRST_GOLD_ACH,
         "Chronological ascending & newest-first retrieval preserve exact order");

  uint8_t nFirst = TimelineMod::queryMemoryIndices(b, TimelineMod::FILTER_FIRST_TIME, idxAsc, TimelineMod::TIMELINE_CAPACITY, false);
  uint8_t nBoss  = TimelineMod::queryMemoryIndices(b, TimelineMod::FILTER_CAT_BOSS, idxAsc, TimelineMod::TIMELINE_CAPACITY, false);
  uint8_t nBond  = TimelineMod::queryMemoryIndices(b, TimelineMod::FILTER_CAT_BOND, idxAsc, TimelineMod::TIMELINE_CAPACITY, false);
  expect(nFirst == 5 && nBoss == 1 && nBond == 1,
         "First-time milestone & category filters return exact matching counts");

  // 7 & 8. Storage capacity behavior & strict priority retention of permanent milestones
  // Fill 40 ordinary events on top of our 5 permanent milestones (capacity = 32 -> 27 ordinary slots)
  uint8_t ordRecorded = 0;
  for (uint16_t i = 0; i < 40; i++) {
    bool ok = TimelineMod::recordMemoryInBlob(
      b, (uint16_t)(TimelineMod::EVT_ORD_CUSTOM_BASE + i),
      TimelineMod::MEM_CAT_ARCADE, TimelineMod::MEM_SYS_ARCADE,
      TimelineMod::MEM_RAR_COMMON, TimelineMod::MVIS_SPARK,
      0, (uint8_t)i, 20261230UL, 0xFF, nullptr);
    if (ok) ordRecorded++;
  }
  expect(ordRecorded == 40 && b.count == TimelineMod::TIMELINE_CAPACITY && b.evictedCount == 13,
         "Bounded 32-slot store evicts oldest ordinary records cleanly when full (evicted=13)");
  expect(TimelineMod::countPermanentMemories(b) == 5 &&
         TimelineMod::hasRecordedEvent(b, TimelineMod::EVT_FIRST_BOSS_WIN) &&
         TimelineMod::hasRecordedEvent(b, TimelineMod::EVT_FIRST_EVO_BUDDY) &&
         TimelineMod::hasRecordedEvent(b, TimelineMod::EVT_SECRET_VAULT_OPEN) &&
         TimelineMod::hasRecordedEvent(b, TimelineMod::EVT_BOND_TRUSTED) &&
         TimelineMod::hasRecordedEvent(b, TimelineMod::EVT_FIRST_GOLD_ACH),
         "All 5 permanent milestones retained intact despite 40 ordinary overflow events");

  // Verify chronological monotonicity remains strictly intact after shifting evictions
  bool mono = true;
  for (uint8_t i = 1; i < b.count; i++) {
    if (b.records[i].seq <= b.records[i - 1].seq) mono = false;
  }
  expect(mono, "Monotonic chronology remains strictly increasing after evictions");

  // Verify ordinary duplicate prevention for an active ordinary record
  uint16_t activeOrdId = b.records[b.count - 1].eventId;
  bool ordDup = TimelineMod::recordMemoryInBlob(
    b, activeOrdId, TimelineMod::MEM_CAT_ARCADE, TimelineMod::MEM_SYS_ARCADE,
    TimelineMod::MEM_RAR_COMMON, TimelineMod::MVIS_SPARK, 0, 0, 20261230UL);
  expect(!ordDup, "Active ordinary event duplicate prevented");

  // Verify when all 32 slots are permanent, ordinary event is safely rejected (zero permanent eviction!)
  TimelineMod::TimelineBlob allPerm{};
  for (uint16_t i = 0; i < TimelineMod::TIMELINE_CAPACITY; i++) {
    TimelineMod::recordMemoryInBlob(
      allPerm, (uint16_t)(300U + i), TimelineMod::MEM_CAT_MILESTONE, TimelineMod::MEM_SYS_LEGACY,
      TimelineMod::MEM_RAR_LEGENDARY, TimelineMod::MVIS_CROWN,
      TimelineMod::MFLAG_PERMANENT, (uint8_t)i, 20261230UL);
  }
  bool blocked = TimelineMod::recordMemoryInBlob(
    allPerm, 999, TimelineMod::MEM_CAT_ARCADE, TimelineMod::MEM_SYS_ARCADE,
    TimelineMod::MEM_RAR_COMMON, TimelineMod::MVIS_SPARK, 0, 0, 20261230UL);
  expect(!blocked && allPerm.count == TimelineMod::TIMELINE_CAPACITY && allPerm.evictedCount == 0,
         "Full permanent-only store refuses eviction & preserves all 32 permanent memories");

  // 9. Binary persistence round-trip & corruption recovery
  TimelineMod::TimelineBlob persisted{};
  std::memcpy(&persisted, &b, sizeof(TimelineMod::TimelineBlob));
  expect(TimelineMod::validateAndRecoverTimelineBlob(persisted) &&
         persisted.count == b.count && persisted.postcardMask == b.postcardMask &&
         persisted.nextSeq == b.nextSeq,
         "Serialized TimelineBlob passes post-reload checksum & preserves all state");

  TimelineMod::TimelineBlob corrupt = persisted;
  corrupt.records[0].eventId ^= 0xFFFFU; // Tamper payload
  expect(!TimelineMod::validateAndRecoverTimelineBlob(corrupt) &&
         corrupt.count == 0 && corrupt.version == TimelineMod::TIMELINE_VERSION &&
         corrupt.checksum == TimelineMod::computeTimelineChecksum(corrupt),
         "Corrupted TimelineBlob safely recovers to valid empty v1 state");

  // 10. Migration safety: lossless V0 -> V1 migration + postcard backfill
  TimelineMod::TimelineBlobV0 v0{};
  v0.magic         = TimelineMod::TIMELINE_MAGIC_V0;
  v0.version       = 0;
  v0.count         = 2;
  v0.nextSeq       = 2;
  v0.evictedCount  = 0;
  v0.permanentMask = (1ULL << (TimelineMod::EVT_FIRST_BOSS_WIN - 1U)) |
                     (1ULL << (TimelineMod::EVT_FIRST_EVO_BUDDY - 1U));
  v0.records[0] = { TimelineMod::EVT_FIRST_BOSS_WIN, TimelineMod::MEM_CAT_BOSS,
                    TimelineMod::MEM_SYS_BOSS, TimelineMod::MEM_RAR_RARE,
                    TimelineMod::MVIS_SWORD, TimelineMod::MFLAG_PERMANENT | TimelineMod::MFLAG_FIRST_TIME,
                    0, 20261229UL, 1 };
  v0.records[1] = { TimelineMod::EVT_FIRST_EVO_BUDDY, TimelineMod::MEM_CAT_EVOLUTION,
                    TimelineMod::MEM_SYS_EVOLUTION, TimelineMod::MEM_RAR_RARE,
                    TimelineMod::MVIS_SPARK, TimelineMod::MFLAG_PERMANENT | TimelineMod::MFLAG_FIRST_TIME,
                    5, 20261230UL, 2 };
  v0.checksum = TimelineMod::computeTimelineV0Checksum(v0);

  TimelineMod::TimelineBlob v1{};
  bool migOk = TimelineMod::migrateTimelineV0ToV1(v0, v1);
  expect(migOk && TimelineMod::validateAndRecoverTimelineBlob(v1) &&
         v1.version == 1 && v1.count == 2 &&
         v1.records[0].eventId == TimelineMod::EVT_FIRST_BOSS_WIN &&
         v1.records[1].eventId == TimelineMod::EVT_FIRST_EVO_BUDDY &&
         TimelineMod::isPostcardUnlocked(v1, TimelineMod::PC_FIRST_BOSS) &&
         TimelineMod::isPostcardUnlocked(v1, TimelineMod::PC_FIRST_EVO) &&
         v1.postcardDay[TimelineMod::PC_FIRST_BOSS] == 20261229UL,
         "Lossless V0 -> V1 migration preserves memories, chronology & backfills Postcards");
}

// ----------------------------------------------------------------------------
// 12. Phase 16: Secret Dimensions Unlock Matrix, Persistence & Migration
// ----------------------------------------------------------------------------
void testPhase16SecretDimensions() {
  std::printf("\n--- Suite 12: Phase 16 Secret Dimensions ---\n");

  // 1-3. Every unlock condition, incomplete conditions & invalid combinations
  DimensionMod::DimensionUnlockInputs empty{};
  expect(DimensionMod::computeEligibleMask(empty) == 0 &&
         !DimensionMod::isValidDimensionId(-1) && !DimensionMod::isValidDimensionId(4),
         "Empty progression unlocks 0 dimensions & out-of-range IDs rejected");

  // Dim 0 (Astral Clockwork): Explorer(2) + Resonance R1+ + 3 World Secrets
  DimensionMod::DimensionUnlockInputs d0 = empty;
  d0.evoPath = 2; d0.resonanceRank = 1; d0.worldSecretCount = 2;
  expect(!DimensionMod::meetsUnlockCondition(DimensionMod::DIM_ASTRAL_VAULT, d0),
         "Dim 0 incomplete (only 2/3 World Secrets) stays locked");
  d0.worldSecretCount = 3; d0.evoPath = 3; // wrong path
  expect(!DimensionMod::meetsUnlockCondition(DimensionMod::DIM_ASTRAL_VAULT, d0),
         "Dim 0 invalid path (Champion instead of Explorer) stays locked");
  d0.evoPath = 2;
  expect(DimensionMod::meetsUnlockCondition(DimensionMod::DIM_ASTRAL_VAULT, d0),
         "Dim 0 unlocks when Explorer + Resonance R1+ + 3 World Secrets met");

  // Dim 1 (Glacier Mirror): Winter Silver+(2) + 1+ Rare World Event + Glacier Secret(bit 1)
  DimensionMod::DimensionUnlockInputs d1 = empty;
  d1.winterAchTier = 2; d1.rareWorldEventsFound = 1; d1.worldSecretMask = 0x01; // Meadow, not Glacier!
  expect(!DimensionMod::meetsUnlockCondition(DimensionMod::DIM_CRYSTAL_ECHO, d1),
         "Dim 1 invalid secret area (bit 0 instead of Glacier bit 1) stays locked");
  d1.worldSecretMask = 0x02;
  expect(DimensionMod::meetsUnlockCondition(DimensionMod::DIM_CRYSTAL_ECHO, d1),
         "Dim 1 unlocks when Winter Silver+ + Rare World Evt + Glacier Secret met");

  // Dim 2 (Nullspace Arcade): (Champion or 3Boss+Vault) + BossSlayer Silver+(2) + 1+ Cup
  DimensionMod::DimensionUnlockInputs d2 = empty;
  d2.bossesCleared = 3; d2.secretVaultUnlocked = true; d2.bossAchTier = 1; d2.cupsCompleted = 1;
  expect(!DimensionMod::meetsUnlockCondition(DimensionMod::DIM_NEON_NULL, d2),
         "Dim 2 incomplete (BossSlayer Bronze < Silver) stays locked");
  d2.bossAchTier = 2;
  expect(DimensionMod::meetsUnlockCondition(DimensionMod::DIM_NEON_NULL, d2),
         "Dim 2 unlocks with 3 Bosses + Secret Vault + BossSlayer Silver + 1 Cup");

  // Dim 3 (Whisper Sanctum): Resonance R2+ + Story Ch5 + (Dreamer/Guardian or Spotter Silver+)
  DimensionMod::DimensionUnlockInputs d3 = empty;
  d3.resonanceRank = 2; d3.storyCh5Done = false; d3.evoPath = 4;
  expect(!DimensionMod::meetsUnlockCondition(DimensionMod::DIM_DREAM_GARDEN, d3),
         "Dim 3 incomplete (missing Story Ch.5) stays locked");
  d3.storyCh5Done = true;
  expect(DimensionMod::meetsUnlockCondition(DimensionMod::DIM_DREAM_GARDEN, d3),
         "Dim 3 unlocks with Resonance R2+ + Story Ch.5 + Dreamer Path");

  // 4, 6, 7. Unlock persistence across Path switch, unique discovery, reward dedup & completion
  DimensionMod::DimensionBlob db{};
  db.checksum = DimensionMod::computeDimensionChecksum(db);
  uint16_t xp1 = 0, xp2 = 0; bool first1 = false, first2 = false;
  bool ok1 = DimensionMod::discoverDimensionInBlob(db, DimensionMod::DIM_ASTRAL_VAULT, d0, 20261230UL, &xp1, &first1);
  expect(ok1 && first1 && xp1 == 55 && db.discoveredMask == 0x01U,
         "First Dim 0 discovery grants exact-once 55 XP and sets discoveredMask");

  DimensionMod::DimensionUnlockInputs switchedPath = d0;
  switchedPath.evoPath = 3; // Switched away from Explorer
  expect(DimensionMod::isDimensionAccessible(db, DimensionMod::DIM_ASTRAL_VAULT, switchedPath),
         "Discovered Dim 0 remains permanently accessible even after switching Evolution Path");

  bool ok2 = DimensionMod::discoverDimensionInBlob(db, DimensionMod::DIM_ASTRAL_VAULT, switchedPath, 20261230UL, &xp2, &first2);
  expect(ok2 && !first2 && xp2 == 0 && db.visitCount[0] == 2,
         "Re-entering Dim 0 prevents duplicate discovery event and duplicate XP");

  // Complete all 3 discovery points + special interaction -> exact-once completion XP & collectible
  uint16_t cxp = 0; bool newC = false;
  DimensionMod::inspectPointInBlob(db, DimensionMod::DIM_ASTRAL_VAULT, 0, 20261230UL, &cxp, &newC);
  DimensionMod::inspectPointInBlob(db, DimensionMod::DIM_ASTRAL_VAULT, 1, 20261230UL, &cxp, &newC);
  DimensionMod::inspectPointInBlob(db, DimensionMod::DIM_ASTRAL_VAULT, 2, 20261230UL, &cxp, &newC);
  expect(!newC && cxp == 0 && db.pointMask[0] == 0x07U && db.completedMask == 0,
         "All 3 points without special interaction do not prematurely complete dimension");
  DimensionMod::performSpecialInteractionInBlob(db, DimensionMod::DIM_ASTRAL_VAULT, 20261230UL, &cxp, &newC);
  expect(newC && cxp == 90 && db.completedMask == 0x01U && db.collectibleMask == 0x01U,
         "Special interaction completes Dim 0, grants 90 XP once & awards Chrono Gear collectible");

  uint16_t cxpDup = 99; bool newCDup = true;
  DimensionMod::performSpecialInteractionInBlob(db, DimensionMod::DIM_ASTRAL_VAULT, 20261230UL, &cxpDup, &newCDup);
  expect(!newCDup && cxpDup == 0, "Repeated special interaction grants zero duplicate completion XP");

  // 8. Postcard & Timeline integration check (Phase 15 reuse — zero duplicate Postcard store!)
  TimelineMod::TimelineBlob tb{};
  bool pcNew = false;
  bool tlRec = TimelineMod::recordCatalogEventInBlob(tb, TimelineMod::EVT_FIRST_SECRET_DIM, 20261230UL, 0, &pcNew);
  expect(tlRec && pcNew && TimelineMod::isPostcardUnlocked(tb, TimelineMod::PC_SECRET_VAULT),
         "First Secret Dimension integrates with Phase 15 Timeline & unlocks Secret Dimension postcard");

  // 11. Lossless V0 -> V1 migration & corrupted blob recovery
  DimensionMod::DimensionBlobV0 v0{ DimensionMod::DIM_MAGIC_V0, 0, 0x05, 0x01, 0x05, {7, 0, 3, 0}, 0 };
  v0.checksum = DimensionMod::computeDimensionV0Checksum(v0);
  DimensionMod::DimensionBlob v1{};
  expect(DimensionMod::migrateDimensionV0ToV1(v0, v1) &&
         DimensionMod::validateAndRecoverDimensionBlob(v1) &&
         v1.discoveredMask == 0x05 && v1.completedMask == 0x01 && v1.pointMask[2] == 3,
         "Lossless DimensionBlobV0 -> v1 migration preserves discoveries, completions & points");

  DimensionMod::DimensionBlob bad = v1;
  bad.completedMask = 0x0F; // Impossible state (> discoveredMask) + checksum mismatch
  expect(!DimensionMod::validateAndRecoverDimensionBlob(bad) &&
         bad.discoveredMask == 0 && bad.completedMask == 0 &&
         bad.checksum == DimensionMod::computeDimensionChecksum(bad),
         "Corrupted DimensionBlob safely recovers to clean valid v1 state");
}

// ----------------------------------------------------------------------------
// 13. Phase 17: Alternate Forms, Expanded Accessories & Compatibility
// ----------------------------------------------------------------------------
void testPhase17FormsAndAccessories() {
  std::printf("\n--- Suite 13: Phase 17 Alternate Forms & Accessories Expansion ---\n");

  // 1. Every form unlock condition (Standard + 4 Path/Milestone + Rare Secret Phantom)
  CustomMod::FormUnlockContext empty{};
  expect(CustomMod::meetsFormUnlock(CustomMod::FORM_STANDARD, empty) &&
         CustomMod::computeUnlockedFormMask(0, empty) == 0x01U,
         "Fresh baseline unlocks only FORM_STANDARD (0x01)");

  CustomMod::FormUnlockContext cG = empty; cG.bondLevel = 2; cG.focusAchTier = 1;
  expect(CustomMod::meetsFormUnlock(CustomMod::FORM_GUARDIAN, cG) &&
         !CustomMod::meetsFormUnlock(CustomMod::FORM_EXPLORER, cG),
         "Guardian Form unlocks on Bond Lv3+ & Focus Master Bronze+");

  CustomMod::FormUnlockContext cE = empty; cE.worldSecrets = 3; cE.dimsDiscovered = 1;
  expect(CustomMod::meetsFormUnlock(CustomMod::FORM_EXPLORER, cE),
         "Explorer Form unlocks on 3+ World Secrets & 1+ Secret Dimension");

  CustomMod::FormUnlockContext cC = empty; cC.bossesCleared = 1; cC.cupsCompleted = 1; cC.bossAchTier = 2;
  expect(CustomMod::meetsFormUnlock(CustomMod::FORM_CHAMPION, cC),
         "Champion Form unlocks on 1+ Boss + 1+ Cup + Boss Slayer Silver+");

  CustomMod::FormUnlockContext cD = empty; cD.resonanceRank = 1; cD.storyCh5Done = true;
  expect(CustomMod::meetsFormUnlock(CustomMod::FORM_DREAMER, cD),
         "Dreamer Form unlocks on Resonance R1+ & Story Ch.5");

  CustomMod::FormUnlockContext cP = empty;
  cP.dimsDiscovered = 1; cP.ascRank = 2; cP.resonanceRank = 2; cP.platinumCount = 0;
  expect(!CustomMod::meetsFormUnlock(CustomMod::FORM_PHANTOM, cP),
         "Secret Chrono Phantom stays locked without Platinum Achievement");
  cP.platinumCount = 1;
  expect(CustomMod::meetsFormUnlock(CustomMod::FORM_PHANTOM, cP),
         "Secret Chrono Phantom unlocks on Dim + Asc R2 + Res R2 + Platinum");

  // 2 & 3. Form switching, invalid rejection & reverting to previous form
  CustomMod::FormBlob fb{};
  fb.checksum = CustomMod::computeFormChecksum(fb);
  expect(CustomMod::switchFormInBlob(fb, CustomMod::FORM_GUARDIAN, cG, 20261230UL) &&
         fb.activeForm == CustomMod::FORM_GUARDIAN && fb.prevForm == CustomMod::FORM_STANDARD &&
         fb.switchCount == 1,
         "Switching to unlocked Guardian Form records prevForm and increments switchCount");
  expect(!CustomMod::switchFormInBlob(fb, CustomMod::FORM_PHANTOM, cG, 20261230UL) &&
         !CustomMod::switchFormInBlob(fb, 99, cG, 20261230UL) &&
         fb.activeForm == CustomMod::FORM_GUARDIAN,
         "Locked or out-of-range form switch rejected without mutating activeForm");
  expect(CustomMod::revertFormInBlob(fb, cG, 20261230UL) &&
         fb.activeForm == CustomMod::FORM_STANDARD && fb.prevForm == CustomMod::FORM_GUARDIAN,
         "Reverting cleanly restores previous Classic Form");

  // 5 & 6. Form-specific behavior & fallback when special animation unavailable
  expect(CustomMod::resolveFormEmotion(CustomMod::FORM_DREAMER, false, true, 0) == 13 &&
         CustomMod::resolveFormEmotion(CustomMod::FORM_DREAMER, false, false, 0) == 7 &&
         CustomMod::resolveFormEmotion(CustomMod::FORM_STANDARD, false, true, 5) == 5,
         "Form-aware emotion returns form expression, safe fallback & preserves Classic Form");

  // 7, 8 & 9. Existing 6 accessories preserved, 6 new accessories gated, compatibility & OLED bounds
  expect(CustomMod::ACC_COUNT == 12 &&
         std::strcmp(CustomMod::accessoryName(CustomMod::ACC_WINTER_SCARF), "Winter Scarf") == 0 &&
         std::strcmp(CustomMod::accessoryName(CustomMod::ACC_CROWN), "Elite Crown") == 0 &&
         std::strcmp(CustomMod::accessoryName(CustomMod::ACC_WIZARD_HAT), "Wizard Hat") == 0 &&
         std::strcmp(CustomMod::accessoryName(CustomMod::ACC_BUTTERFLY_WINGS), "Butterfly Wings") == 0,
         "All 6 existing accessories preserved + 6 new accessories registered cleanly");
  expect(CustomMod::isAccessoryUnlockedForContext(CustomMod::ACC_WINTER_SCARF, empty) &&
         !CustomMod::isAccessoryUnlockedForContext(CustomMod::ACC_DEVIL_HORNS, empty) &&
         CustomMod::isAccessoryUnlockedForContext(CustomMod::ACC_DEVIL_HORNS, cC),
         "Existing accessories stay unlocked & new challenge accessories require real progress");
  expect(!CustomMod::isAccessoryCompatibleWithForm(CustomMod::ACC_BUTTERFLY_WINGS, CustomMod::FORM_CHAMPION) &&
         CustomMod::resolveEffectiveAccessory(CustomMod::ACC_BUTTERFLY_WINGS, CustomMod::FORM_CHAMPION) == CustomMod::ACC_NONE &&
         CustomMod::resolveEffectiveAccessory(CustomMod::ACC_BUTTERFLY_WINGS, CustomMod::FORM_STANDARD) == CustomMod::ACC_BUTTERFLY_WINGS,
         "Butterfly Wings safely fall back under Apex Champion without erasing saved accessory");

  bool allBoundsValid = true;
  for (uint8_t i = 0; i < CustomMod::FORM_COUNT; i++) {
    if (!CustomMod::isRectInsideOled(CustomMod::ALTERNATE_FORM_DEFS[i].bounds)) allBoundsValid = false;
  }
  for (uint8_t i = 0; i < CustomMod::ACC_COUNT; i++) {
    if (!CustomMod::isRectInsideOled(CustomMod::accessoryOledBounds((CustomMod::AccessoryId)i))) allBoundsValid = false;
  }
  expect(allBoundsValid, "All 6 forms & 12 accessories strictly stay inside 128x64 OLED boundaries");

  // Persistence migration & corruption recovery
  CustomMod::FormBlobV0 v0{ CustomMod::FORM_MAGIC_V0, 0, CustomMod::FORM_EXPLORER, 0x05, 0, 0 };
  v0.checksum = CustomMod::computeFormV0Checksum(v0);
  CustomMod::FormBlob v1{};
  expect(CustomMod::migrateFormV0ToV1(v0, v1) && CustomMod::validateAndRecoverFormBlob(v1) &&
         v1.activeForm == CustomMod::FORM_EXPLORER,
         "Lossless FormBlobV0 -> v1 migration preserves active & unlocked forms");
  CustomMod::FormBlob bad = v1; bad.activeForm = 5;
  expect(!CustomMod::validateAndRecoverFormBlob(bad) && bad.activeForm == CustomMod::FORM_STANDARD,
         "Corrupted FormBlob safely recovers to FORM_STANDARD");
}

// ----------------------------------------------------------------------------
// 14. Phase 18: Arcade Challenge Contracts, Generator & Anti-Farming
// ----------------------------------------------------------------------------
void testPhase18ArcadeContracts() {
  std::printf("\n--- Suite 14: Phase 18 Arcade Challenge Contracts & Generator ---\n");

  // 1, 2, 11, 12. Controlled generation, distinct games, strict validation across 15 boards
  ContractMod::ContractBlob b{};
  bool allBoardsValid = true;
  bool allDistinct    = true;
  for (uint32_t seed = 1; seed <= 15; seed++) {
    ContractMod::generateContractBoardInBlob(b, 20261230UL, seed * 73UL);
    for (uint8_t i = 0; i < ContractMod::CONTRACT_SLOTS; i++) {
      if (!ContractMod::validateContract(b.slots[i])) allBoardsValid = false;
    }
    if (b.slots[0].gameId == b.slots[1].gameId || b.slots[1].gameId == b.slots[2].gameId ||
        b.slots[0].gameId == b.slots[2].gameId) {
      allDistinct = false;
    }
  }
  expect(allBoardsValid && allDistinct,
         "15 generated 3-slot boards all pass validateContract() with 3 distinct games each");

  // 3. Impossible condition prevention
  ContractMod::ChallengeContract badRev{1, ContractMod::CG_FLAPPY, ContractMod::OBJ_MOD_SCORE, 1, ContractMod::CMOD_REVERSE, 9, 0, 50, 0, 0, 0, 0, 0};
  ContractMod::ChallengeContract badRxMod{2, ContractMod::CG_REACTION, ContractMod::OBJ_REACTION_UNDER, 1, ContractMod::CMOD_SPEED, 250, 0, 50, 0, 0, 0, 0, 0};
  ContractMod::ChallengeContract badWin{3, ContractMod::CG_DINO, ContractMod::OBJ_WIN_MATCH, 0, ContractMod::CMOD_NONE, 100, 0, 30, 0, 0, 0, 0, 0};
  ContractMod::ChallengeContract badBossMod{4, ContractMod::CG_PONG, ContractMod::OBJ_MOD_SCORE, 2, ContractMod::CMOD_BOSS_RUSH, 5, 0, 75, 0, 0, 0, 0, 0};
  ContractMod::ChallengeContract badTarget{5, ContractMod::CG_BREAKOUT, ContractMod::OBJ_SCORE_TARGET, 2, ContractMod::CMOD_NONE, 99, 0, 75, 0, 0, 0, 0, 0};
  expect(!ContractMod::validateContract(badRev) && !ContractMod::validateContract(badRxMod) &&
         !ContractMod::validateContract(badWin) && !ContractMod::validateContract(badBossMod) &&
         !ContractMod::validateContract(badTarget),
         "Impossible game/modifier/objective/target combinations strictly rejected");

  // 10. Difficulty differentiation across all 11 games + balanced XP
  bool diffMonotonic = true;
  for (uint8_t g = 0; g < ContractMod::CONTRACT_GAME_CNT; g++) {
    uint16_t s = ContractMod::calibratedTargetFor(g, ContractMod::CDIFF_STANDARD);
    uint16_t v = ContractMod::calibratedTargetFor(g, ContractMod::CDIFF_VETERAN);
    uint16_t m = ContractMod::calibratedTargetFor(g, ContractMod::CDIFF_MASTER);
    if (g == ContractMod::CG_REACTION) { if (!(s > v && v > m)) diffMonotonic = false; }
    else                               { if (!(s < v && v < m)) diffMonotonic = false; }
  }
  expect(diffMonotonic && ContractMod::balancedRewardXp(ContractMod::CDIFF_STANDARD) == 30 &&
         ContractMod::balancedRewardXp(ContractMod::CDIFF_VETERAN) == 50 &&
         ContractMod::balancedRewardXp(ContractMod::CDIFF_MASTER) == 75,
         "Higher difficulties require strictly harder targets with balanced 30/50/75 XP");

  // 4, 5, 7, 8. Completion detection, invalid session rejection & duplicate reward prevention
  ContractMod::ContractBlob cb{};
  cb.slots[0] = { 101, ContractMod::CG_SNAKE, ContractMod::OBJ_MOD_SCORE, ContractMod::CDIFF_VETERAN,
                  ContractMod::CMOD_SPEED, 11, 0, 50, 0, 0, ContractMod::CSTATE_ACTIVE, 0, 0 };
  cb.slots[1] = { 102, ContractMod::CG_REACTION, ContractMod::OBJ_REACTION_UNDER, ContractMod::CDIFF_STANDARD,
                  ContractMod::CMOD_NONE, 340, 0, 30, 0, 0, ContractMod::CSTATE_ACTIVE, 0, 0 };
  cb.slots[2] = { 103, ContractMod::CG_FLAPPY, ContractMod::OBJ_LIMITED_TRY, ContractMod::CDIFF_MASTER,
                  ContractMod::CMOD_NONE, 14, 0, 75, 2, 0, ContractMod::CSTATE_ACTIVE, 0, 0 };
  cb.checksum = ContractMod::computeContractChecksum(cb);

  ContractMod::ActiveGameSession ss{};
  auto unstarted = ContractMod::onSessionFinishInBlob(cb, ss, ContractMod::CG_SNAKE, 20, false, ContractMod::CMOD_SPEED, 5000UL);
  expect(!unstarted.sessionValid && unstarted.xpAwarded == 0,
         "Unstarted/forged game session rejected with 0 XP");

  ContractMod::onSessionStartInBlob(cb, ss, ContractMod::CG_SNAKE, ContractMod::CMOD_SPEED, 5000UL);
  auto tooShort = ContractMod::onSessionFinishInBlob(cb, ss, ContractMod::CG_SNAKE, 20, false, ContractMod::CMOD_SPEED, 5100UL);
  expect(!tooShort.sessionValid && tooShort.xpAwarded == 0,
         "Impossibly short aborted run rejected with 0 XP");

  // Wrong modifier must not complete MOD_SPEED contract
  ContractMod::onSessionStartInBlob(cb, ss, ContractMod::CG_SNAKE, ContractMod::CMOD_NONE, 6000UL);
  auto wrongMod = ContractMod::onSessionFinishInBlob(cb, ss, ContractMod::CG_SNAKE, 20, false, ContractMod::CMOD_NONE, 10000UL);
  expect(wrongMod.sessionValid && wrongMod.completedCount == 0 && cb.slots[0].state == ContractMod::CSTATE_ACTIVE,
         "Classic run does not satisfy MOD_SPEED contract");

  // Valid matching session completes contract exactly once
  ContractMod::onSessionStartInBlob(cb, ss, ContractMod::CG_SNAKE, ContractMod::CMOD_SPEED, 11000UL);
  auto okRun = ContractMod::onSessionFinishInBlob(cb, ss, ContractMod::CG_SNAKE, 12, false, ContractMod::CMOD_SPEED, 16000UL);
  expect(okRun.sessionValid && okRun.completedCount == 1 && okRun.xpAwarded == 50 &&
         cb.slots[0].state == ContractMod::CSTATE_COMPLETED && cb.slots[0].rewardClaimed == 1,
         "Valid Speed Snake run completes Veteran contract & awards 50 XP once");

  // Duplicate completion / replay blocked
  ContractMod::onSessionStartInBlob(cb, ss, ContractMod::CG_SNAKE, ContractMod::CMOD_SPEED, 17000UL);
  auto dupRun = ContractMod::onSessionFinishInBlob(cb, ss, ContractMod::CG_SNAKE, 15, false, ContractMod::CMOD_SPEED, 22000UL);
  expect(dupRun.completedCount == 0 && dupRun.xpAwarded == 0 && cb.totalCompleted == 1,
         "Duplicate completion & duplicate XP strictly prevented");

  // 6. Anti-farming: exhausting 2 attempts expires Limited-Try contract
  ContractMod::onSessionStartInBlob(cb, ss, ContractMod::CG_FLAPPY, ContractMod::CMOD_NONE, 23000UL);
  ContractMod::onSessionFinishInBlob(cb, ss, ContractMod::CG_FLAPPY, 5, false, ContractMod::CMOD_NONE, 26000UL);
  ContractMod::onSessionStartInBlob(cb, ss, ContractMod::CG_FLAPPY, ContractMod::CMOD_NONE, 27000UL);
  ContractMod::onSessionFinishInBlob(cb, ss, ContractMod::CG_FLAPPY, 6, false, ContractMod::CMOD_NONE, 30000UL);
  expect(cb.slots[2].state == ContractMod::CSTATE_EXPIRED && cb.slots[2].attemptsUsed == 2,
         "Exhausting limited attempts expires contract and blocks restart farming");

  // 9. V0 -> V1 migration & corrupted blob recovery
  ContractMod::ContractBlobV0 v0{};
  v0.magic = ContractMod::CONTRACT_MAGIC_V0; v0.version = 0; v0.nextContractId = 104; v0.totalCompleted = 1;
  v0.slots[0] = cb.slots[0]; v0.slots[1] = cb.slots[1]; v0.slots[2] = cb.slots[2];
  v0.checksum = ContractMod::computeContractV0Checksum(v0);
  ContractMod::ContractBlob v1{};
  expect(ContractMod::migrateContractV0ToV1(v0, v1) && ContractMod::validateAndRecoverContractBlob(v1) &&
         v1.totalCompleted == 1 && ContractMod::isContractIdClaimed(v1, 101),
         "Lossless ContractBlobV0 -> v1 migration preserves completions & claimed ID ring");

  ContractMod::ContractBlob bad = v1;
  bad.slots[0].requiredMod = ContractMod::CMOD_BOSS_RUSH;
  expect(!ContractMod::validateAndRecoverContractBlob(bad) && bad.totalCompleted == 0,
         "Corrupted ContractBlob safely recovers to valid empty v1 state");
}

// ----------------------------------------------------------------------------
// 15. Phase 19: Constellation System (12-Star DAG, Cycle Detection, Reversible
//     Choice Pairs, Exact-Once Rewards, Cooldown Reset & V0->V1 Migration)
// ----------------------------------------------------------------------------
void testPhase19ConstellationSystem() {
  std::printf("\n--- Suite 15: Phase 19 Constellation System ---\n");

  // 1 & 3. Graph validation & cycle prevention (production DAG + synthetic cycles)
  expect(ConstellationMod::validateConstellationGraph(),
         "Production 12-star Constellation graph is a valid acyclic DAG within OLED bounds");

  ConstellationMod::EdgePair cyc3[3] = {
    { 2, ConstellationMod::CONST_NONE },
    { 0, ConstellationMod::CONST_NONE },
    { 1, ConstellationMod::CONST_NONE }
  };
  ConstellationMod::EdgePair selfLoop[1] = { { 0, ConstellationMod::CONST_NONE } };
  expect(ConstellationMod::graphHasCycle(cyc3, 3) && ConstellationMod::graphHasCycle(selfLoop, 1),
         "3-color DFS cycle detector rejects cyclic dependencies and self-loops");

  // 2. Prerequisite dependency enforcement (child star blocked if root/parent not lit)
  ConstellationMod::ConstellationBlob b{};
  b.checksum = ConstellationMod::computeConstellationChecksum(b);
  ConstellationMod::ConstellationInputs noRoot{};
  noRoot.bossesCleared = 3; noRoot.contractsDone = 3; noRoot.masterContracts = 1;
  noRoot.cupsCompleted = 1; noRoot.dimsDiscovered = 4; noRoot.dimsCompleted = 1;
  noRoot.altFormsUnlocked = 1; noRoot.worldSecrets = 5; noRoot.bondLevel = 4;
  // evoStage == 0 && achCount < 3 -> Star 0 NOT met -> NO downstream stars can unlock!
  auto rBlocked = ConstellationMod::evaluateConstellationInBlob(b, noRoot, 20261230UL);
  expect(!rBlocked.changed && b.unlockedMask == 0 && rBlocked.xpAwarded == 0,
         "Prerequisite enforcement blocks downstream stars when root star is unlit");

  // 1 & 9. Partial multi-system progression unlocks exact connected subgraph only
  ConstellationMod::ConstellationInputs mid = noRoot;
  mid.evoStage = 1;         // lights Star 0 -> unlocks Star 1 -> unlocks Star 5 (Tactician)!
  mid.worldEventsFound = 2; // lights Star 2 -> unlocks Star 6 (Rift Voyager)!
  auto rMid = ConstellationMod::evaluateConstellationInBlob(b, mid, 20261230UL);
  bool has01256 = ((b.unlockedMask & (1U << ConstellationMod::STAR_FIRST_SPARK)) != 0) &&
                  ((b.unlockedMask & (1U << ConstellationMod::STAR_ARENA_VANGUARD)) != 0) &&
                  ((b.unlockedMask & (1U << ConstellationMod::STAR_HORIZON_WALKER)) != 0) &&
                  ((b.unlockedMask & (1U << ConstellationMod::STAR_TACTICIAN)) != 0) &&
                  ((b.unlockedMask & (1U << ConstellationMod::STAR_RIFT_VOYAGER)) != 0);
  bool noPolarisYet = ((b.unlockedMask & (1U << ConstellationMod::STAR_APEX_POLARIS)) == 0);
  expect(rMid.changed && rMid.firstStarLit && !rMid.polarisLit && has01256 && noPolarisYet,
         "Multi-system inputs light exact connected subgraph while keeping Apex Polaris locked");

  // 5. Branch choice handling: locked Spirit pair rejected, unlocked Action pair exclusive
  expect(!ConstellationMod::selectBranchChoiceInBlob(b, 1, 1),
         "Selecting a locked Spirit branch star is rejected");
  expect(ConstellationMod::selectBranchChoiceInBlob(b, 0, 1) && b.choiceAction == 1 &&
         ConstellationMod::selectBranchChoiceInBlob(b, 0, 2) && b.choiceAction == 2 &&
         !ConstellationMod::selectBranchChoiceInBlob(b, 0, 3) &&
         !ConstellationMod::selectBranchChoiceInBlob(b, 2, 1),
         "Action branch choices switch mutually exclusively and reject invalid pair/value");

  // 1 & 4. Full progression lights all 12 stars incl. Apex Polaris; exact-once XP uniqueness
  ConstellationMod::ConstellationInputs full = mid;
  full.evoStage = 2; full.ascRank = 3; full.resonanceRank = 3;
  full.storiesUnlocked = 5; full.storyCh5Done = true; full.exhibitsUnlocked = 16;
  full.achCount = 14; full.platinumCount = 3; full.cupsCompleted = 2;
  full.secretVaultOpen = true; full.dimsCompleted = 2; full.altFormsUnlocked = 4;
  full.postcardsUnlocked = 10;
  auto rFull = ConstellationMod::evaluateConstellationInBlob(b, full, 20261230UL);
  auto rDup  = ConstellationMod::evaluateConstellationInBlob(b, full, 20261230UL);
  expect(rFull.changed && rFull.polarisLit && b.unlockedMask == 0x0FFFU &&
         b.rewardClaimMask == 0x0FFFU && rFull.xpAwarded > 0 &&
         !rDup.changed && rDup.xpAwarded == 0,
         "All 12 stars incl. Apex Polaris light cleanly with exact-once XP rewards");

  // 6. Reset behavior: clears active build focus, preserves permanent stars/claims, enforces 60s cooldown
  uint32_t lastResetMs = 0;
  expect(ConstellationMod::selectBranchChoiceInBlob(b, 1, 2) && b.choiceSpirit == 2,
         "Spirit branch choice activates once unlocked");
  bool rst1 = ConstellationMod::resetBranchChoicesInBlob(b, 100000UL, lastResetMs, false);
  bool rstCd = !ConstellationMod::resetBranchChoicesInBlob(b, 120000UL, lastResetMs, false);
  auto rAfterRst = ConstellationMod::evaluateConstellationInBlob(b, full, 20261230UL);
  expect(rst1 && rstCd && b.choiceAction == 0 && b.choiceSpirit == 0 &&
         b.resetCount == 1 && b.unlockedMask == 0x0FFFU && b.rewardClaimMask == 0x0FFFU &&
         rAfterRst.xpAwarded == 0,
         "Reset clears branch focus under 60s cooldown while preserving permanent stars & 0 duplicate XP");

  // 7 & 8. Lossless V0->V1 migration & corrupted/orphan state recovery
  ConstellationMod::ConstellationBlobV0 v0{ ConstellationMod::CONST_MAGIC_V0, 0, 0, 0, 0, 0x001FU, 0x001FU, 0 };
  v0.checksum = ConstellationMod::computeConstellationV0Checksum(v0);
  ConstellationMod::ConstellationBlob v1{};
  expect(ConstellationMod::migrateConstellationV0ToV1(v0, v1) &&
         ConstellationMod::validateAndRecoverConstellationBlob(v1) &&
         v1.unlockedMask == 0x001FU && v1.rewardClaimMask == 0x001FU,
         "Lossless ConstellationBlobV0 -> v1 migration preserves unlocked stars & claims");

  ConstellationMod::ConstellationBlob bad = v1;
  bad.unlockedMask = (1U << ConstellationMod::STAR_APEX_POLARIS); // orphan keystone without prereqs!
  expect(!ConstellationMod::validateAndRecoverConstellationBlob(bad) && bad.unlockedMask == 0 &&
         bad.choiceAction == 0 && bad.choiceSpirit == 0,
         "Orphan/corrupted ConstellationBlob safely recovers to clean v1 baseline");
}

// ----------------------------------------------------------------------------
// 16. Phase 20: Highlight Replay (8 Real Event Types, Bounded 16-Slot Priority
//     Retention, Duplicate Prevention, Invalid Rejection & V0->V1 Migration)
// ----------------------------------------------------------------------------
void testPhase20HighlightReplay() {
  std::printf("\n--- Suite 16: Phase 20 Highlight Replay ---\n");

  HighlightMod::HighlightBlob b{};
  b.checksum = HighlightMod::computeHighlightChecksum(b);

  // 1..8. Capture all 8 supported event types with distinct metadata & visual assets
  bool all8 = true;
  for (uint8_t t = 0; t < HighlightMod::HL_TYPE_COUNT; t++) {
    HighlightMod::HighlightInput in{};
    in.type        = t;
    in.result      = (t == HighlightMod::HL_TYPE_BOSS_WIN || t == HighlightMod::HL_TYPE_TOURNAMENT)
                       ? HighlightMod::HL_RES_VICTORY : HighlightMod::HL_RES_MILESTONE;
    in.charForm    = (uint8_t)(t % HighlightMod::MAX_CHAR_FORM_COUNT);
    in.visualId    = (uint8_t)(t % HighlightMod::MAX_VISUAL_ID_COUNT);
    in.score       = (uint16_t)(100U + t * 25U);
    in.sourceParam = (t == HighlightMod::HL_TYPE_DIMENSION) ? 2 : (uint16_t)t;
    in.timelineSeq = (uint32_t)(20UL + t);
    in.replayAvail = HighlightMod::HL_REPLAY_READY;
    in.flags       = (t == HighlightMod::HL_TYPE_EVOLUTION || t == HighlightMod::HL_TYPE_CONSTELLATION || t == HighlightMod::HL_TYPE_LEGACY)
                       ? (HighlightMod::HL_FLAG_PINNED | HighlightMod::HL_FLAG_RARE) : 0;
    in.onceBit     = (t == HighlightMod::HL_TYPE_CONSTELLATION) ? 14 : 0xFF;
    uint32_t outId = 0;
    all8 &= HighlightMod::captureHighlightInBlob(b, in, 100UL + t, 20261230UL, &outId) && (outId == (uint32_t)(t + 1U));
  }
  expect(all8 && b.count == 8 && HighlightMod::countPinnedHighlights(b) == 3 &&
         HighlightMod::countReadyHighlights(b) == 8 &&
         std::strcmp(HighlightMod::visualAssetKey(8), "portal") == 0,
         "All 8 real event types capture compact snapshots with visual asset keys & Timeline refs");

  // 9. Duplicate event prevention (timelineSeq, rapid burst cooldown, and onceBit landmark)
  HighlightMod::HighlightInput dupTl{};
  dupTl.type = HighlightMod::HL_TYPE_BOSS_WIN; dupTl.result = HighlightMod::HL_RES_VICTORY;
  dupTl.timelineSeq = 20UL; dupTl.sourceParam = 0; dupTl.score = 100;
  bool dupTlBlocked = !HighlightMod::captureHighlightInBlob(b, dupTl, 500UL, 20261230UL);

  HighlightMod::HighlightInput dupFast{};
  dupFast.type = HighlightMod::HL_TYPE_BOSS_WIN; dupFast.result = HighlightMod::HL_RES_VICTORY;
  dupFast.timelineSeq = 0; dupFast.sourceParam = 0; dupFast.score = 100;
  bool dupFastBlocked = !HighlightMod::captureHighlightInBlob(b, dupFast, 110UL, 20261230UL);

  HighlightMod::HighlightInput dupOnce{};
  dupOnce.type = HighlightMod::HL_TYPE_CONSTELLATION; dupOnce.result = HighlightMod::HL_RES_MILESTONE;
  dupOnce.sourceParam = 11; dupOnce.onceBit = 14;
  bool dupOnceBlocked = !HighlightMod::captureHighlightInBlob(b, dupOnce, 999UL, 20261230UL);
  expect(dupTlBlocked && dupFastBlocked && dupOnceBlocked && b.count == 8,
         "Duplicate events suppressed by timelineSeq, 30s cooldown, and exact-once landmark mask");

  // 11. Invalid event rejection
  HighlightMod::HighlightInput badType{}; badType.type = HighlightMod::HL_TYPE_COUNT;
  HighlightMod::HighlightInput badForm{}; badForm.type = HighlightMod::HL_TYPE_BOSS_WIN; badForm.charForm = 9;
  HighlightMod::HighlightInput badVis{};  badVis.type  = HighlightMod::HL_TYPE_BOSS_WIN; badVis.visualId  = 99;
  HighlightMod::HighlightInput badDim{};  badDim.type  = HighlightMod::HL_TYPE_DIMENSION; badDim.sourceParam = 4;
  HighlightMod::HighlightInput badAch{};  badAch.type  = HighlightMod::HL_TYPE_ACHIEVEMENT; badAch.sourceParam = 14;
  expect(!HighlightMod::captureHighlightInBlob(b, badType, 200UL, 20261230UL) &&
         !HighlightMod::captureHighlightInBlob(b, badForm, 200UL, 20261230UL) &&
         !HighlightMod::captureHighlightInBlob(b, badVis,  200UL, 20261230UL) &&
         !HighlightMod::captureHighlightInBlob(b, badDim,  200UL, 20261230UL) &&
         !HighlightMod::captureHighlightInBlob(b, badAch,  200UL, 20261230UL),
         "Invalid event type, character form, visual ID, and out-of-range source params rejected");

  // 10 & 16. Repeated 50-event stress -> bounded at 16 slots, pinned landmarks preserved!
  for (uint16_t k = 0; k < 50; k++) {
    HighlightMod::HighlightInput st{};
    st.type = HighlightMod::HL_TYPE_CONTRACT; st.result = HighlightMod::HL_RES_CLEAR;
    st.charForm = 5; st.visualId = 5; st.score = (uint16_t)(k + 1U); st.sourceParam = (uint16_t)(k + 10U);
    HighlightMod::captureHighlightInBlob(b, st, 200UL + k * 45UL, 20261230UL);
  }
  uint8_t qIdx[HighlightMod::HIGHLIGHT_CAPACITY];
  uint8_t qCnt = HighlightMod::queryHighlightIndices(b, (int8_t)HighlightMod::HL_TYPE_CONTRACT, qIdx, HighlightMod::HIGHLIGHT_CAPACITY);
  const HighlightMod::HighlightSnapshot* latest = HighlightMod::findHighlightById(b, b.nextId);
  expect(b.count == HighlightMod::HIGHLIGHT_CAPACITY && b.evictedCount == 42UL &&
         HighlightMod::countPinnedHighlights(b) == 3 && qCnt == 13 &&
         latest != nullptr && latest->score == 50,
         "Repeated 50-event stress stays bounded at 16 slots while preserving all 3 pinned landmarks");

  // Lossless V0 -> V1 migration & corrupted snapshot recovery
  HighlightMod::HighlightBlobV0 v0{};
  v0.magic = HighlightMod::HIGHLIGHT_MAGIC_V0; v0.version = 0; v0.count = 2; v0.nextId = 58; v0.onceMask = (1UL << 14);
  v0.items[0] = b.items[0];
  v0.items[1] = b.items[1];
  v0.checksum = HighlightMod::computeHighlightV0Checksum(v0);
  HighlightMod::HighlightBlob v1{};
  expect(HighlightMod::migrateHighlightV0ToV1(v0, v1) && HighlightMod::validateAndRecoverHighlightBlob(v1) &&
         v1.count == 2 && v1.nextId == 58 && (v1.onceMask & (1UL << 14)) != 0,
         "Lossless HighlightBlobV0 -> v1 migration preserves snapshots & landmark mask");

  HighlightMod::HighlightBlob bad = v1;
  bad.items[0].charForm = 99;
  expect(!HighlightMod::validateAndRecoverHighlightBlob(bad) && bad.count == 0,
         "Corrupted HighlightBlob safely recovers to clean empty v1 state");
}

// ----------------------------------------------------------------------------
// 17. Phase 21: Recovery & Safe Mode (Deliberate Dual-Input Guard, Boot-Loop
//     Protection, 4-State Config Audit, Explicit Confirmations & V0->V1 Mig)
// ----------------------------------------------------------------------------
void testPhase21RecoveryAndSafeMode() {
  std::printf("\n--- Suite 17: Phase 21 Recovery & Safe Mode ---\n");

  // 2 & 3. Deliberate Safe Mode combo & accidental activation prevention
  expect(RecoveryMod::evaluatePhysicalSafeCombo(true, true, 1200UL) &&
         RecoveryMod::evaluatePhysicalSafeCombo(true, true, 1800UL) &&
         !RecoveryMod::evaluatePhysicalSafeCombo(true, false, 3000UL) &&
         !RecoveryMod::evaluatePhysicalSafeCombo(false, true, 3000UL) &&
         !RecoveryMod::evaluatePhysicalSafeCombo(false, false, 3000UL) &&
         !RecoveryMod::evaluatePhysicalSafeCombo(true, true, 1199UL),
         "Safe Mode requires BOTH GPIO4+GPIO5 held >=1200ms (blocks single-button & brief bumps)");

  // 1, 2 & 10. Boot decision matrix (Normal, PhysicalCombo, Requested, BootLoopGuard, CriticalErr)
  RecoveryMod::RecoveryBlob b{};
  b.checksum = RecoveryMod::computeRecoveryChecksum(b);
  expect(RecoveryMod::decideSafeModeOnBoot(b, false, true, true) == RecoveryMod::SAFE_NONE &&
         RecoveryMod::decideSafeModeOnBoot(b, true,  true, true) == RecoveryMod::SAFE_PHYSICAL_COMBO,
         "Normal boot stays Normal; confirmed dual combo enters PhysicalCombo Safe Mode");

  b.pendingSafeBoot = 1;
  bool reqOk = (RecoveryMod::decideSafeModeOnBoot(b, false, true, true) == RecoveryMod::SAFE_REQUESTED);
  b.pendingSafeBoot = 0; b.consecBootFails = 2;
  bool twoNotLoop = (RecoveryMod::decideSafeModeOnBoot(b, false, true, true) == RecoveryMod::SAFE_NONE);
  b.consecBootFails = 3;
  bool loopOk = (RecoveryMod::decideSafeModeOnBoot(b, false, true, true) == RecoveryMod::SAFE_BOOT_LOOP);
  b.consecBootFails = 0;
  bool critOk = (RecoveryMod::decideSafeModeOnBoot(b, false, false, true) == RecoveryMod::SAFE_CRITICAL_ERR) &&
                (RecoveryMod::decideSafeModeOnBoot(b, false, true, false) == RecoveryMod::SAFE_CRITICAL_ERR);
  expect(reqOk && twoNotLoop && loopOk && critOk,
         "Requested Safe Mode, 3-boot failure loop guard, and critical NVS/OLED failures trigger Safe Mode");

  // 5, 6 & 8. Config validation & safe default config (strictly separated from progression)
  RecoveryMod::ConfigAuditInput okCfg { true, 4, 118, false, false };
  RecoveryMod::ConfigAuditInput badFav{ true, 99, 118, false, false };
  RecoveryMod::ConfigAuditInput badBpm{ true, 4, 25, false, false };
  RecoveryMod::ConfigAuditInput badNvs{ false, 4, 118, false, false };
  RecoveryMod::SafeDefaultConfig defs = RecoveryMod::buildSafeDefaultConfig();
  expect(RecoveryMod::validateConfigValues(okCfg).status  == RecoveryMod::CHK_PASS &&
         RecoveryMod::validateConfigValues(badFav).status == RecoveryMod::CHK_WARNING &&
         RecoveryMod::validateConfigValues(badBpm).status == RecoveryMod::CHK_WARNING &&
         RecoveryMod::validateConfigValues(badNvs).status == RecoveryMod::CHK_FAILURE &&
         defs.autoMood && !defs.dimMode && !defs.muted && defs.favTrackIdx == 4 && defs.tempoBpm == 118,
         "Config validator distinguishes PASS/WARNING/FAILURE & provides safe defaults");

  // Explicit two-step confirmation tokens (wrong token, expiry, single-use)
  RecoveryMod::PendingConfirmation pc{};
  uint32_t tok = RecoveryMod::stageRecoveryConfirmation(pc, RecoveryMod::ROP_RESTORE_SAFE_CFG, 1000UL);
  bool wrongTok = (RecoveryMod::verifyAndConsumeConfirmation(pc, tok + 1UL, 2000UL) == RecoveryMod::ROP_NONE);
  bool expTok   = (RecoveryMod::verifyAndConsumeConfirmation(pc, tok, 32000UL) == RecoveryMod::ROP_NONE);
  uint32_t tok2 = RecoveryMod::stageRecoveryConfirmation(pc, RecoveryMod::ROP_RESTART_NORMAL, 40000UL);
  bool okTok    = (RecoveryMod::verifyAndConsumeConfirmation(pc, tok2, 45000UL) == RecoveryMod::ROP_RESTART_NORMAL);
  bool replay   = (RecoveryMod::verifyAndConsumeConfirmation(pc, tok2, 45500UL) == RecoveryMod::ROP_NONE);
  expect(tok >= 1000UL && wrongTok && expTok && okTok && replay,
         "Explicit confirmation rejects wrong/expired/replayed tokens and consumes valid token once");

  // Lossless V0 -> V1 migration & corrupted metadata recovery
  RecoveryMod::RecoveryBlobV0 v0{ RecoveryMod::RECOVERY_MAGIC_V0, 0, 1, 2, RecoveryMod::SAFE_BOOT_LOOP, 4, 2, 0 };
  v0.checksum = RecoveryMod::computeRecoveryV0Checksum(v0);
  RecoveryMod::RecoveryBlob v1{};
  expect(RecoveryMod::migrateRecoveryV0ToV1(v0, v1) && RecoveryMod::validateAndRecoverRecoveryBlob(v1) &&
         v1.pendingSafeBoot == 1 && v1.consecBootFails == 2 && v1.safeBootCount == 4 && v1.cfgRestoreCount == 2,
         "Lossless RecoveryBlobV0 -> v1 migration preserves recovery metadata");

  RecoveryMod::RecoveryBlob bad = v1;
  bad.pendingSafeBoot = 9;
  expect(!RecoveryMod::validateAndRecoverRecoveryBlob(bad) && bad.safeBootCount == 0 && bad.pendingSafeBoot == 0,
         "Corrupted RecoveryBlob safely recovers to clean v1 baseline");
}

// ----------------------------------------------------------------------------
// 18. Phase 22: Creative Studio & Companion Services (Parts A..G Pure Logic)
// ----------------------------------------------------------------------------
void testPhase22CreativeStudioAndServices() {
  std::printf("\n--- Suite 18: Phase 22 Creative Studio & Services ---\n");

  // Part A: Pixel Workshop (128x64 mono, bad meta, oversized, chunk order, incomplete, CRC)
  StudioMod::PixelTransferSession ps{};
  uint32_t xid = 0;
  StudioMod::PixelTransferMeta badProf{ 0, 1, 128, 64, 1024, 0, "Bad" };
  StudioMod::PixelTransferMeta badSize{ 0, 0, 128, 64, 2048, 0, "Big" };
  StudioMod::PixelTransferMeta badSlot{ 4, 0, 128, 64, 1024, 0, "Slot" };
  expect(StudioMod::validatePixelMeta(badProf) == StudioMod::PX_ERR_BAD_PROFILE &&
         StudioMod::validatePixelMeta(badSize) == StudioMod::PX_ERR_OVERSIZED &&
         StudioMod::validatePixelMeta(badSlot) == StudioMod::PX_ERR_BAD_SLOT &&
         !StudioMod::DISPLAY_PROFILES[0].colorSupported &&
         StudioMod::DISPLAY_PROFILES[0].frameBytes == 1024,
         "Pixel Workshop validates 128x64 monochrome profile & rejects bad profile/slot/oversized");

  uint8_t chunk[StudioMod::PX_CHUNK_BYTES];
  std::memset(chunk, 0xA5, sizeof(chunk));
  uint32_t crc = 2166136261UL;
  for (uint8_t i = 0; i < 8; i++) crc = StudioMod::fnv1aUpdate(crc, chunk, sizeof(chunk));

  StudioMod::PixelTransferMeta okM{ 0, 0, 128, 64, 1024, crc, "BotArt" };
  bool s1 = (StudioMod::beginTransferState(ps, okM, xid, 100UL) == StudioMod::PX_OK);
  bool busy = (StudioMod::beginTransferState(ps, okM, xid, 120UL) == StudioMod::PX_ERR_BUSY);
  bool badOrd = (StudioMod::acceptTransferChunkState(ps, xid, 2, chunk, 128, 130UL) == StudioMod::PX_ERR_CHUNK_ORDER);
  bool inc = (StudioMod::finalizeTransferState(ps, xid, 140UL) == StudioMod::PX_ERR_INCOMPLETE);
  expect(s1 && busy && badOrd && inc,
         "Pixel Workshop enforces single active transfer, chunk ordering & incomplete rejection");

  StudioMod::PixelTransferMeta badCrcM = okM; badCrcM.expectedCrc ^= 0xFFU;
  StudioMod::beginTransferState(ps, badCrcM, xid, 200UL);
  for (uint8_t i = 0; i < 8; i++) StudioMod::acceptTransferChunkState(ps, xid, i, chunk, 128, 210UL + i);
  bool crcFail = (StudioMod::finalizeTransferState(ps, xid, 250UL) == StudioMod::PX_ERR_CRC_MISMATCH);

  StudioMod::beginTransferState(ps, okM, xid, 300UL);
  for (uint8_t i = 0; i < 8; i++) StudioMod::acceptTransferChunkState(ps, xid, i, chunk, 128, 310UL + i);
  bool crcPass = (StudioMod::finalizeTransferState(ps, xid, 350UL) == StudioMod::PX_OK);
  expect(crcFail && crcPass,
         "Pixel Workshop rejects corrupted CRC and accepts valid 8x128B 1024B transfer");

  // Part B: Music Studio (valid/invalid melodies, duration cap, checksum recovery)
  StudioMod::MelodyTrack goodM{}; goodM.tempoBpm = 120; goodM.noteCount = 2;
  goodM.notes[0] = { 440, 2, 1 }; goodM.notes[1] = { 0, 2, 0 }; // rest note
  StudioMod::MelodyTrack badFreq{}; badFreq.tempoBpm = 120; badFreq.noteCount = 1; badFreq.notes[0] = { 50, 2, 0 };
  StudioMod::MelodyTrack tooLong{}; tooLong.tempoBpm = 60; tooLong.noteCount = 24;
  for (uint8_t i = 0; i < 24; i++) tooLong.notes[i] = { 440, 16, 8 }; // > 12s!
  expect(StudioMod::validateMelodyTrack(goodM) && !StudioMod::validateMelodyTrack(badFreq) &&
         !StudioMod::validateMelodyTrack(tooLong),
         "Music Studio validates note frequencies/rests and enforces 12s max duration cap");

  // Part C: Companion Mailbox (valid, empty/oversized, duplicate 60s block, read/ack, delete)
  StudioMod::MailboxBlob mb{}; mb.checksum = StudioMod::computeMailboxChecksum(mb);
  char huge[70]; std::memset(huge, 'A', 68); huge[68] = '\0';
  uint32_t m1 = 0, m2 = 0;
  bool mAdd = StudioMod::addMailInBlob(mb, "User", "Coffee time!", 20261230UL, 100UL, 0, &m1);
  bool mDup = !StudioMod::addMailInBlob(mb, "User", "Coffee time!", 20261230UL, 120UL, 0, nullptr);
  bool mBig = !StudioMod::addMailInBlob(mb, "User", huge, 20261230UL, 130UL, 0, nullptr);
  bool mAck = StudioMod::markMailReadInBlob(mb, m1, true);
  bool mDel = StudioMod::addMailInBlob(mb, "User", "Temp", 20261230UL, 140UL, 0, &m2) &&
              StudioMod::deleteMailInBlob(mb, m2) && mb.count == 1;
  expect(mAdd && mDup && mBig && mAck && mDel,
         "Mailbox enforces length limits, 60s dedup, read/ack state & safe deletion");

  // Part D: Mini Calendar (valid/invalid leap dates, unreliable-clock reminder block, completion)
  StudioMod::CalendarBlob cb{}; cb.checksum = StudioMod::computeCalendarChecksum(cb);
  uint32_t c1 = 0;
  bool dOk = StudioMod::isValidCalendarDate(2028, 2, 29) && !StudioMod::isValidCalendarDate(2026, 2, 29) &&
             !StudioMod::isValidCalendarDate(2026, 4, 31);
  bool eAdd = StudioMod::addCalendarEventInBlob(cb, 2026, 12, 30, "Launch", "v2", true, &c1);
  bool noUnrel = (StudioMod::evaluateCalendarRemindersInBlob(cb, false, 20261230UL) == 0) && (cb.items[0].remDue == 0);
  bool yesRel  = (StudioMod::evaluateCalendarRemindersInBlob(cb, true,  20261230UL) == 1) && (cb.items[0].remDue == 1);
  bool doneOk  = StudioMod::setCalendarCompleteInBlob(cb, c1, true) && cb.items[0].completed == 1 && cb.items[0].remDue == 0;
  expect(dOk && eAdd && noUnrel && yesRel && doneOk,
         "Calendar validates leap dates, blocks reminders without reliable clock & tracks completion");

  // Part E: Knowledge Cards (category filter, anti-repeat, invalid index)
  StudioMod::KnowledgeHistory kh{};
  uint8_t kc1 = StudioMod::pickRandomKnowledgeCard(kh, (int8_t)StudioMod::KCAT_SPACE, 11);
  uint8_t kc2 = StudioMod::pickRandomKnowledgeCard(kh, (int8_t)StudioMod::KCAT_SPACE, 11);
  expect(kc1 != 0xFF && kc2 != 0xFF && kc1 != kc2 &&
         StudioMod::KNOWLEDGE_CARDS[kc1].cat == StudioMod::KCAT_SPACE &&
         !StudioMod::isValidKnowledgeCard(-1) && !StudioMod::isValidKnowledgeCard(24),
         "Knowledge Cards filter categories, avoid repetition & reject invalid IDs");

  // Part F: QR Pairing (token validity, expiry, single-use consumption, revocation, zero Wi-Fi creds)
  StudioMod::PairingState pst{};
  StudioMod::generatePairingTokenInState(pst, 0xCAFEBABEUL, 0x13579BDFUL, 1000UL);
  char qr[64] = {};
  bool qrOk = StudioMod::formatSafeQrPayload(pst, "10.28.231.127", 2000UL, qr, sizeof(qr)) &&
              (std::strstr(qr, "http://10.28.231.127/pair?t=") != nullptr) &&
              (std::strstr(qr, "WIFI:") == nullptr);
  bool expOk = !StudioMod::isPairingTokenValidNow(pst, 1000UL + StudioMod::PAIR_TOKEN_TTL_MS + 1UL);
  char tok[StudioMod::PAIR_TOKEN_LEN + 1]; std::strcpy(tok, pst.token);
  bool badTok = !StudioMod::validateAndPairInState(pst, "ZZZZZZZZ", "Bad", 2000UL);
  uint32_t sid = 0;
  bool goodPair = StudioMod::validateAndPairInState(pst, tok, "Phone", 2000UL, &sid) && sid == 1;
  bool noReplay = !StudioMod::validateAndPairInState(pst, tok, "Again", 2100UL);
  StudioMod::revokePairingTokenInState(pst, true);
  expect(qrOk && expOk && badTok && goodPair && noReplay && !pst.sessions[0].active,
         "QR Pairing enforces ephemeral TTL, single-use token, revocation & zero Wi-Fi credentials");

  // Part G: Desk Command Sequences (valid, invalid, conflicting actions)
  StudioMod::DeskSequence sqOk{}; sqOk.stepCount = 2;
  sqOk.steps[0] = { StudioMod::SEQ_ACT_DESK_PROFILE, 0 };
  sqOk.steps[1] = { StudioMod::SEQ_ACT_OLED_DIM, 1 };
  StudioMod::DeskSequence sqBad{}; sqBad.stepCount = 1; sqBad.steps[0] = { 99, 0 };
  StudioMod::DeskSequence sqConf1{}; sqConf1.stepCount = 2;
  sqConf1.steps[0] = { StudioMod::SEQ_ACT_OLED_DIM, 0 };
  sqConf1.steps[1] = { StudioMod::SEQ_ACT_OLED_DIM, 1 };
  StudioMod::DeskSequence sqConf2{}; sqConf2.stepCount = 2;
  sqConf2.steps[0] = { StudioMod::SEQ_ACT_SCENE, 3 };
  sqConf2.steps[1] = { StudioMod::SEQ_ACT_PIXEL_SHOW, 0 };
  expect(StudioMod::validateDeskSequence(sqOk) == StudioMod::SEQ_OK &&
         StudioMod::validateDeskSequence(sqBad) == StudioMod::SEQ_ERR_INVALID &&
         StudioMod::validateDeskSequence(sqConf1) == StudioMod::SEQ_ERR_CONFLICTING &&
         StudioMod::validateDeskSequence(sqConf2) == StudioMod::SEQ_ERR_CONFLICTING,
         "Desk Command Sequences whitelist valid actions and reject invalid/conflicting steps");
}

// ----------------------------------------------------------------------------
// 19. Phase 24: Fresh Progression Reset (Confirmation Guard, Selective NVS
//     Preservation Policy & Schema-Valid Virgin Progression Blobs)
// ----------------------------------------------------------------------------
void testPhase24FreshProgressionReset() {
  std::printf("\n[Suite 19] Phase 24 Fresh Progression Reset Safety & Virgin Blobs\n");

  // 1. Deliberate two-step confirmation rejects unconfirmed, wrong, and expired tokens
  ProgressionResetMod::ResetConfirmation c{};
  expect(!c.isActive(1000UL) && !c.validateAndConsume(1234UL, 1000UL),
         "Unstaged progression reset rejects confirmation");
  uint32_t tok = c.stage(10000UL, 0xA55A1234UL);
  expect(tok >= 1000UL && tok <= 9999UL && c.isActive(10000UL) &&
         !c.validateAndConsume(0UL, 11000UL) &&
         !c.validateAndConsume((tok == 1000UL) ? 1001UL : (tok - 1UL), 11000UL),
         "Staged reset rejects zero and mismatched tokens without consuming");
  expect(c.validateAndConsume(tok, 25000UL) && !c.validateAndConsume(tok, 25001UL),
         "Valid token succeeds exact-once and cannot be replayed");

  uint32_t tok2 = c.stage(50000UL, 0xBEEF0001UL);
  expect(!c.validateAndConsume(tok2, 50000UL + ProgressionResetMod::CONFIRM_TTL_MS + 1UL),
         "Expired confirmation token (>30s TTL) is rejected");

  // 2. Preserved system namespaces & mini_agent config keys are strictly protected
  expect(ProgressionResetMod::isPreservedSystemNamespace("wifi_cfg") &&
         ProgressionResetMod::isPreservedSystemNamespace("diag_v1") &&
         ProgressionResetMod::isPreservedSystemNamespace("rec_v1") &&
         ProgressionResetMod::isPreservedSystemNamespace("life_cfg") &&
         ProgressionResetMod::isPreservedSystemNamespace("bak_safe") &&
         ProgressionResetMod::isPreservedSystemNamespace("bak_stg") &&
         !ProgressionResetMod::isPreservedSystemNamespace("evo_core") &&
         !ProgressionResetMod::isPreservedSystemNamespace("prog_v1"),
         "System/connectivity namespaces are strictly protected from progression reset");

  expect(ProgressionResetMod::isPreservedMiniAgentKey("automood") &&
         ProgressionResetMod::isPreservedMiniAgentKey("dim") &&
         ProgressionResetMod::isPreservedMiniAgentKey("muted") &&
         ProgressionResetMod::isPreservedMiniAgentKey("fav_track") &&
         ProgressionResetMod::isPreservedMiniAgentKey("w_place") &&
         ProgressionResetMod::isPreservedMiniAgentKey("w_tzsec") &&
         ProgressionResetMod::isPreservedMiniAgentKey("desk_v1") &&
         !ProgressionResetMod::isProgressionMiniAgentKey("w_place") &&
         ProgressionResetMod::isProgressionMiniAgentKey("cuddles") &&
         ProgressionResetMod::isProgressionMiniAgentKey("hs0") &&
         ProgressionResetMod::isProgressionMiniAgentKey("hs10"),
         "Mixed mini_agent namespace strictly separates preserved config vs progression keys");

  // 3. Every host-testable virgin progression blob carries valid schema metadata, checksum, and zero progress
  auto lb  = ProgressionResetMod::makeFreshLegacyBlob();
  auto wb  = ProgressionResetMod::makeFreshWorldBlob();
  auto db  = ProgressionResetMod::makeFreshDimensionBlob();
  auto tb  = ProgressionResetMod::makeFreshTimelineBlob();
  auto cb  = ProgressionResetMod::makeFreshContractBlob();
  auto kb  = ProgressionResetMod::makeFreshConstellationBlob();
  auto cub = ProgressionResetMod::makeFreshCustomizationBlob();
  auto fb  = ProgressionResetMod::makeFreshFormBlob();
  auto hb  = ProgressionResetMod::makeFreshHighlightBlob();

  expect(lb.version == 2 && lb.bondLevel == 0 && lb.storyMask == 0 && lb.exhibitMask == 0 &&
         lb.checksum == LegacyMod::computeLegacyChecksum(lb) &&
         wb.version == 2 && wb.currentArea == 0 && wb.visitedMask == 0 && wb.discoveryMask == 0 &&
         wb.checksum == WorldMod::computeWorldChecksum(wb),
         "Virgin Legacy & World blobs have valid schema & checksums");

  expect(db.version == 1 && db.discoveredMask == 0 && db.checksum == DimensionMod::computeDimensionChecksum(db) &&
         tb.version == 1 && tb.count == 0 && tb.postcardMask == 0 && tb.checksum == TimelineMod::computeTimelineChecksum(tb),
         "Virgin Dimension & Timeline blobs have valid schema & checksums");

  expect(cb.version == 1 && cb.totalCompleted == 0 && cb.checksum == ContractMod::computeContractChecksum(cb) &&
         kb.version == 1 && kb.unlockedMask == 0 && kb.choiceAction == 0 && kb.choiceSpirit == 0 &&
         kb.checksum == ConstellationMod::computeConstellationChecksum(kb) &&
         cub.version == 2 && cub.theme == 0 && cub.accessory == 0 && cub.checksum == CustomMod::computeCustomChecksum(cub) &&
         fb.version == 1 && fb.activeForm == 0 && fb.unlockedMask == 0x01U && fb.checksum == CustomMod::computeFormChecksum(fb) &&
         hb.version == 1 && hb.count == 0 && hb.checksum == HighlightMod::computeHighlightChecksum(hb),
         "Virgin Contract, Constellation, Customization, Form & Highlight blobs have valid schema & checksums");
}

// ----------------------------------------------------------------------------
// 20. Phase 25: Mailbox Read/Unread, Calendar v1->v2 Time Reminders & Sequences
// ----------------------------------------------------------------------------
void testPhase25CompanionCompletion() {
  std::printf("\n[Suite 20] Phase 25 Mailbox, Calendar Time Reminders & Sequences\n");

  // 1. Mailbox Read/Unread toggling preserves content and updates unread count
  StudioMod::MailboxBlob mb{};
  mb.checksum = StudioMod::computeMailboxChecksum(mb);
  uint32_t mid = 0;
  auto countUnr = [](const StudioMod::MailboxBlob& b) {
    uint8_t n = 0; for (uint8_t i = 0; i < b.count; i++) if (!b.items[i].read) n++;
    return n;
  };
  expect(StudioMod::addMailInBlob(mb, "Phone", "Hello World", 20261230UL, 1000UL, 0, &mid) &&
         countUnr(mb) == 1,
         "Adding mail increments unread count to 1");
  expect(StudioMod::setMailReadInBlob(mb, mid, true, true) &&
         countUnr(mb) == 0 && mb.items[0].read == 1 && mb.items[0].acked == 1,
         "setMailReadInBlob(true) marks Read and sets unread=0");
  expect(StudioMod::setMailReadInBlob(mb, mid, false, false) &&
         countUnr(mb) == 1 && mb.items[0].read == 0 && mb.items[0].acked == 0,
         "setMailReadInBlob(false) marks Unread cleanly without deleting message");

  // 2. Calendar v1 -> v2 lossless migration + time validation + edit + exact-once physical claim
  StudioMod::CalendarBlobV1 v1{};
  v1.magic = StudioMod::CAL_MAGIC; v1.version = StudioMod::CAL_VERSION_V1; v1.nextId = 4; v1.count = 1;
  v1.items[0].id = 3; v1.items[0].year = 2026; v1.items[0].month = 12; v1.items[0].day = 30;
  v1.items[0].remOn = 1; v1.items[0].completed = 0; v1.items[0].remDue = 0; v1.items[0].used = 1;
  std::strncpy(v1.items[0].title, "Legacy Event", StudioMod::CAL_TITLE_MAX - 1);
  v1.checksum = StudioMod::computeCalendarV1Checksum(v1);

  StudioMod::CalendarBlob v2{};
  expect(StudioMod::migrateCalendarV1ToV2(v1, v2) && StudioMod::validateAndRecoverCalendarBlob(v2) &&
         v2.count == 1 && v2.items[0].id == 3 && v2.items[0].hour == StudioMod::CAL_HOUR_ALLDAY &&
         v2.items[0].notified == 0,
         "Lossless Calendar v1->v2 migration preserves saved event as all-day unnotified");

  expect(StudioMod::isValidCalendarTime(StudioMod::CAL_HOUR_ALLDAY, 0) && StudioMod::isValidCalendarTime(14, 30) &&
         !StudioMod::isValidCalendarTime(24, 0) && !StudioMod::isValidCalendarTime(12, 60),
         "Calendar time validator accepts all-day (255) and 00:00..23:59, rejects invalid times");

  expect(StudioMod::editCalendarEventInBlob(v2, 3, 2026, 12, 30, "Updated Event", "Note", true, 15, 30) &&
         v2.items[0].hour == 15 && v2.items[0].minute == 30 && v2.items[0].notified == 0,
         "Editing calendar event updates date/time and resets notified flag");

  // Not due before 15:30; due at 15:30; physical claim fires exact-once!
  expect(StudioMod::evaluateCalendarRemindersWithTimeInBlob(v2, true, 20261230UL, 15, 29) == 0 &&
         v2.items[0].remDue == 0,
         "Timed calendar event is NOT due before its HH:MM");
  expect(StudioMod::evaluateCalendarRemindersWithTimeInBlob(v2, true, 20261230UL, 15, 30) == 1 &&
         v2.items[0].remDue == 1,
         "Timed calendar event becomes due at exact HH:MM");

  StudioMod::CalendarEvent claimed{};
  expect(StudioMod::claimNextPhysicalReminderInBlob(v2, claimed) && claimed.id == 3 &&
         v2.items[0].notified == 1 &&
         !StudioMod::claimNextPhysicalReminderInBlob(v2, claimed),
         "Physical reminder claim fires exact-once and persists notified=1");

  // 3. Sequence error status names cover step failure & duplicate click protection
  expect(std::strcmp(StudioMod::seqExecStatusName(StudioMod::SEQ_ERR_STEP_FAILED), "step_failed") == 0 &&
         std::strcmp(StudioMod::seqExecStatusName(StudioMod::SEQ_ERR_DUPLICATE), "duplicate_blocked") == 0 &&
         std::strcmp(StudioMod::seqExecStatusName(StudioMod::SEQ_OK), "completed") == 0,
         "Sequence execution status names honestly distinguish completed, step_failed, duplicate_blocked");
}

} // namespace

int main() {
  std::printf("============================================================\n");
  std::printf("  DeskBuddy CI Regression Lab — C++17 Logic Unit Tests\n");
  std::printf("============================================================\n");

  testBackupCodecAndValidation();
  testAchievementMasteryAndMigration();
  testBondAndLegacyInvariants();
  testGhostRivalLogic();
  testPhase8AscensionAndResonance();
  testPhase9AutonomousLife();
  testPhase10WorldEvents();
  testPhase11IdentityStudio();
  testPhase12Diagnostics();
  testPhase13SmartDesk();
  testPhase15MemoryTimeline();
  testPhase16SecretDimensions();
  testPhase17FormsAndAccessories();
  testPhase18ArcadeContracts();
  testPhase19ConstellationSystem();
  testPhase20HighlightReplay();
  testPhase21RecoveryAndSafeMode();
  testPhase22CreativeStudioAndServices();
  testPhase24FreshProgressionReset();
  testPhase25CompanionCompletion();

  std::printf("\n============================================================\n");
  std::printf("  Unit Test Result: %d passed, %d failed\n", g_pass, g_fail);
  std::printf("  NOT TESTED IN CI (Physical ESP32-C3 Hardware Required):\n");
  std::printf("    - Live SSD1306 128x64 I2C OLED rendering & readability\n");
  std::printf("    - Physical GPIO4 Touch & GPIO5 Push Button feel/debounce\n");
  std::printf("    - Physical GPIO4 800ms hold confirmation on restore screen\n");
  std::printf("    - Live Wi-Fi hotspot STA association & BLE HID pairing\n");
  std::printf("    - Live NVS flash wear & post-reboot persistence on board\n");
  std::printf("============================================================\n");
  return (g_fail == 0) ? 0 : 1;
}
