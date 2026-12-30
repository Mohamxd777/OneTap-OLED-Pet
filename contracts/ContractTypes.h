#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

// ============================================================================
// contracts/ContractTypes.h
// DeskBuddy Evolution Phase 18 — Arcade Challenge Contracts & Generator.
//
// Pure C++17 portable types, strict game/modifier/objective validator,
// controlled deterministic generator, anti-farming session & attempt guards,
// FNV-1a checksum, and lossless ContractBlobV0 -> ContractBlob v1 migration.
//
// Zero Arduino/OLED dependencies so both ESP32-C3 firmware and host C++17 CI
// tests execute identical validation, generation & anti-farming logic!
// ============================================================================

namespace ContractMod {

static constexpr uint32_t CONTRACT_MAGIC_V0  = 0x434E5430UL; // 'CNT0'
static constexpr uint32_t CONTRACT_MAGIC_V1  = 0x434E5431UL; // 'CNT1'
static constexpr uint8_t  CONTRACT_VERSION   = 1;
static constexpr uint8_t  CONTRACT_SLOTS     = 3;            // Standard / Veteran / Master board
static constexpr uint8_t  CLAIMED_ID_RING    = 16;           // Anti-dup persisted contract ID ring
static constexpr uint8_t  CONTRACT_GAME_CNT  = 11;           // Matches GameSuite GAME_COUNT (0..10)
static constexpr uint8_t  CONTRACT_MOD_CNT   = 7;            // Matches ArcadeMod::MOD_COUNT (0..6)
static constexpr uint32_t MIN_VALID_RUN_MS   = 1200UL;       // Reject instant forged/aborted runs (non-Reaction)

// Stable Game ID mirror matching games.h GameId (0..10)
enum ContractGameId : uint8_t {
  CG_FLAPPY    = 0,
  CG_DINO      = 1,
  CG_PONG      = 2,
  CG_SNAKE     = 3,
  CG_BREAKOUT  = 4,
  CG_SPACE     = 5,
  CG_METEOR    = 6,
  CG_REACTION  = 7,
  CG_DJ_BEAT   = 8,
  CG_TENNIS_1P = 9,
  CG_MEMORY    = 10
};

// Stable Modifier ID mirror matching ArcadeMod::GameModifier (0..6)
enum ContractModId : uint8_t {
  CMOD_NONE        = 0,
  CMOD_SPEED       = 1,
  CMOD_REVERSE     = 2,
  CMOD_ONE_LIFE    = 3,
  CMOD_RANDOM_DIFF = 4,
  CMOD_SURVIVAL    = 5,
  CMOD_BOSS_RUSH   = 6 // Disallowed for 1P game contracts!
};

enum ContractObjective : uint8_t {
  OBJ_SCORE_TARGET   = 0, // Score >= targetVal (score-ascending games only)
  OBJ_REACTION_UNDER = 1, // Score <= targetVal ms & >0 (GAME_REACTION only, Classic only)
  OBJ_WIN_MATCH      = 2, // won == true (Pong, Breakout, Tennis 1P, Reaction only)
  OBJ_MOD_SCORE      = 3, // Score >= targetVal under a strictly compatible non-Classic modifier
  OBJ_LIMITED_TRY    = 4, // Reach target within maxAttempts (2..3) without restart farming
  OBJ_COUNT          = 5
};

enum ContractDifficulty : uint8_t {
  CDIFF_STANDARD = 0, // Accessible target -> 30 XP
  CDIFF_VETERAN  = 1, // Solid skill target -> 50 XP
  CDIFF_MASTER   = 2, // High skill / strict attempts / mod -> 75 XP
  CDIFF_COUNT    = 3
};

enum ContractState : uint8_t {
  CSTATE_ACTIVE    = 0, // Available to attempt
  CSTATE_COMPLETED = 1, // Completed & rewarded (idempotent)
  CSTATE_EXPIRED   = 2  // Attempts exhausted or superseded
};

// Compact 20-byte persisted Contract record
struct ChallengeContract {
  uint32_t contractId    = 0;                   // Strictly unique monotonic ID
  uint8_t  gameId        = CG_FLAPPY;           // 0..10
  uint8_t  objective     = OBJ_SCORE_TARGET;    // ContractObjective
  uint8_t  difficulty    = CDIFF_STANDARD;      // ContractDifficulty
  uint8_t  requiredMod   = CMOD_NONE;           // ContractModId (0..5; never Boss Rush)
  uint16_t targetVal     = 0;                   // Score target (or max ms for Reaction)
  uint16_t bestProgress  = 0;                   // Best attempt score/ms observed
  uint16_t rewardXp      = 30;                  // Balanced progression XP
  uint8_t  maxAttempts   = 0;                   // 0 = unlimited; 2..3 for limited-try contracts
  uint8_t  attemptsUsed  = 0;                   // Incremented on every valid start/restart
  uint8_t  state         = CSTATE_ACTIVE;       // ContractState
  uint8_t  rewardClaimed = 0;                   // 1 = XP already granted (exact-once guard!)
  uint16_t reserved      = 0;
};

// Active runtime gameplay session tracker (prevents forged/restarted/invalid completions!)
struct ActiveGameSession {
  uint32_t sessionId   = 0;
  uint8_t  gameId      = 0xFF;
  uint8_t  activeMod   = CMOD_NONE;
  uint32_t startMs     = 0;
  bool     active      = false;
  bool     finished    = false;
  bool     aborted     = false;
};

// Legacy V0 blob layout for verified lossless migration safety
struct ContractBlobV0 {
  uint32_t          magic;
  uint8_t           version;
  uint8_t           reserved[3];
  uint32_t          nextContractId;
  uint32_t          totalCompleted;
  ChallengeContract slots[CONTRACT_SLOTS];
  uint32_t          checksum;
};

// Versioned V1 persisted blob stored atomically in isolated namespace "cnt_v1"
struct ContractBlob {
  uint32_t          magic          = CONTRACT_MAGIC_V1;
  uint8_t           version        = CONTRACT_VERSION;
  uint8_t           claimedHead    = 0;
  uint8_t           masterCleared  = 0;
  uint8_t           reserved0      = 0;
  uint32_t          nextContractId = 1;
  uint32_t          totalCompleted = 0;
  uint32_t          boardDayKey    = 0;
  uint32_t          boardGenSeed   = 0x51A9C23BUL;
  ChallengeContract slots[CONTRACT_SLOTS]      = {};
  uint32_t          claimedIds[CLAIMED_ID_RING]= {};
  uint32_t          checksum       = 0;
};

struct ContractSnapshot {
  uint8_t  activeCount     = 0;
  uint8_t  completedInBoard= 0;
  uint8_t  expiredInBoard  = 0;
  uint32_t totalCompleted  = 0;
  uint8_t  masterCleared   = 0;
  uint32_t nextContractId  = 1;
  bool     dirty           = false;
  uint32_t nvsWriteCount   = 0;
};

// ============================================================================
// Labels, Balanced Economy & Strict Game/Modifier Compatibility Tables
// ============================================================================

inline const char* difficultyName(ContractDifficulty d) {
  switch (d) {
    case CDIFF_VETERAN: return "Veteran";
    case CDIFF_MASTER:  return "Master";
    default:            return "Standard";
  }
}

inline const char* difficultyShort(ContractDifficulty d) {
  switch (d) {
    case CDIFF_VETERAN: return "VET";
    case CDIFF_MASTER:  return "MST";
    default:            return "STD";
  }
}

inline const char* objectiveName(ContractObjective o) {
  switch (o) {
    case OBJ_SCORE_TARGET:   return "Score Target";
    case OBJ_REACTION_UNDER: return "Reflex Speed";
    case OBJ_WIN_MATCH:      return "Clean Victory";
    case OBJ_MOD_SCORE:      return "Modifier Trial";
    case OBJ_LIMITED_TRY:    return "Limited Tries";
    default:                 return "Challenge";
  }
}

inline const char* stateName(ContractState s) {
  switch (s) {
    case CSTATE_COMPLETED: return "DONE";
    case CSTATE_EXPIRED:   return "EXPIRED";
    default:               return "ACTIVE";
  }
}

inline const char* contractGameName(uint8_t g) {
  static const char* const NAMES[CONTRACT_GAME_CNT] = {
    "Flappy Bird", "Chrome Dino", "Ping Pong", "Snake", "Breakout",
    "Space Blaster", "Meteor Dodge", "Reaction Test", "DJ Beat Drop",
    "Tennis 1P", "Memory Seq"
  };
  return (g < CONTRACT_GAME_CNT) ? NAMES[g] : "Game";
}

inline const char* contractModName(uint8_t m) {
  static const char* const NAMES[CONTRACT_MOD_CNT] = {
    "Classic", "Speed Rush", "Reverse Ctrl", "One-Life",
    "Random Diff", "Survival", "Boss Rush"
  };
  return (m < CONTRACT_MOD_CNT) ? NAMES[m] : "Classic";
}

// Balanced XP rewards aligned with existing economy (Daily Missions 25-45, Cups 45-75)
inline uint16_t balancedRewardXp(ContractDifficulty d) {
  switch (d) {
    case CDIFF_VETERAN: return 50;
    case CDIFF_MASTER:  return 75;
    default:            return 30;
  }
}

// Exact mirror of ArcadeMod::compatModifiersMaskForGame (never allows Boss Rush on 1P contracts!)
inline uint8_t allowedModMaskForGame(uint8_t g) {
  uint8_t m = (1U << CMOD_NONE);
  switch (g) {
    case CG_PONG: case CG_BREAKOUT: case CG_SPACE: case CG_METEOR: case CG_TENNIS_1P:
      m |= (1U << CMOD_SPEED) | (1U << CMOD_REVERSE) | (1U << CMOD_ONE_LIFE) |
           (1U << CMOD_RANDOM_DIFF) | (1U << CMOD_SURVIVAL);
      break;
    case CG_FLAPPY: case CG_DINO: case CG_SNAKE:
      m |= (1U << CMOD_SPEED) | (1U << CMOD_ONE_LIFE) | (1U << CMOD_RANDOM_DIFF) | (1U << CMOD_SURVIVAL);
      break;
    case CG_DJ_BEAT:
      m |= (1U << CMOD_SPEED) | (1U << CMOD_ONE_LIFE) | (1U << CMOD_RANDOM_DIFF);
      break;
    case CG_REACTION: case CG_MEMORY:
      break; // Strictly Classic ONLY!
    default:
      return 0;
  }
  return m;
}

// Games in games.h that actually emit triggerGameOver(true) on legitimate win
inline bool gameSupportsWinState(uint8_t g) {
  return (g == CG_PONG) || (g == CG_BREAKOUT) || (g == CG_TENNIS_1P) || (g == CG_REACTION);
}

// Calibrated realistic score targets per game & difficulty (higher difficulty ALWAYS strictly harder!)
inline uint16_t calibratedTargetFor(uint8_t g, ContractDifficulty d) {
  // [Standard, Veteran, Master]
  static const uint16_t TABLE[CONTRACT_GAME_CNT][CDIFF_COUNT] = {
    {   5,   9,  14 }, // 0: Flappy Bird (pipes)
    { 110, 190, 290 }, // 1: Chrome Dino (distance)
    {   3,   4,   5 }, // 2: Ping Pong (points, win=5)
    {   6,  11,  16 }, // 3: Snake (apples)
    {  12,  18,  24 }, // 4: Breakout (bricks, clear=24)
    {  10,  16,  24 }, // 5: Space Blaster (aliens)
    {  12,  19,  28 }, // 6: Meteor Dodge (meteors)
    { 340, 270, 225 }, // 7: Reaction Test (ms — LOWER is harder!)
    {   8,  14,  20 }, // 8: DJ Beat Drop (hits)
    {   2,   3,   4 }, // 9: Tennis 1P (points, win=4)
    {  25,  45,  70 }  // 10: Memory Seq (sequence score)
  };
  if (g >= CONTRACT_GAME_CNT || (uint8_t)d >= CDIFF_COUNT) return 0;
  return TABLE[g][(uint8_t)d];
}

inline uint16_t maxReasonableTargetFor(uint8_t g) {
  switch (g) {
    case CG_FLAPPY:    return 40;
    case CG_DINO:      return 600;
    case CG_PONG:      return 5;   // Pong ends at 5!
    case CG_SNAKE:     return 35;
    case CG_BREAKOUT:  return 24;  // Breakout has 24 bricks max!
    case CG_SPACE:     return 60;
    case CG_METEOR:    return 60;
    case CG_REACTION:  return 450; // ms upper bound
    case CG_DJ_BEAT:   return 45;
    case CG_TENNIS_1P: return 4;   // Tennis 1P ends at 4!
    case CG_MEMORY:    return 150;
    default:           return 0;
  }
}

// ============================================================================
// Strict Contract Validator (Impossible Condition Prevention!)
// ============================================================================

inline bool validateContract(const ChallengeContract& c) {
  if (c.contractId == 0) return false;
  if (c.gameId >= CONTRACT_GAME_CNT) return false;
  if (c.objective >= OBJ_COUNT) return false;
  if (c.difficulty >= CDIFF_COUNT) return false;
  if (c.requiredMod >= CONTRACT_MOD_CNT || c.requiredMod == CMOD_BOSS_RUSH) return false;
  if ((allowedModMaskForGame(c.gameId) & (1U << c.requiredMod)) == 0) return false;
  if (c.rewardXp == 0 || c.rewardXp > 100) return false;
  if (c.maxAttempts > 5) return false;

  switch ((ContractObjective)c.objective) {
    case OBJ_SCORE_TARGET:
      if (c.gameId == CG_REACTION) return false; // Reaction is lower-is-better ms!
      if (c.targetVal == 0 || c.targetVal > maxReasonableTargetFor(c.gameId)) return false;
      break;

    case OBJ_REACTION_UNDER:
      if (c.gameId != CG_REACTION) return false;
      if (c.requiredMod != CMOD_NONE) return false;
      if (c.targetVal < 160 || c.targetVal > 450) return false; // Humanly achievable bounds
      break;

    case OBJ_WIN_MATCH:
      if (!gameSupportsWinState(c.gameId)) return false;
      break;

    case OBJ_MOD_SCORE:
      if (c.gameId == CG_REACTION) return false;
      if (c.requiredMod == CMOD_NONE) return false; // Must require an allowed non-Classic mod!
      if (c.targetVal == 0 || c.targetVal > maxReasonableTargetFor(c.gameId)) return false;
      break;

    case OBJ_LIMITED_TRY:
      if (c.maxAttempts < 1 || c.maxAttempts > 5) return false;
      if (c.gameId == CG_REACTION) {
        if (c.requiredMod != CMOD_NONE) return false;
        if (c.targetVal < 160 || c.targetVal > 450) return false;
      } else {
        if (c.targetVal == 0 || c.targetVal > maxReasonableTargetFor(c.gameId)) return false;
      }
      break;

    default:
      return false;
  }
  return true;
}

// ============================================================================
// Pure Checksum, Deduplication, Anti-Farming Session & Controlled Generator
// ============================================================================

inline uint32_t fnv1aCntBytes(const uint8_t* bytes, size_t len) {
  uint32_t h = 2166136261UL;
  for (size_t i = 0; i < len; i++) {
    h ^= bytes[i];
    h *= 16777619UL;
  }
  return h;
}

inline uint32_t computeContractChecksum(const ContractBlob& b) {
  return fnv1aCntBytes(reinterpret_cast<const uint8_t*>(&b), offsetof(ContractBlob, checksum));
}

inline uint32_t computeContractV0Checksum(const ContractBlobV0& b) {
  return fnv1aCntBytes(reinterpret_cast<const uint8_t*>(&b), offsetof(ContractBlobV0, checksum));
}

inline bool isContractIdClaimed(const ContractBlob& b, uint32_t contractId) {
  if (contractId == 0) return true;
  for (uint8_t i = 0; i < CLAIMED_ID_RING; i++) {
    if (b.claimedIds[i] == contractId) return true;
  }
  return false;
}

inline void recordClaimedContractId(ContractBlob& b, uint32_t contractId) {
  if (contractId == 0 || isContractIdClaimed(b, contractId)) return;
  b.claimedIds[b.claimedHead % CLAIMED_ID_RING] = contractId;
  b.claimedHead = (uint8_t)((b.claimedHead + 1U) % CLAIMED_ID_RING);
}

// Controlled deterministic generator: picks distinct valid games, avoids repeating prior
// board's games, chooses compatible modifiers & calibrated targets, and validates every slot!
inline ChallengeContract generateOneContract(uint32_t contractId, ContractDifficulty diff,
                                             uint16_t forbiddenGamesMask, uint32_t& rng) {
  auto nextRng = [&]() -> uint32_t {
    rng = rng * 1103515245UL + 12345UL;
    return (rng >> 16) & 0x7FFFUL;
  };

  // Pick a distinct game not in forbiddenGamesMask (fallback to full pool if exhausted)
  uint8_t pool[CONTRACT_GAME_CNT];
  uint8_t pCnt = 0;
  for (uint8_t g = 0; g < CONTRACT_GAME_CNT; g++) {
    if ((forbiddenGamesMask & (1U << g)) == 0) pool[pCnt++] = g;
  }
  if (pCnt == 0) {
    for (uint8_t g = 0; g < CONTRACT_GAME_CNT; g++) pool[pCnt++] = g;
  }
  uint8_t game = pool[nextRng() % pCnt];

  ChallengeContract c{};
  c.contractId = contractId;
  c.gameId     = game;
  c.difficulty = (uint8_t)diff;
  c.rewardXp   = balancedRewardXp(diff);
  c.state      = CSTATE_ACTIVE;

  uint8_t modMask = allowedModMaskForGame(game);
  // Collect allowed non-Classic modifiers for this game
  uint8_t nonClassic[5];
  uint8_t ncCnt = 0;
  for (uint8_t m = 1; m <= CMOD_SURVIVAL; m++) {
    if (modMask & (1U << m)) nonClassic[ncCnt++] = m;
  }

  uint32_t pick = nextRng();
  if (game == CG_REACTION) {
    c.requiredMod = CMOD_NONE;
    c.targetVal   = calibratedTargetFor(game, diff);
    if (diff == CDIFF_MASTER) {
      c.objective   = OBJ_LIMITED_TRY;
      c.maxAttempts = 3;
    } else {
      c.objective   = OBJ_REACTION_UNDER;
    }
  } else if (diff == CDIFF_STANDARD) {
    c.requiredMod = CMOD_NONE;
    if (gameSupportsWinState(game) && (pick & 1U)) {
      c.objective = OBJ_WIN_MATCH;
      c.targetVal = calibratedTargetFor(game, CDIFF_STANDARD);
    } else {
      c.objective = OBJ_SCORE_TARGET;
      c.targetVal = calibratedTargetFor(game, CDIFF_STANDARD);
    }
  } else if (diff == CDIFF_VETERAN) {
    if (ncCnt > 0 && (pick % 3U) != 0) {
      c.objective   = OBJ_MOD_SCORE;
      c.requiredMod = nonClassic[nextRng() % ncCnt];
      c.targetVal   = calibratedTargetFor(game, CDIFF_VETERAN);
    } else {
      c.objective   = OBJ_LIMITED_TRY;
      c.requiredMod = CMOD_NONE;
      c.maxAttempts = 3;
      c.targetVal   = calibratedTargetFor(game, CDIFF_VETERAN);
    }
  } else { // CDIFF_MASTER
    if (ncCnt > 0 && (pick & 1U)) {
      c.objective   = OBJ_MOD_SCORE;
      c.requiredMod = nonClassic[nextRng() % ncCnt];
      c.maxAttempts = 3;
      c.targetVal   = calibratedTargetFor(game, CDIFF_MASTER);
    } else {
      c.objective   = OBJ_LIMITED_TRY;
      c.requiredMod = CMOD_NONE;
      c.maxAttempts = 2;
      c.targetVal   = calibratedTargetFor(game, CDIFF_MASTER);
    }
  }

  // Final safety fallback guarantee: every generated contract MUST pass validateContract()
  if (!validateContract(c)) {
    c.objective   = (game == CG_REACTION) ? OBJ_REACTION_UNDER : OBJ_SCORE_TARGET;
    c.requiredMod = CMOD_NONE;
    c.maxAttempts = 0;
    c.targetVal   = calibratedTargetFor(game, diff);
  }
  return c;
}

inline void generateContractBoardInBlob(ContractBlob& b, uint32_t dayKey, uint32_t entropy) {
  b.boardGenSeed ^= (entropy * 2654435761UL) ^ (dayKey * 40503UL) ^ (b.nextContractId * 131UL);
  if (b.boardGenSeed == 0) b.boardGenSeed = 0x51A9C23BUL;

  // Avoid repeating games from the previous board when generating a fresh board!
  uint16_t prevGamesMask = 0;
  for (uint8_t i = 0; i < CONTRACT_SLOTS; i++) {
    if (b.slots[i].contractId != 0 && b.slots[i].gameId < CONTRACT_GAME_CNT) {
      prevGamesMask |= (uint16_t)(1U << b.slots[i].gameId);
    }
  }

  uint16_t usedNow = prevGamesMask;
  for (uint8_t s = 0; s < CONTRACT_SLOTS; s++) {
    uint32_t cid = (b.nextContractId == 0) ? 1UL : b.nextContractId;
    b.nextContractId = cid + 1UL;
    b.slots[s] = generateOneContract(cid, (ContractDifficulty)s, usedNow, b.boardGenSeed);
    usedNow |= (uint16_t)(1U << b.slots[s].gameId);
  }
  b.boardDayKey = dayKey;
  b.checksum    = computeContractChecksum(b);
}

// Track attempt consumption on game start/restart (prevents restart farming!)
inline bool onSessionStartInBlob(ContractBlob& b, ActiveGameSession& sess,
                                 uint8_t gameId, uint8_t activeMod, uint32_t nowMs) {
  // If a previous session was never finished (mid-game restart), mark aborted
  if (sess.active && !sess.finished) {
    sess.aborted = true;
  }
  sess.sessionId++;
  sess.gameId   = gameId;
  sess.activeMod= activeMod;
  sess.startMs  = nowMs;
  sess.active   = (gameId < CONTRACT_GAME_CNT);
  sess.finished = false;
  sess.aborted  = false;

  bool changed = false;
  for (uint8_t i = 0; i < CONTRACT_SLOTS; i++) {
    ChallengeContract& c = b.slots[i];
    if (c.state != CSTATE_ACTIVE || c.gameId != gameId) continue;
    // Only count attempt if modifier matches contract requirement
    if (c.requiredMod != CMOD_NONE && c.requiredMod != activeMod) continue;
    if (c.attemptsUsed < 250) {
      c.attemptsUsed++;
      changed = true;
    }
  }
  if (changed) b.checksum = computeContractChecksum(b);
  return changed;
}

// Evaluate objective satisfaction on a VALID completed gameplay session
inline bool doesRunSatisfyContract(const ChallengeContract& c, uint8_t gameId,
                                   int score, bool won, uint8_t usedMod) {
  if (!validateContract(c)) return false;
  if (c.state != CSTATE_ACTIVE || c.gameId != gameId) return false;
  if (c.requiredMod != CMOD_NONE && usedMod != c.requiredMod) return false;
  if (c.maxAttempts > 0 && c.attemptsUsed > c.maxAttempts) return false;

  switch ((ContractObjective)c.objective) {
    case OBJ_SCORE_TARGET:
    case OBJ_MOD_SCORE:
      return score >= (int)c.targetVal;
    case OBJ_REACTION_UNDER:
      return (score > 0) && (score <= (int)c.targetVal);
    case OBJ_WIN_MATCH:
      return won;
    case OBJ_LIMITED_TRY:
      if (gameId == CG_REACTION) return (score > 0) && (score <= (int)c.targetVal);
      return score >= (int)c.targetVal;
    default:
      return false;
  }
}

struct ContractEvalResult {
  uint8_t  completedCount = 0;
  uint16_t xpAwarded      = 0;
  bool     masterCleared  = false;
  bool     sessionValid   = false;
  bool     blobChanged    = false;
};

// Complete session evaluation with strict anti-farming, invalid-session rejection & exact-once rewards!
inline ContractEvalResult onSessionFinishInBlob(ContractBlob& b, ActiveGameSession& sess,
                                                uint8_t gameId, int score, bool won,
                                                uint8_t usedMod, uint32_t nowMs) {
  ContractEvalResult res{};
  // 1. Validate live session integrity (blocks forged/duplicate/unstarted/mismatched finishes!)
  if (!sess.active || sess.finished || sess.gameId != gameId || sess.activeMod != usedMod) {
    return res;
  }
  uint32_t durMs = (nowMs >= sess.startMs) ? (nowMs - sess.startMs) : 0;
  uint32_t minDur = (gameId == CG_REACTION) ? 150UL : MIN_VALID_RUN_MS;
  if (durMs < minDur) {
    sess.finished = true;
    sess.active   = false;
    return res; // Too short -> invalid / aborted run!
  }

  sess.finished    = true;
  sess.active      = false;
  res.sessionValid = true;

  for (uint8_t i = 0; i < CONTRACT_SLOTS; i++) {
    ChallengeContract& c = b.slots[i];
    if (c.state != CSTATE_ACTIVE || c.gameId != gameId) continue;
    if (c.requiredMod != CMOD_NONE && usedMod != c.requiredMod) continue;

    // Update observed best progress safely
    if (score > 0) {
      uint16_t sc16 = (score > 65000) ? 65000U : (uint16_t)score;
      if (gameId == CG_REACTION) {
        if (c.bestProgress == 0 || sc16 < c.bestProgress) { c.bestProgress = sc16; res.blobChanged = true; }
      } else {
        if (sc16 > c.bestProgress) { c.bestProgress = sc16; res.blobChanged = true; }
      }
    }

    if (doesRunSatisfyContract(c, gameId, score, won, usedMod)) {
      c.state = CSTATE_COMPLETED;
      res.blobChanged = true;
      // Strict idempotent reward claim guard (both per-slot flag AND persisted claimedIds ring!)
      if (!c.rewardClaimed && !isContractIdClaimed(b, c.contractId)) {
        c.rewardClaimed = 1;
        recordClaimedContractId(b, c.contractId);
        b.totalCompleted++;
        if (c.difficulty == CDIFF_MASTER && b.masterCleared < 250) {
          b.masterCleared++;
          res.masterCleared = true;
        }
        res.completedCount++;
        res.xpAwarded += c.rewardXp;
      }
    } else if (c.maxAttempts > 0 && c.attemptsUsed >= c.maxAttempts) {
      // Exhausted limited attempts -> contract expires cleanly (blocks restart farming!)
      c.state = CSTATE_EXPIRED;
      res.blobChanged = true;
    }
  }

  if (res.blobChanged) b.checksum = computeContractChecksum(b);
  return res;
}

// ============================================================================
// Validation, Safe Recovery & Lossless V0 -> V1 Migration
// ============================================================================

inline bool validateAndRecoverContractBlob(ContractBlob& b) {
  if (b.magic == CONTRACT_MAGIC_V1 &&
      b.version == CONTRACT_VERSION &&
      b.claimedHead < CLAIMED_ID_RING &&
      b.checksum == computeContractChecksum(b)) {
    bool slotsOk = true;
    for (uint8_t i = 0; i < CONTRACT_SLOTS; i++) {
      if (b.slots[i].contractId != 0 && !validateContract(b.slots[i])) {
        slotsOk = false;
        break;
      }
    }
    if (slotsOk) return true;
  }

  b = ContractBlob{};
  b.checksum = computeContractChecksum(b);
  return false;
}

inline bool migrateContractV0ToV1(const ContractBlobV0& v0, ContractBlob& outV1) {
  if (v0.magic != CONTRACT_MAGIC_V0 || v0.version != 0 ||
      v0.checksum != computeContractV0Checksum(v0)) {
    outV1 = ContractBlob{};
    outV1.checksum = computeContractChecksum(outV1);
    return false;
  }
  outV1 = ContractBlob{};
  outV1.nextContractId = (v0.nextContractId == 0) ? 1UL : v0.nextContractId;
  outV1.totalCompleted = v0.totalCompleted;
  for (uint8_t i = 0; i < CONTRACT_SLOTS; i++) {
    if (validateContract(v0.slots[i])) {
      outV1.slots[i] = v0.slots[i];
      if (v0.slots[i].rewardClaimed) recordClaimedContractId(outV1, v0.slots[i].contractId);
    }
  }
  outV1.checksum = computeContractChecksum(outV1);
  return true;
}

} // namespace ContractMod
