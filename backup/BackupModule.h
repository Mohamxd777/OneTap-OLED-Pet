#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include <WebServer.h>
#include <time.h>
#include "BackupTypes.h"
#include "../evolution/Evolution.h"
#include "../personality/Personality.h"
#include "../progression/Progression.h"
#include "../customization/Customization.h"
#include "../boss/Boss.h"
#include "../world/World.h"
#include "../arcade/Arcade.h"
#include "../legacy/Legacy.h"
#include "../ghost/Ghost.h"
#include "../games.h"

// ============================================================================
// backup/BackupModule.h
// DeskBuddy Phase 7 — Local Save & Restore Center Engine.
//
// Design & Security Guarantees:
//   - Exports ONLY user progression (Evolution, Personality, 4-Tier Achievements,
//     Customization, Boss, Living World, Arcade/Tournaments, Legacy Bond/Museum/
//     Story, Personal Ghost Rival, and Normal 1P High Scores).
//   - NEVER reads, exports, or touches "wifi_cfg" or secrets.h!
//   - Double validation: outer FNV-1a 32-bit CRC + per-section exact struct size,
//     schema version, and inner FNV-1a checksum before touching live NVS.
//   - Mandatory Physical Confirmation: staging a backup NEVER applies it!
//     Requires explicit physical GPIO4 hold (800ms) on the OLED confirmation screen.
//   - Pre-Restore Safety Snapshot ("bak_safe") created atomically before writing
//     live namespaces; automatic rollback if any write fails.
// ============================================================================

namespace BackupMod {

class BackupModule {
public:
  static constexpr const char* NS_STAGE          = "bak_stg";
  static constexpr const char* NS_SAFE           = "bak_safe";
  static constexpr uint32_t    CONFIRM_WINDOW_MS = 35000UL;

  using FlushAllCb = void (*)(uint32_t nowMs);
  using NeedConfirmCb = void (*)();
  using AppliedCb = void (*)();

  struct LiveRefs {
    EvolutionMod::EvolutionModule*     evo    = nullptr;
    PersonalityMod::PersonalityModule* pers   = nullptr;
    ProgressionMod::ProgressionModule* prog   = nullptr;
    CustomMod::CustomizationModule*    cust   = nullptr;
    BossMod::BossModule*               boss   = nullptr;
    WorldMod::WorldModule*             world  = nullptr;
    ArcadeMod::ArcadeModule*           arcade = nullptr;
    LegacyMod::LegacyModule*           legacy = nullptr;
    GhostMod::GhostModule*             ghost  = nullptr;
    GameSuite*                         games  = nullptr;
    FlushAllCb                         flushAll     = nullptr;
    NeedConfirmCb                      onNeedConfirm = nullptr;
    AppliedCb                          onApplied     = nullptr;
  };

  void begin(const LiveRefs& refs) {
    refs_ = refs;
    Preferences p;
    if (p.begin(NS_SAFE, true)) {
      hasSafetySnap_ = p.getBool("has", false);
      safetySnapDay_ = p.getUInt("day", 0);
      p.end();
    }
    Serial.printf("[BACKUP] Save & Restore Center ready (fmt=%s v%u compat=%s safeSnap=%d)\n",
                  BACKUP_MAGIC, (unsigned)BACKUP_VERSION, BACKUP_COMPAT, hasSafetySnap_ ? 1 : 0);
  }

  // Non-blocking timeout watcher for pending physical confirmation + deferred reboot
  void service(uint32_t nowMs) {
    if (state_ == RSTATE_AWAITING_CONFIRM &&
        (uint32_t)(nowMs - confirmStartMs_) >= CONFIRM_WINDOW_MS) {
      cancelRestore("Confirmation timed out");
    }
    if (rebootAtMs_ != 0 && nowMs >= rebootAtMs_) {
      rebootAtMs_ = 0;
      Serial.println(F("[BACKUP] Rebooting to load restored progression cleanly..."));
      Serial.flush();
      ESP.restart();
    }
  }

  RestoreState state() const         { return state_; }
  bool isAwaitingConfirm() const     { return state_ == RSTATE_AWAITING_CONFIRM; }
  bool isRebootPending() const       { return rebootAtMs_ != 0; }
  bool hasSafetySnapshot() const     { return hasSafetySnap_; }
  const BackupPreview& preview() const { return preview_; }

  uint16_t confirmRemainingSec(uint32_t nowMs) const {
    if (state_ != RSTATE_AWAITING_CONFIRM) return 0;
    uint32_t elapsed = nowMs - confirmStartMs_;
    if (elapsed >= CONFIRM_WINDOW_MS) return 0;
    return (uint16_t)((CONFIRM_WINDOW_MS - elapsed + 999UL) / 1000UL);
  }

  // --- Stream Compact Versioned Backup JSON Directly Over HTTP (Zero Heap Bloat!) ---
  void streamExportToHttp(WebServer& server, uint32_t nowMs) {
    if (refs_.flushAll) refs_.flushAll(nowMs);

    // Load exact live NVS data cleanly into temporary stack structs (NEVER opens wifi_cfg!)
    EvolutionMod::EvolutionStorage::PersistedData evoD{};
    PersonalityMod::PersonalityMemoryBlob         persB{};
    ProgressionMod::ProgressionBlob               progB{};
    CustomMod::CustomizationBlob                  custB{};
    BossMod::BossBlob                             bossB{};
    WorldMod::WorldBlob                           worldB{};
    ArcadeMod::ArcadeBlob                         arcB{};
    LegacyMod::LegacyBlob                         legB{};
    GhostMod::GhostBlob                           ghostB{};
    int32_t hs[GAME_COUNT] = {0};

    readLiveProgression(evoD, persB, progB, custB, bossB, worldB, arcB, legB, ghostB, hs);

    uint32_t crc = computeCanonicalCrc(evoD, persB, progB, custB, bossB, worldB, arcB, legB, ghostB, hs);
    uint32_t day = readLocalDayKey();
    char crcStr[10];
    snprintf(crcStr, sizeof(crcStr), "%08lx", (unsigned long)crc);

    uint8_t achDone = 0, tiersDone = 0;
    for (uint8_t i = 0; i < ProgressionMod::ACH_COUNT; i++) {
      uint8_t tm = progB.tierMask[i] & 0x0FU;
      if (tm) achDone++;
      tiersDone += ProgressionMod::popcount32(tm);
    }
    uint8_t ghostSet = 0;
    for (uint8_t i = 0; i < GhostMod::GHOST_SLOT_COUNT; i++) if (ghostB.records[i].hasRecord) ghostSet++;

    server.sendHeader("Content-Disposition", "attachment; filename=\"deskbuddy_backup_v1.json\"");
    server.sendHeader("Cache-Control", "no-store");
    server.sendHeader("Connection", "close");
    server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server.send(200, "application/json", "");

    char chunk[320];
    snprintf(chunk, sizeof(chunk),
      "{\"fmt\":\"%s\",\"ver\":%u,\"compat\":\"%s\",\"day\":%lu,"
      "\"meta\":{\"evoLvl\":%u,\"evoXp\":%lu,\"ach\":%u,\"tiers\":%u,"
      "\"bond\":%u,\"exh\":%u,\"story\":%u,\"ghosts\":%u},\"sec\":{",
      BACKUP_MAGIC, (unsigned)BACKUP_VERSION, BACKUP_COMPAT, (unsigned long)day,
      (unsigned)evoD.level, (unsigned long)evoD.totalXp,
      (unsigned)achDone, (unsigned)tiersDone,
      (unsigned)legB.bondPoints, (unsigned)LegacyMod::popcount16(legB.exhibitMask),
      (unsigned)LegacyMod::popcount16(legB.storyMask), (unsigned)ghostSet);
    server.sendContent(chunk);

    // Evo section (explicit structured fields including Phase 8 Ascension & Path!)
    snprintf(chunk, sizeof(chunk),
      "\"evo\":{\"xp\":%lu,\"lvl\":%u,\"stg\":%u,\"asc\":%u,\"path\":%u,\"arwd\":%u,\"pseen\":%u,\"amask\":%u,\"asw\":%u},",
      (unsigned long)evoD.totalXp, (unsigned)evoD.level, (unsigned)evoD.stage,
      (unsigned)evoD.ascension, (unsigned)evoD.path, (unsigned)evoD.ascRewardMask,
      (unsigned)evoD.pathsVisitedMask, (unsigned)evoD.ascMilestoneMask, (unsigned)evoD.pathSwitches);
    server.sendContent(chunk);

    // Stream each fixed-size binary blob as lowercase hex using tiny 128-byte slices!
    sendHexField(server, "pers",  &persB,  sizeof(persB),  true);
    sendHexField(server, "prog",  &progB,  sizeof(progB),  true);
    sendHexField(server, "cust",  &custB,  sizeof(custB),  true);
    sendHexField(server, "boss",  &bossB,  sizeof(bossB),  true);
    sendHexField(server, "world", &worldB, sizeof(worldB), true);
    sendHexField(server, "arc",   &arcB,   sizeof(arcB),   true);
    sendHexField(server, "leg",   &legB,   sizeof(legB),   true);
    sendHexField(server, "ghost", &ghostB, sizeof(ghostB), true);

    // Normal 1P High Scores (hs0..hs10)
    size_t pos = snprintf(chunk, sizeof(chunk), "\"hs\":[");
    for (uint8_t i = 0; i < GAME_COUNT; i++) {
      pos += snprintf(chunk + pos, sizeof(chunk) - pos, "%s%ld", (i ? "," : ""), (long)hs[i]);
    }
    snprintf(chunk + pos, sizeof(chunk) - pos, "]},\"crc\":\"%s\"}", crcStr);
    server.sendContent(chunk);
    server.sendContent(""); // Terminate chunked transfer

    lastExportDay_ = day;
    strncpy(lastExportCrc_, crcStr, sizeof(lastExportCrc_) - 1);
    lastExportCrc_[sizeof(lastExportCrc_) - 1] = '\0';
    Serial.printf("[BACKUP] Exported v%u backup (crc=%s, evoLvl=%u, tiers=%u, bond=%u, ghosts=%u)\n",
                  (unsigned)BACKUP_VERSION, crcStr, (unsigned)evoD.level,
                  (unsigned)tiersDone, (unsigned)legB.bondPoints, (unsigned)ghostSet);
  }

  // --- Validate & Stage Backup JSON (NEVER applies without physical GPIO4 confirmation!) ---
  bool stageBackupJson(const char* json, size_t len, uint32_t nowMs) {
    preview_ = BackupPreview{};
    if (!json || len < 80 || len > 5200) {
      return rejectRestore("Invalid backup size");
    }

    // 1. Format magic, version & compatibility check
    const char* sPtr = nullptr; size_t sLen = 0;
    if (!extractJsonString(json, len, "fmt", sPtr, sLen) ||
        sLen != strlen(BACKUP_MAGIC) || memcmp(sPtr, BACKUP_MAGIC, sLen) != 0) {
      return rejectRestore("Invalid backup format (magic)");
    }
    uint32_t ver = 0;
    if (!extractJsonUInt(json, len, "ver", ver) || ver != BACKUP_VERSION) {
      return rejectRestore("Unsupported backup version");
    }
    preview_.formatVer = (uint8_t)ver;

    if (!extractJsonString(json, len, "compat", sPtr, sLen) ||
        sLen != strlen(BACKUP_COMPAT) || memcmp(sPtr, BACKUP_COMPAT, sLen) != 0) {
      return rejectRestore("Incompatible target hardware");
    }
    strncpy(preview_.compat, BACKUP_COMPAT, sizeof(preview_.compat) - 1);

    uint32_t day = 0;
    extractJsonUInt(json, len, "day", day);
    preview_.dayKey = day;

    // 2. Parse & validate EVERY individual section (size + schema version + inner checksum!)
    EvolutionMod::EvolutionStorage::PersistedData evoD{};
    PersonalityMod::PersonalityMemoryBlob         persB{};
    ProgressionMod::ProgressionBlob               progB{};
    CustomMod::CustomizationBlob                  custB{};
    BossMod::BossBlob                             bossB{};
    WorldMod::WorldBlob                           worldB{};
    ArcadeMod::ArcadeBlob                         arcB{};
    LegacyMod::LegacyBlob                         legB{};
    GhostMod::GhostBlob                           ghostB{};
    int32_t hs[GAME_COUNT] = {0};

    // Evo fields inside "evo":{...}
    const char* evoPos = strstr(json, "\"evo\":");
    if (!evoPos) return rejectRestore("Missing section: evo");
    uint32_t ex = 0, el = 0, es = 0;
    size_t evoRem = len - (size_t)(evoPos - json);
    if (!extractJsonUInt(evoPos, evoRem, "xp", ex) ||
        !extractJsonUInt(evoPos, evoRem, "lvl", el) ||
        !extractJsonUInt(evoPos, evoRem, "stg", es) ||
        el < 1 || el > 500 || es > 2) {
      return rejectRestore("Corrupted section: evo");
    }
    evoD.totalXp = ex; evoD.level = (uint16_t)el; evoD.stage = (uint8_t)es;
    // Optional Phase 8 Ascension & Path fields (backward compatible with Phase 7 backups!)
    uint32_t ea = 0, ep = 0, er = 0, eps = 0, em = 0, esw = 0;
    if (extractJsonUInt(evoPos, evoRem, "asc", ea)   && ea <= 5)  evoD.ascension = (uint8_t)ea;
    if (extractJsonUInt(evoPos, evoRem, "path", ep)  && ep <= 4)  evoD.path = (uint8_t)ep;
    if (extractJsonUInt(evoPos, evoRem, "arwd", er)  && er <= 63) evoD.ascRewardMask = (uint8_t)er;
    if (extractJsonUInt(evoPos, evoRem, "pseen", eps)&& eps <= 31)evoD.pathsVisitedMask = (uint8_t)eps;
    if (extractJsonUInt(evoPos, evoRem, "amask", em) && em <= 1023) evoD.ascMilestoneMask = (uint16_t)em;
    if (extractJsonUInt(evoPos, evoRem, "asw", esw)  && esw <= 65000) evoD.pathSwitches = (uint16_t)esw;
    preview_.sectionMask |= (1U << BSEC_EVO);

    if (!decodeAndCheckBlob(json, len, "pers", persB, 2, &PersonalityMod::computePersBlobChecksum)) {
      return rejectRestore("Corrupted section: pers");
    }
    preview_.sectionMask |= (1U << BSEC_PERS);

    if (!decodeAndCheckBlob(json, len, "prog", progB, 5, &ProgressionMod::computeBlobChecksum)) {
      return rejectRestore("Corrupted section: prog");
    }
    preview_.sectionMask |= (1U << BSEC_PROG);

    if (!decodeAndCheckBlob(json, len, "cust", custB, 2, &CustomMod::computeCustomChecksum)) {
      CustomMod::CustomizationBlobV1 cv1{};
      if (!decodeAndCheckBlob(json, len, "cust", cv1, 1, &CustomMod::computeCustomStructChecksum<CustomMod::CustomizationBlobV1>)) {
        return rejectRestore("Corrupted section: cust");
      }
      CustomMod::migrateCustomV1ToV2(cv1, custB);
    }
    preview_.sectionMask |= (1U << BSEC_CUST);

    if (!decodeAndCheckBlob(json, len, "boss", bossB, 1, &BossMod::computeBossChecksum)) {
      return rejectRestore("Corrupted section: boss");
    }
    preview_.sectionMask |= (1U << BSEC_BOSS);

    if (!decodeAndCheckBlob(json, len, "world", worldB, 2, &WorldMod::computeWorldChecksum)) {
      WorldMod::WorldBlobV1 wv1{};
      if (!decodeAndCheckBlob(json, len, "world", wv1, 1, &WorldMod::computeWorldStructChecksum<WorldMod::WorldBlobV1>)) {
        return rejectRestore("Corrupted section: world");
      }
      WorldMod::migrateWorldV1ToV2(wv1, worldB);
    }
    preview_.sectionMask |= (1U << BSEC_WORLD);

    if (!decodeAndCheckBlob(json, len, "arc", arcB, 1, &ArcadeMod::computeArcadeChecksum)) {
      return rejectRestore("Corrupted section: arc");
    }
    preview_.sectionMask |= (1U << BSEC_ARC);

    if (!decodeAndCheckBlob(json, len, "leg", legB, 2, &LegacyMod::computeLegacyChecksum)) {
      // Backward compatibility: accept Phase 5/7 v1 LegacyBlob and migrate losslessly!
      LegacyMod::LegacyBlobV1 v1{};
      if (!decodeAndCheckBlob(json, len, "leg", v1, 1, &LegacyMod::computeLegacyStructChecksum<LegacyMod::LegacyBlobV1>)) {
        return rejectRestore("Corrupted section: leg");
      }
      LegacyMod::migrateLegacyV1ToV2(v1, legB);
    }
    preview_.sectionMask |= (1U << BSEC_LEG);

    if (!decodeAndCheckBlob(json, len, "ghost", ghostB, 1, &GhostMod::computeGhostChecksum)) {
      return rejectRestore("Corrupted section: ghost");
    }
    preview_.sectionMask |= (1U << BSEC_GHOST);

    if (!extractJsonIntArray(json, len, "hs", hs, GAME_COUNT)) {
      return rejectRestore("Corrupted section: hs");
    }
    preview_.sectionMask |= (1U << BSEC_HS);

    // 3. Outer FNV-1a CRC check across ALL 10 sections
    if (!extractJsonString(json, len, "crc", sPtr, sLen) || sLen != 8) {
      return rejectRestore("Missing outer checksum");
    }
    char crcBuf[10];
    memcpy(crcBuf, sPtr, 8); crcBuf[8] = '\0';
    uint32_t expectedCrc = 0;
    if (!parseHexU32(crcBuf, expectedCrc)) return rejectRestore("Malformed outer checksum");

    uint32_t actualCrc = computeCanonicalCrc(evoD, persB, progB, custB, bossB, worldB, arcB, legB, ghostB, hs);
    if (actualCrc != expectedCrc) {
      return rejectRestore("Checksum mismatch (corrupted)");
    }

    // 4. Write validated payload ONLY into isolated staging NVS ("bak_stg"), NOT live NVS!
    if (!writeBundleToNamespace(NS_STAGE, evoD, persB, progB, custB, bossB, worldB, arcB, legB, ghostB, hs, day)) {
      return rejectRestore("Staging storage failed");
    }

    // Populate clean preview metadata
    preview_.valid        = true;
    preview_.sectionCount = BACKUP_SEC_COUNT;
    preview_.evoLvl       = evoD.level;
    preview_.evoXp        = evoD.totalXp;
    for (uint8_t i = 0; i < ProgressionMod::ACH_COUNT; i++) {
      uint8_t tm = progB.tierMask[i] & 0x0FU;
      if (tm) preview_.achDone++;
      preview_.tiersDone += ProgressionMod::popcount32(tm);
    }
    preview_.bondPts  = legB.bondPoints;
    preview_.exhibits = LegacyMod::popcount16(legB.exhibitMask);
    preview_.stories  = LegacyMod::popcount16(legB.storyMask);
    for (uint8_t i = 0; i < GhostMod::GHOST_SLOT_COUNT; i++) if (ghostB.records[i].hasRecord) preview_.ghosts++;
    strncpy(preview_.crcHex, crcBuf, sizeof(preview_.crcHex) - 1);
    strncpy(preview_.reason, "Awaiting physical G4 confirm", sizeof(preview_.reason) - 1);

    state_          = RSTATE_AWAITING_CONFIRM;
    confirmStartMs_ = nowMs;
    Serial.printf("[BACKUP] Validated & staged (10/10, crc=%s) -> AWAITING PHYSICAL G4 CONFIRM!\n", crcBuf);
    if (refs_.onNeedConfirm) refs_.onNeedConfirm();
    return true;
  }

  // --- Self-Test Helper: Export Live State Directly Into Staging (for CLI testing!) ---
  bool stageSelfSnapshot(uint32_t nowMs) {
    if (refs_.flushAll) refs_.flushAll(nowMs);
    EvolutionMod::EvolutionStorage::PersistedData evoD{};
    PersonalityMod::PersonalityMemoryBlob         persB{};
    ProgressionMod::ProgressionBlob               progB{};
    CustomMod::CustomizationBlob                  custB{};
    BossMod::BossBlob                             bossB{};
    WorldMod::WorldBlob                           worldB{};
    ArcadeMod::ArcadeBlob                         arcB{};
    LegacyMod::LegacyBlob                         legB{};
    GhostMod::GhostBlob                           ghostB{};
    int32_t hs[GAME_COUNT] = {0};
    readLiveProgression(evoD, persB, progB, custB, bossB, worldB, arcB, legB, ghostB, hs);
    uint32_t day = readLocalDayKey();
    uint32_t crc = computeCanonicalCrc(evoD, persB, progB, custB, bossB, worldB, arcB, legB, ghostB, hs);
    if (!writeBundleToNamespace(NS_STAGE, evoD, persB, progB, custB, bossB, worldB, arcB, legB, ghostB, hs, day)) {
      return rejectRestore("Self-stage failed");
    }
    preview_ = BackupPreview{};
    preview_.valid        = true;
    preview_.formatVer    = BACKUP_VERSION;
    preview_.sectionMask  = BACKUP_ALL_MASK;
    preview_.sectionCount = BACKUP_SEC_COUNT;
    preview_.dayKey       = day;
    preview_.evoLvl       = evoD.level;
    preview_.evoXp        = evoD.totalXp;
    for (uint8_t i = 0; i < ProgressionMod::ACH_COUNT; i++) {
      uint8_t tm = progB.tierMask[i] & 0x0FU;
      if (tm) preview_.achDone++;
      preview_.tiersDone += ProgressionMod::popcount32(tm);
    }
    preview_.bondPts      = legB.bondPoints;
    preview_.exhibits     = LegacyMod::popcount16(legB.exhibitMask);
    preview_.stories      = LegacyMod::popcount16(legB.storyMask);
    for (uint8_t i = 0; i < GhostMod::GHOST_SLOT_COUNT; i++) if (ghostB.records[i].hasRecord) preview_.ghosts++;
    snprintf(preview_.crcHex, sizeof(preview_.crcHex), "%08lx", (unsigned long)crc);
    strncpy(preview_.compat, BACKUP_COMPAT, sizeof(preview_.compat) - 1);
    strncpy(preview_.reason, "Awaiting physical G4 confirm", sizeof(preview_.reason) - 1);
    state_          = RSTATE_AWAITING_CONFIRM;
    confirmStartMs_ = nowMs;
    if (refs_.onNeedConfirm) refs_.onNeedConfirm();
    return true;
  }

  // --- Physical Confirmation Apply (ONLY called from OLED GPIO4 hold or Serial bench test!) ---
  bool confirmRestore(uint32_t nowMs, bool scheduleReboot = true) {
    if (state_ != RSTATE_AWAITING_CONFIRM || !preview_.valid) {
      return rejectRestore("No validated backup staged");
    }
    state_ = RSTATE_IN_PROGRESS;
    if (refs_.flushAll) refs_.flushAll(nowMs);

    // 1. Capture Safety Snapshot of CURRENT live data into "bak_safe" BEFORE touching live NVS!
    EvolutionMod::EvolutionStorage::PersistedData curEvo{};
    PersonalityMod::PersonalityMemoryBlob         curPers{};
    ProgressionMod::ProgressionBlob               curProg{};
    CustomMod::CustomizationBlob                  curCust{};
    BossMod::BossBlob                             curBoss{};
    WorldMod::WorldBlob                           curWorld{};
    ArcadeMod::ArcadeBlob                         curArc{};
    LegacyMod::LegacyBlob                         curLeg{};
    GhostMod::GhostBlob                           curGhost{};
    int32_t curHs[GAME_COUNT] = {0};
    readLiveProgression(curEvo, curPers, curProg, curCust, curBoss, curWorld, curArc, curLeg, curGhost, curHs);

    uint32_t today = readLocalDayKey();
    if (!writeBundleToNamespace(NS_SAFE, curEvo, curPers, curProg, curCust, curBoss, curWorld, curArc, curLeg, curGhost, curHs, today)) {
      return rejectRestore("Safety snapshot failed (aborted)");
    }
    hasSafetySnap_ = true;
    safetySnapDay_ = today;
    Serial.println(F("[BACKUP] Pre-restore safety snapshot saved to 'bak_safe'"));

    // 2. Read validated staged bundle back from "bak_stg"
    EvolutionMod::EvolutionStorage::PersistedData stgEvo{};
    PersonalityMod::PersonalityMemoryBlob         stgPers{};
    ProgressionMod::ProgressionBlob               stgProg{};
    CustomMod::CustomizationBlob                  stgCust{};
    BossMod::BossBlob                             stgBoss{};
    WorldMod::WorldBlob                           stgWorld{};
    ArcadeMod::ArcadeBlob                         stgArc{};
    LegacyMod::LegacyBlob                         stgLeg{};
    GhostMod::GhostBlob                           stgGhost{};
    int32_t stgHs[GAME_COUNT] = {0};
    if (!readBundleFromNamespace(NS_STAGE, stgEvo, stgPers, stgProg, stgCust, stgBoss, stgWorld, stgArc, stgLeg, stgGhost, stgHs)) {
      return rejectRestore("Staged bundle unreadable");
    }

    // 3. Apply atomically to live NVS namespaces (with automatic rollback on any write error!)
    if (!writeLiveProgression(stgEvo, stgPers, stgProg, stgCust, stgBoss, stgWorld, stgArc, stgLeg, stgGhost, stgHs)) {
      Serial.println(F("[BACKUP] Live write error -> rolling back from 'bak_safe'!"));
      writeLiveProgression(curEvo, curPers, curProg, curCust, curBoss, curWorld, curArc, curLeg, curGhost, curHs);
      return rejectRestore("Write failed (rolled back safely)");
    }

    clearNamespace(NS_STAGE);
    state_ = RSTATE_COMPLETED;
    strncpy(preview_.reason, "Restored! Reloading device", sizeof(preview_.reason) - 1);
    Serial.printf("[BACKUP] RESTORE COMPLETED (crc=%s, safeSnap=YES)\n", preview_.crcHex);
    if (refs_.onApplied) refs_.onApplied();
    if (scheduleReboot) rebootAtMs_ = nowMs + 1600UL;
    return true;
  }

  void cancelRestore(const char* why) {
    clearNamespace(NS_STAGE);
    state_         = RSTATE_REJECTED;
    preview_.valid = false;
    strncpy(preview_.reason, (why && why[0]) ? why : "Cancelled", sizeof(preview_.reason) - 1);
    preview_.reason[sizeof(preview_.reason) - 1] = '\0';
    Serial.printf("[BACKUP] Restore rejected/cancelled: %s\n", preview_.reason);
  }

  // Fixed-buffer status JSON for GET /api/backup/status (zero heap!)
  int formatStatusJson(char* buf, size_t cap, uint32_t nowMs) const {
    return snprintf(buf, cap,
      "{\"fmt\":\"%s\",\"ver\":%u,\"compat\":\"%s\",\"state\":\"%s\","
      "\"reason\":\"%s\",\"safeSnap\":%s,\"safeDay\":%lu,\"expCrc\":\"%s\",\"expDay\":%lu,"
      "\"remSec\":%u,\"prev\":{\"valid\":%s,\"ver\":%u,\"sec\":%u,\"day\":%lu,"
      "\"lvl\":%u,\"xp\":%lu,\"ach\":%u,\"tiers\":%u,\"bond\":%u,\"exh\":%u,\"story\":%u,\"gh\":%u,\"crc\":\"%s\"}}",
      BACKUP_MAGIC, (unsigned)BACKUP_VERSION, BACKUP_COMPAT, restoreStateName(state_),
      preview_.reason, hasSafetySnap_ ? "true" : "false", (unsigned long)safetySnapDay_,
      lastExportCrc_, (unsigned long)lastExportDay_, (unsigned)confirmRemainingSec(nowMs),
      preview_.valid ? "true" : "false", (unsigned)preview_.formatVer,
      (unsigned)preview_.sectionCount, (unsigned long)preview_.dayKey,
      (unsigned)preview_.evoLvl, (unsigned long)preview_.evoXp,
      (unsigned)preview_.achDone, (unsigned)preview_.tiersDone,
      (unsigned)preview_.bondPts, (unsigned)preview_.exhibits,
      (unsigned)preview_.stories, (unsigned)preview_.ghosts, preview_.crcHex
    );
  }

private:
  bool rejectRestore(const char* why) {
    state_         = RSTATE_REJECTED;
    preview_.valid = false;
    strncpy(preview_.reason, why, sizeof(preview_.reason) - 1);
    preview_.reason[sizeof(preview_.reason) - 1] = '\0';
    Serial.printf("[BACKUP] REJECTED: %s\n", preview_.reason);
    return false;
  }

  static uint32_t readLocalDayKey() {
    struct tm ti;
    if (!getLocalTime(&ti, 0)) return 0;
    int y = ti.tm_year + 1900, m = ti.tm_mon + 1, d = ti.tm_mday;
    if (y < 2024 || y > 2099 || m < 1 || m > 12 || d < 1 || d > 31) return 0;
    return (uint32_t)y * 10000UL + (uint32_t)m * 100UL + (uint32_t)d;
  }

  template <typename T>
  static bool decodeAndCheckBlob(const char* json, size_t len, const char* key,
                                 T& out, uint8_t expectedVer, uint32_t (*checksumFn)(const T&)) {
    const char* ptr = nullptr; size_t hLen = 0;
    if (!extractJsonString(json, len, key, ptr, hLen)) return false;
    if (!hexToBytes(ptr, hLen, reinterpret_cast<uint8_t*>(&out), sizeof(T))) return false;
    if (out.version != expectedVer) return false;
    return out.checksum == checksumFn(out);
  }

  static void sendHexField(WebServer& server, const char* key, const void* data, size_t len, bool trailingComma) {
    char hdr[20];
    snprintf(hdr, sizeof(hdr), "\"%s\":\"", key);
    server.sendContent(hdr);
    const uint8_t* bytes = reinterpret_cast<const uint8_t*>(data);
    char hexBuf[129]; // 64 bytes -> 128 hex chars per slice (zero heap!)
    for (size_t off = 0; off < len; off += 64) {
      size_t n = min<size_t>(64, len - off);
      bytesToHex(bytes + off, n, hexBuf);
      server.sendContent(hexBuf);
    }
    server.sendContent(trailingComma ? "\"," : "\"");
  }

  static uint32_t computeCanonicalCrc(const EvolutionMod::EvolutionStorage::PersistedData& evoD,
                                      const PersonalityMod::PersonalityMemoryBlob& persB,
                                      const ProgressionMod::ProgressionBlob& progB,
                                      const CustomMod::CustomizationBlob& custB,
                                      const BossMod::BossBlob& bossB,
                                      const WorldMod::WorldBlob& worldB,
                                      const ArcadeMod::ArcadeBlob& arcB,
                                      const LegacyMod::LegacyBlob& legB,
                                      const GhostMod::GhostBlob& ghostB,
                                      const int32_t hs[GAME_COUNT]) {
    uint32_t h = FNV1A_INIT;
    uint8_t ver = BACKUP_VERSION;
    h = fnv1aUpdateStr(h, BACKUP_MAGIC);
    h = fnv1aUpdate(h, &ver, 1);
    h = fnv1aUpdateStr(h, BACKUP_COMPAT);
    h = fnv1aUpdate(h, &evoD.totalXp, sizeof(evoD.totalXp));
    h = fnv1aUpdate(h, &evoD.level, sizeof(evoD.level));
    h = fnv1aUpdate(h, &evoD.stage, sizeof(evoD.stage));
    h = fnv1aUpdate(h, &persB, sizeof(persB));
    h = fnv1aUpdate(h, &progB, sizeof(progB));
    h = fnv1aUpdate(h, &custB, sizeof(custB));
    h = fnv1aUpdate(h, &bossB, sizeof(bossB));
    h = fnv1aUpdate(h, &worldB, sizeof(worldB));
    h = fnv1aUpdate(h, &arcB, sizeof(arcB));
    h = fnv1aUpdate(h, &legB, sizeof(legB));
    h = fnv1aUpdate(h, &ghostB, sizeof(ghostB));
    h = fnv1aUpdate(h, hs, sizeof(int32_t) * GAME_COUNT);
    return h;
  }

  template <typename T>
  static void readBlobOrDefault(const char* ns, T& out, uint8_t ver) {
    memset(&out, 0, sizeof(out));
    out.version = ver;
    Preferences p;
    if (p.begin(ns, true)) {
      if (p.isKey("blob") && p.getBytesLength("blob") == sizeof(T)) {
        p.getBytes("blob", &out, sizeof(T));
      }
      p.end();
    }
    const uint8_t* raw = reinterpret_cast<const uint8_t*>(&out);
    out.checksum = fnv1aUpdate(FNV1A_INIT, raw, sizeof(T) - sizeof(out.checksum));
  }

  void readLiveProgression(EvolutionMod::EvolutionStorage::PersistedData& evoD,
                           PersonalityMod::PersonalityMemoryBlob& persB,
                           ProgressionMod::ProgressionBlob& progB,
                           CustomMod::CustomizationBlob& custB,
                           BossMod::BossBlob& bossB,
                           WorldMod::WorldBlob& worldB,
                           ArcadeMod::ArcadeBlob& arcB,
                           LegacyMod::LegacyBlob& legB,
                           GhostMod::GhostBlob& ghostB,
                           int32_t hs[GAME_COUNT]) const {
    if (refs_.evo) {
      evoD = refs_.evo->persistedData();
    }
    readBlobOrDefault("pers_cfg", persB, 2);
    readBlobOrDefault("prog_v1",  progB, 5);
    readBlobOrDefault("cust_v1",  custB, 1);
    readBlobOrDefault("boss_v1",  bossB, 1);
    readBlobOrDefault("world_v1", worldB, 2);
    readBlobOrDefault("arc_v1",   arcB, 1);
    readBlobOrDefault("leg_v1",   legB, 2);
    readBlobOrDefault("ghost_v1", ghostB, 1);
    for (uint8_t i = 0; i < GAME_COUNT; i++) {
      hs[i] = refs_.games ? refs_.games->highScore((GameId)i) : 0;
    }
  }

  static bool writeBundleToNamespace(const char* ns,
                                     const EvolutionMod::EvolutionStorage::PersistedData& evoD,
                                     const PersonalityMod::PersonalityMemoryBlob& persB,
                                     const ProgressionMod::ProgressionBlob& progB,
                                     const CustomMod::CustomizationBlob& custB,
                                     const BossMod::BossBlob& bossB,
                                     const WorldMod::WorldBlob& worldB,
                                     const ArcadeMod::ArcadeBlob& arcB,
                                     const LegacyMod::LegacyBlob& legB,
                                     const GhostMod::GhostBlob& ghostB,
                                     const int32_t hs[GAME_COUNT],
                                     uint32_t dayKey) {
    Preferences p;
    if (!p.begin(ns, false)) return false;
    bool ok = true;
    ok &= p.putBool("has", true) > 0;
    ok &= p.putUInt("day", dayKey) > 0;
    ok &= p.putUInt("ex", evoD.totalXp) > 0;
    ok &= p.putUShort("el", evoD.level) > 0;
    ok &= p.putUChar("es", evoD.stage) > 0;
    ok &= p.putUChar("ea", evoD.ascension) > 0;
    ok &= p.putUChar("ep", evoD.path) > 0;
    ok &= p.putUChar("er", evoD.ascRewardMask) > 0;
    ok &= p.putUChar("eps", evoD.pathsVisitedMask) > 0;
    ok &= p.putUShort("em", evoD.ascMilestoneMask) > 0;
    ok &= p.putUShort("esw", evoD.pathSwitches) > 0;
    ok &= p.putBytes("pers",  &persB,  sizeof(persB))  == sizeof(persB);
    ok &= p.putBytes("prog",  &progB,  sizeof(progB))  == sizeof(progB);
    ok &= p.putBytes("cust",  &custB,  sizeof(custB))  == sizeof(custB);
    ok &= p.putBytes("boss",  &bossB,  sizeof(bossB))  == sizeof(bossB);
    ok &= p.putBytes("world", &worldB, sizeof(worldB)) == sizeof(worldB);
    ok &= p.putBytes("arc",   &arcB,   sizeof(arcB))   == sizeof(arcB);
    ok &= p.putBytes("leg",   &legB,   sizeof(legB))   == sizeof(legB);
    ok &= p.putBytes("ghost", &ghostB, sizeof(ghostB)) == sizeof(ghostB);
    ok &= p.putBytes("hs",    hs, sizeof(int32_t) * GAME_COUNT) == sizeof(int32_t) * GAME_COUNT;
    p.end();
    return ok;
  }

  static bool readBundleFromNamespace(const char* ns,
                                      EvolutionMod::EvolutionStorage::PersistedData& evoD,
                                      PersonalityMod::PersonalityMemoryBlob& persB,
                                      ProgressionMod::ProgressionBlob& progB,
                                      CustomMod::CustomizationBlob& custB,
                                      BossMod::BossBlob& bossB,
                                      WorldMod::WorldBlob& worldB,
                                      ArcadeMod::ArcadeBlob& arcB,
                                      LegacyMod::LegacyBlob& legB,
                                      GhostMod::GhostBlob& ghostB,
                                      int32_t hs[GAME_COUNT]) {
    Preferences p;
    if (!p.begin(ns, true)) return false;
    if (!p.getBool("has", false)) { p.end(); return false; }
    evoD.totalXp          = p.getUInt("ex", 0);
    evoD.level            = p.getUShort("el", 1);
    evoD.stage            = p.getUChar("es", 0);
    evoD.ascension        = p.getUChar("ea", 0);
    evoD.path             = p.getUChar("ep", 0);
    evoD.ascRewardMask    = p.getUChar("er", 0);
    evoD.pathsVisitedMask = p.getUChar("eps", 0);
    evoD.ascMilestoneMask = p.getUShort("em", 0);
    evoD.pathSwitches     = p.getUShort("esw", 0);
    bool ok = true;
    ok &= p.getBytes("pers",  &persB,  sizeof(persB))  == sizeof(persB);
    ok &= p.getBytes("prog",  &progB,  sizeof(progB))  == sizeof(progB);
    ok &= p.getBytes("cust",  &custB,  sizeof(custB))  == sizeof(custB);
    ok &= p.getBytes("boss",  &bossB,  sizeof(bossB))  == sizeof(bossB);
    ok &= p.getBytes("world", &worldB, sizeof(worldB)) == sizeof(worldB);
    ok &= p.getBytes("arc",   &arcB,   sizeof(arcB))   == sizeof(arcB);
    ok &= p.getBytes("leg",   &legB,   sizeof(legB))   == sizeof(legB);
    ok &= p.getBytes("ghost", &ghostB, sizeof(ghostB)) == sizeof(ghostB);
    ok &= p.getBytes("hs",    hs, sizeof(int32_t) * GAME_COUNT) == sizeof(int32_t) * GAME_COUNT;
    p.end();
    return ok;
  }

  template <typename T>
  static bool writeLiveBlob(const char* ns, const T& b) {
    Preferences p;
    if (!p.begin(ns, false)) return false;
    bool ok = (p.putBytes("blob", &b, sizeof(T)) == sizeof(T));
    p.end();
    return ok;
  }

  static bool writeLiveProgression(const EvolutionMod::EvolutionStorage::PersistedData& evoD,
                                   const PersonalityMod::PersonalityMemoryBlob& persB,
                                   const ProgressionMod::ProgressionBlob& progB,
                                   const CustomMod::CustomizationBlob& custB,
                                   const BossMod::BossBlob& bossB,
                                   const WorldMod::WorldBlob& worldB,
                                   const ArcadeMod::ArcadeBlob& arcB,
                                   const LegacyMod::LegacyBlob& legB,
                                   const GhostMod::GhostBlob& ghostB,
                                   const int32_t hs[GAME_COUNT]) {
    bool ok = true;
    {
      Preferences p;
      if (!p.begin("evo_core", false)) return false;
      p.putUChar("ver",    2);
      p.putUInt("xp",      evoD.totalXp);
      p.putUShort("lvl",   evoD.level);
      p.putUChar("stg",    evoD.stage);
      p.putUChar("asc",    evoD.ascension);
      p.putUChar("path",   evoD.path);
      p.putUChar("arwd",   evoD.ascRewardMask);
      p.putUChar("pseen",  evoD.pathsVisitedMask);
      p.putUShort("amask", evoD.ascMilestoneMask);
      p.putUShort("asw",   evoD.pathSwitches);
      p.end();
    }
    ok &= writeLiveBlob("pers_cfg", persB);
    ok &= writeLiveBlob("prog_v1",  progB);
    ok &= writeLiveBlob("cust_v1",  custB);
    ok &= writeLiveBlob("boss_v1",  bossB);
    ok &= writeLiveBlob("world_v1", worldB);
    ok &= writeLiveBlob("arc_v1",   arcB);
    ok &= writeLiveBlob("leg_v1",   legB);
    ok &= writeLiveBlob("ghost_v1", ghostB);
    {
      Preferences p;
      if (p.begin("mini_agent", false)) {
        for (uint8_t i = 0; i < GAME_COUNT; i++) {
          char k[8]; snprintf(k, sizeof(k), "hs%u", i);
          p.putInt(k, hs[i]);
        }
        p.end();
      } else {
        ok = false;
      }
    }
    return ok;
  }

  static void clearNamespace(const char* ns) {
    Preferences p;
    if (p.begin(ns, false)) { p.clear(); p.end(); }
  }

  LiveRefs      refs_;
  RestoreState  state_          = RSTATE_READY;
  BackupPreview preview_;
  bool          hasSafetySnap_  = false;
  uint32_t      safetySnapDay_  = 0;
  uint32_t      confirmStartMs_ = 0;
  uint32_t      rebootAtMs_     = 0;
  uint32_t      lastExportDay_  = 0;
  char          lastExportCrc_[10] = "";
};

} // namespace BackupMod
