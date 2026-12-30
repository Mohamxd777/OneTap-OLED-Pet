#pragma once
#include <stdint.h>
#include <stddef.h>

// ============================================================================
// life/LifeTypes.h
// DeskBuddy Phase 9 — Autonomous Life Engine Types & Pure Decision Rules.
//
// Host-testable (zero Arduino dependency!) so CI regression tests directly
// verify personality-aware selection, cooldown/battery/game/input guards,
// rollover-safe timing, and anti-repetition logic.
// ============================================================================

namespace LifeMod {

enum LifeMode : uint8_t {
  LIFE_OFF    = 0, // Autonomous actions paused by user
  LIFE_CALM   = 1, // Slower, silent, ultra-subtle idle life
  LIFE_LIVELY = 2, // Full context-aware living companion (default)
  LIFE_MODE_COUNT = 3
};

inline bool isValidLifeMode(int32_t v) {
  return v >= 0 && v < (int32_t)LIFE_MODE_COUNT;
}

inline const char* lifeModeName(LifeMode m) {
  switch (m) {
    case LIFE_OFF:    return "Paused";
    case LIFE_CALM:   return "Calm";
    case LIFE_LIVELY: return "Lively";
    default:          return "Lively";
  }
}

enum LifeState : uint8_t {
  LSTATE_PAUSED     = 0,
  LSTATE_CALM_IDLE  = 1,
  LSTATE_ACTIVE_ACT = 2,
  LSTATE_COOLDOWN   = 3,
  LSTATE_LOW_POWER  = 4,
  LSTATE_BUSY_GUARD = 5
};

inline const char* lifeStateName(LifeState st) {
  switch (st) {
    case LSTATE_PAUSED:     return "PAUSED";
    case LSTATE_CALM_IDLE:  return "CALM_IDLE";
    case LSTATE_ACTIVE_ACT: return "ACTIVE";
    case LSTATE_COOLDOWN:   return "COOLDOWN";
    case LSTATE_LOW_POWER:  return "LOW_BATTERY";
    case LSTATE_BUSY_GUARD: return "USER_PRIORITY";
    default:                return "CALM_IDLE";
  }
}

enum AutoEventKind : uint8_t {
  AEVT_LOOK_AROUND    = 0, // Curious gaze & subtle glance sparkle
  AEVT_PLAY_OBJECT    = 1, // Plays with a visual pixel object (ball/note/star)
  AEVT_WORLD_GAZE     = 2, // Looks toward current Living World area
  AEVT_MEMORY_ECHO    = 3, // Reacts to real recent achievement/exhibit/story/cup
  AEVT_PATH_RESONANCE = 4, // Reacts to Evolution Ascension & Path
  AEVT_BOND_WHISPER   = 5, // Special Bond & Resonance affectionate pulse
  AEVT_RARE_GREETING  = 6, // Returning-session or cozy late-night greeting
  AEVT_ENV_SPARK      = 7, // Small environmental object (firefly/snowflake/star)
  AEVT_ARCADE_HYPE    = 8, // Competitive reaction to real Arcade/Boss/Ghost record
  AEVT_CALM_SETTLE    = 9, // Peaceful return to calm idle
  AEVT_COUNT          = 10
};

inline const char* autoEventName(AutoEventKind k) {
  switch (k) {
    case AEVT_LOOK_AROUND:    return "Curious Look";
    case AEVT_PLAY_OBJECT:    return "Object Play";
    case AEVT_WORLD_GAZE:     return "World Gaze";
    case AEVT_MEMORY_ECHO:    return "Memory Echo";
    case AEVT_PATH_RESONANCE: return "Path Resonance";
    case AEVT_BOND_WHISPER:   return "Bond Whisper";
    case AEVT_RARE_GREETING:  return "Rare Greeting";
    case AEVT_ENV_SPARK:      return "Env Spark";
    case AEVT_ARCADE_HYPE:    return "Arcade Hype";
    case AEVT_CALM_SETTLE:    return "Calm Settle";
    default:                  return "Idle";
  }
}

// Read-only context snapshot gathered from existing DeskBuddy modules
struct LifeContext {
  bool     inPetHome        = true;
  bool     userInputActive  = false;
  bool     inGameOrBoss     = false;
  bool     screenLocked     = false;
  bool     quickSleep       = false;
  bool     secretActive     = false;
  bool     lowBattery       = false;
  bool     criticalBattery  = false;
  bool     wifiOnline       = false;
  bool     bleOnline        = false;
  bool     lateNight        = false;

  uint8_t  personality      = 0; // 0=Playful, 1=Focused, 2=Sleepy, 3=Competitive
  uint8_t  evoStage         = 0; // 0=Baby, 1=Buddy, 2=Elite
  uint8_t  ascRank          = 0; // 0..5
  uint8_t  evoPath          = 0; // 0..4
  uint8_t  bondLevel        = 0; // 0..4
  uint8_t  resonanceRank    = 0; // 0..5
  uint8_t  synergyMask      = 0; // 0..15

  uint8_t  worldArea        = 0; // 0..4
  uint8_t  storyMask        = 1;
  uint8_t  worldSecrets     = 0;
  uint8_t  exhibitsUnlocked = 0;
  uint8_t  tiersUnlocked    = 0;
  uint16_t cupsCompleted    = 0;
  uint8_t  bossesCleared    = 0;
  uint16_t ghostWins        = 0;
  uint16_t returnCount      = 0;

  uint32_t idleDurationMs   = 0; // Rollover-safe time since last physical input
};

// Fixed-size bounded event log entry (zero dynamic heap!)
static constexpr uint8_t LIFE_HISTORY_CAP = 6;

struct LifeEventRecord {
  AutoEventKind kind       = AEVT_CALM_SETTLE;
  uint8_t       pers       = 0;
  uint32_t      atMs       = 0;
  char          detail[30] = "";
};

// Rollover-safe uint32_t elapsed helper
inline uint32_t elapsedMs(uint32_t nowMs, uint32_t prevMs) {
  return (uint32_t)(nowMs - prevMs);
}

// Determine whether Autonomous Life is permitted to run right now (non-intrusive guard!)
inline LifeState evaluateGuardState(LifeMode mode, const LifeContext& ctx) {
  if (mode == LIFE_OFF) return LSTATE_PAUSED;
  if (ctx.criticalBattery) return LSTATE_LOW_POWER;
  if (!ctx.inPetHome || ctx.userInputActive || ctx.inGameOrBoss ||
      ctx.screenLocked || ctx.quickSleep || ctx.secretActive) {
    return LSTATE_BUSY_GUARD;
  }
  return ctx.lowBattery ? LSTATE_LOW_POWER : LSTATE_CALM_IDLE;
}

// Compute context-aware cooldown (ms) — does NOT speed up at higher Evolution/Bond!
inline uint32_t computeCooldownMs(LifeMode mode, const LifeContext& ctx) {
  uint32_t base = (mode == LIFE_CALM) ? 45000UL : 24000UL;
  if (ctx.personality == 1) base += 12000UL; // Focused: quieter, less frequent
  if (ctx.personality == 2) base += 16000UL; // Sleepy: slower, calmer
  if (ctx.lateNight)        base += 14000UL;
  if (ctx.lowBattery)       base = (base * 5UL) / 2UL; // 2.5x power-saving throttle
  return base;
}

// Deterministic, context-aware event selector (zero randomness-only spam, anti-repeat!)
inline AutoEventKind chooseAutonomousEvent(const LifeContext& ctx,
                                           AutoEventKind lastEvt,
                                           uint32_t stepCounter) {
  // Low-battery strictly restricts to ultra-lightweight calm gestures
  if (ctx.lowBattery) {
    return (lastEvt == AEVT_CALM_SETTLE) ? AEVT_LOOK_AROUND : AEVT_CALM_SETTLE;
  }

  // Build weighted candidate table from actual Personality + Evolution + Bond + World state
  AutoEventKind pool[12];
  uint8_t n = 0;
  auto push = [&](AutoEventKind k) {
    if (n < 12) pool[n++] = k;
  };

  // Personality-driven core pool (does NOT duplicate Personality manager!)
  switch (ctx.personality) {
    case 0: // Playful
      push(AEVT_PLAY_OBJECT);
      push(AEVT_ENV_SPARK);
      push(AEVT_LOOK_AROUND);
      push(AEVT_WORLD_GAZE);
      break;
    case 1: // Focused
      push(AEVT_CALM_SETTLE);
      push(AEVT_LOOK_AROUND);
      push(AEVT_WORLD_GAZE);
      break;
    case 2: // Sleepy
      push(AEVT_CALM_SETTLE);
      push(AEVT_LOOK_AROUND);
      push(AEVT_RARE_GREETING);
      break;
    case 3: // Competitive
      push(AEVT_ARCADE_HYPE);
      push(AEVT_PLAY_OBJECT);
      push(AEVT_LOOK_AROUND);
      break;
    default:
      push(AEVT_LOOK_AROUND);
      push(AEVT_CALM_SETTLE);
      break;
  }

  // Real-data contextual expansions (ONLY added when actual progression exists!)
  bool hasRealMemory = (ctx.exhibitsUnlocked > 0) || (ctx.tiersUnlocked > 0) ||
                       (ctx.cupsCompleted > 0) || (ctx.storyMask > 1);
  if (hasRealMemory) push(AEVT_MEMORY_ECHO);

  if (ctx.ascRank >= 1 || ctx.evoPath >= 1) push(AEVT_PATH_RESONANCE);
  if (ctx.bondLevel >= 2 || ctx.resonanceRank >= 1) push(AEVT_BOND_WHISPER);
  if (ctx.bossesCleared > 0 || ctx.cupsCompleted > 0 || ctx.ghostWins > 0) push(AEVT_ARCADE_HYPE);
  if (ctx.worldSecrets > 0 || ctx.worldArea > 0) push(AEVT_ENV_SPARK);
  if (ctx.lateNight || ctx.returnCount > 0 || ctx.idleDurationMs >= 120000UL) push(AEVT_RARE_GREETING);

  // Always include a calm settle anchor so DeskBuddy naturally breathes between acts
  push(AEVT_CALM_SETTLE);

  // Deterministic anti-repeat selection
  uint8_t idx = (uint8_t)(stepCounter % n);
  AutoEventKind chosen = pool[idx];
  if (chosen == lastEvt && n > 1) {
    for (uint8_t off = 1; off < n; off++) {
      AutoEventKind alt = pool[(idx + off) % n];
      if (alt != lastEvt) { chosen = alt; break; }
    }
  }
  return chosen;
}

} // namespace LifeMod
