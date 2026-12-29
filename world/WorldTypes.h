#pragma once
#include <Arduino.h>
#include <stdint.h>

// ============================================================================
// world/WorldTypes.h
// DeskBuddy Evolution Phase 1 — The Living World Fixed-Size Types.
//
// Connects DeskBuddy's existing animals, winter scenes, DJ/arcade culture,
// Evolution stage, Achievements, and Boss trophies into 5 discoverable areas!
// Zero heap allocations; all sprites reused from animals/AnimalSprites.h.
// ============================================================================

namespace WorldMod {

enum WorldAreaId : uint8_t {
  AREA_COZY_MEADOW    = 0, // Always unlocked: Cat + Puppy + Bunny meadow & desk home
  AREA_PENGUIN_GLACIER= 1, // Unlock: 2+ Achievements OR Buddy Bot (icy penguins & aurora)
  AREA_WHISPER_WOODS  = 2, // Unlock: 4+ Achievements OR Buddy Bot (Owl, Fox, Bear, Duck)
  AREA_NEON_DJ_PLAZA  = 3, // Unlock: 1+ Boss Defeated OR 5+ Games (DJ Penguin + EQ floor)
  AREA_STARLIGHT_PEAK = 4, // Unlock: Elite Bot OR All 3 Bosses (Observatory + Crown statue)
  AREA_COUNT          = 5
};

enum WorldView : uint8_t {
  WVIEW_MAP = 0, // Connected 5-node World Map Hub
  WVIEW_AREA     // Live 60 FPS interactive Living World Area
};

enum WeatherMood : uint8_t {
  WEATHER_CALM = 0,
  WEATHER_BREEZY,
  WEATHER_MYSTIC // Snowfall / Fireflies / Laser Pulse / Shooting Stars
};

struct WorldAreaDef {
  WorldAreaId id;
  const char* name;
  const char* secretName;
  const char* unlockHint;
  uint16_t    discoveryXp;
};

static const WorldAreaDef WORLD_AREAS[AREA_COUNT] = {
  { AREA_COZY_MEADOW,     "Cozy Meadow",     "Golden Butterfly", "Always Open",      25 },
  { AREA_PENGUIN_GLACIER, "Penguin Glacier", "Polar Aurora",     "2 Ach or Buddy",   30 },
  { AREA_WHISPER_WOODS,   "Whisper Woods",   "Firefly Grove",    "4 Ach or Buddy",   30 },
  { AREA_NEON_DJ_PLAZA,   "Neon DJ Plaza",   "Laser Encore",     "1 Boss or 5 Games",35 },
  { AREA_STARLIGHT_PEAK,  "Starlight Peak",  "Comet Wish",       "Elite or 3 Bosses",45 }
};

inline bool isValidAreaId(int32_t idx) {
  return idx >= 0 && idx < (int32_t)AREA_COUNT;
}

inline const char* areaName(WorldAreaId id) {
  return ((uint8_t)id < AREA_COUNT) ? WORLD_AREAS[(uint8_t)id].name : "World";
}

inline const char* weatherName(WeatherMood w) {
  switch (w) {
    case WEATHER_BREEZY: return "Breezy";
    case WEATHER_MYSTIC: return "Mystic";
    default:             return "Calm";
  }
}

inline uint8_t countAreaBits(uint8_t mask) {
  uint8_t c = 0;
  for (uint8_t i = 0; i < AREA_COUNT; i++) {
    if (mask & (1U << i)) c++;
  }
  return c;
}

// Fixed-size persisted NVS blob stored in isolated namespace "world_v1"
struct WorldBlob {
  uint8_t  version           = 1;
  uint8_t  currentArea       = (uint8_t)AREA_COZY_MEADOW;
  uint8_t  visitedMask       = 1; // Bit i = Area i visited at least once
  uint8_t  discoveryMask     = 0; // Bit i = Hidden secret discovered (idempotent XP!)
  uint16_t totalVisits       = 0;
  uint16_t totalInteractions = 0;
  uint32_t checksum          = 0;
};

inline uint32_t computeWorldChecksum(const WorldBlob& b) {
  const uint8_t* p = reinterpret_cast<const uint8_t*>(&b);
  size_t len = sizeof(WorldBlob) - sizeof(b.checksum);
  uint32_t h = 2166136261UL;
  for (size_t i = 0; i < len; i++) {
    h ^= p[i];
    h *= 16777619UL;
  }
  return h;
}

struct WorldSnapshot {
  WorldAreaId currentArea       = AREA_COZY_MEADOW;
  uint8_t     unlockedMask      = 1;
  uint8_t     visitedMask       = 1;
  uint8_t     discoveryMask     = 0;
  uint8_t     unlockedCount     = 1;
  uint8_t     discoveryCount    = 0;
  uint16_t    totalVisits       = 0;
  uint16_t    totalInteractions = 0;
  bool        dirty             = false;
  uint32_t    nvsWriteCount     = 0;
};

} // namespace WorldMod
