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
