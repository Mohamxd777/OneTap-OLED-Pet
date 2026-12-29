#pragma once
#include <Arduino.h>

// ============================================================================
// evolution/EvolutionTypes.h
// DeskBuddy v1.0 Phase 1 — Core Evolution Types & Extensible XP Event API.
// ============================================================================

namespace EvolutionMod {

enum EvolutionStage : uint8_t {
  EVO_BABY  = 0, // Levels 1..4
  EVO_BUDDY = 1, // Levels 5..9
  EVO_ELITE = 2  // Levels 10+
};

inline const char* stageName(EvolutionStage st) {
  switch (st) {
    case EVO_BABY:  return "Baby Bot";
    case EVO_BUDDY: return "Buddy Bot";
    case EVO_ELITE: return "Elite Bot";
    default:        return "Baby Bot";
  }
}

// Extensible XP Event Interface (Phase 1 core + future phase hooks)
enum XpEvent : uint8_t {
  XP_EVT_PET_TAP      = 0,
  XP_EVT_CUDDLE       = 1,
  XP_EVT_GAME_PLAYED  = 2,
  XP_EVT_LYRICS_TRACK = 3,
  XP_EVT_TOOL_USE     = 4,
  XP_EVT_CUSTOM       = 5
};

inline uint16_t defaultXpForEvent(XpEvent evt) {
  switch (evt) {
    case XP_EVT_PET_TAP:      return 2;
    case XP_EVT_CUDDLE:       return 8;
    case XP_EVT_GAME_PLAYED:  return 10;
    case XP_EVT_LYRICS_TRACK: return 5;
    case XP_EVT_TOOL_USE:     return 4;
    default:                  return 0;
  }
}

inline const char* xpEventName(XpEvent evt) {
  switch (evt) {
    case XP_EVT_PET_TAP:      return "PetTap";
    case XP_EVT_CUDDLE:       return "Cuddle";
    case XP_EVT_GAME_PLAYED:  return "GamePlay";
    case XP_EVT_LYRICS_TRACK: return "LyricsDJ";
    case XP_EVT_TOOL_USE:     return "ToolUse";
    default:                  return "Custom";
  }
}

// Read-only zero-heap snapshot for OLED rendering, WebUI, and /api/status
struct EvolutionSnapshot {
  EvolutionStage stage          = EVO_BABY;
  uint16_t       level          = 1;
  uint32_t       totalXp        = 0;
  uint32_t       xpIntoLevel    = 0;
  uint32_t       xpForNextLevel = 50;
  uint8_t        progressPct    = 0;
  bool           dirty          = false;
  uint32_t       nvsWriteCount  = 0;
};

} // namespace EvolutionMod
