#pragma once
#include <stdint.h>
#include <stddef.h>

// ============================================================================
// world/WorldTypes.h
// DeskBuddy Living World (Phase 1) + Dynamic World Events (Phase 10).
//
// Host-testable (zero Arduino dependency!) so CI regression tests directly
// verify all 15 area-specific events, rarity weights, eligibility rules,
// expiration safety, and lossless WorldBlobV1 -> WorldBlob v2 migration.
// ============================================================================

namespace WorldMod {

// ==================== ORIGINAL 5 LIVING WORLD AREAS (PRESERVED) ====================
enum WorldAreaId : uint8_t {
  AREA_COZY_MEADOW     = 0, // Always unlocked: Cat + Puppy + Bunny meadow & desk home
  AREA_PENGUIN_GLACIER = 1, // Unlock: 2+ Achievements OR Buddy Bot
  AREA_WHISPER_WOODS   = 2, // Unlock: 4+ Achievements OR Buddy Bot
  AREA_NEON_DJ_PLAZA   = 3, // Unlock: 1+ Boss Defeated OR 5+ Games
  AREA_STARLIGHT_PEAK  = 4, // Unlock: Elite Bot OR All 3 Bosses
  AREA_COUNT           = 5
};

enum WorldView : uint8_t {
  WVIEW_MAP = 0, // Connected 5-node World Map Hub
  WVIEW_AREA     // Live 60 FPS interactive Living World Area
};

enum WeatherMood : uint8_t {
  WEATHER_CALM = 0,
  WEATHER_BREEZY,
  WEATHER_MYSTIC
};

struct WorldAreaDef {
  WorldAreaId id;
  const char* name;
  const char* secretName;
  const char* unlockHint;
  uint16_t    discoveryXp;
};

static const WorldAreaDef WORLD_AREAS[AREA_COUNT] = {
  { AREA_COZY_MEADOW,     "Cozy Meadow",     "Golden Butterfly", "Always Open",       25 },
  { AREA_PENGUIN_GLACIER, "Penguin Glacier", "Polar Aurora",     "2 Ach or Buddy",    30 },
  { AREA_WHISPER_WOODS,   "Whisper Woods",   "Firefly Grove",    "4 Ach or Buddy",    30 },
  { AREA_NEON_DJ_PLAZA,   "Neon DJ Plaza",   "Laser Encore",     "1 Boss or 5 Games", 35 },
  { AREA_STARLIGHT_PEAK,  "Starlight Peak",  "Comet Wish",       "Elite or 3 Bosses", 45 }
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

// ==================== PHASE 10: LIVING WORLD EVENTS (15 AREA EVENTS) ====================
enum WorldEventCategory : uint8_t {
  WECAT_ENV         = 0, // Environmental
  WECAT_CHARACTER   = 1, // Character Encounter
  WECAT_DISCOVERY   = 2, // Discovery
  WECAT_CELEBRATION = 3, // Special Celebration
  WECAT_VISUAL      = 4, // Rare Visual
  WECAT_STORY       = 5, // Story-Related
  WECAT_EVOLUTION   = 6, // Evolution-Related
  WECAT_BOND        = 7  // Bond-Related
};

inline const char* worldEventCategoryName(WorldEventCategory c) {
  switch (c) {
    case WECAT_ENV:         return "Environmental";
    case WECAT_CHARACTER:   return "Encounter";
    case WECAT_DISCOVERY:   return "Discovery";
    case WECAT_CELEBRATION: return "Celebration";
    case WECAT_VISUAL:      return "Rare Visual";
    case WECAT_STORY:       return "Story";
    case WECAT_EVOLUTION:   return "Evolution";
    case WECAT_BOND:        return "Bond";
    default:                return "World";
  }
}

enum WorldEventRarity : uint8_t {
  WRAR_COMMON    = 0,
  WRAR_UNCOMMON  = 1,
  WRAR_RARE      = 2,
  WRAR_EPIC      = 3,
  WRAR_LEGENDARY = 4
};

inline const char* worldEventRarityName(WorldEventRarity r) {
  switch (r) {
    case WRAR_UNCOMMON:  return "Uncommon";
    case WRAR_RARE:      return "Rare";
    case WRAR_EPIC:      return "Epic";
    case WRAR_LEGENDARY: return "Legendary";
    default:             return "Common";
  }
}

inline uint8_t worldEventBaseWeight(WorldEventRarity r) {
  switch (r) {
    case WRAR_COMMON:    return 32;
    case WRAR_UNCOMMON:  return 22;
    case WRAR_RARE:      return 15;
    case WRAR_EPIC:      return 9;
    case WRAR_LEGENDARY: return 5;
    default:             return 10;
  }
}

static constexpr uint8_t WEVT_COUNT    = 15;
static constexpr uint8_t WEVT_NONE     = 255;
static constexpr uint8_t WEVT_HIST_CAP = 5;

struct WorldEventDef {
  uint8_t            id;
  WorldAreaId        area;
  const char*        name;
  WorldEventCategory category;
  WorldEventRarity   rarity;
  uint16_t           durationSec;
  uint16_t           rewardXp;
  const char*        condHint;
};

static const WorldEventDef WORLD_EVENTS[WEVT_COUNT] = {
  // Cozy Meadow (0..2)
  {  0, AREA_COZY_MEADOW,     "Firefly Gathering",     WECAT_ENV,         WRAR_COMMON,    60,  20, "Always eligible" },
  {  1, AREA_COZY_MEADOW,     "Petal Bloom",           WECAT_VISUAL,      WRAR_UNCOMMON,  60,  30, "Story Ch.1 or Guardian/Dreamer" },
  {  2, AREA_COZY_MEADOW,     "Meadow Duo Visit",      WECAT_CHARACTER,   WRAR_RARE,      75,  40, "Trusted Bond (Lv3+)" },
  // Penguin Glacier (3..5)
  {  3, AREA_PENGUIN_GLACIER, "Polar Aurora Wave",     WECAT_ENV,         WRAR_COMMON,    60,  25, "Glacier unlocked" },
  {  4, AREA_PENGUIN_GLACIER, "Penguin Parade",        WECAT_CHARACTER,   WRAR_UNCOMMON,  60,  35, "Glacier visited or Playful" },
  {  5, AREA_PENGUIN_GLACIER, "Frozen Relic Glint",    WECAT_DISCOVERY,   WRAR_EPIC,      90,  55, "Explorer Path or 2+ Secrets" },
  // Whisper Woods (6..8)
  {  6, AREA_WHISPER_WOODS,   "Mystic Lantern",        WECAT_STORY,       WRAR_UNCOMMON,  60,  30, "Story Ch.3 unlocked" },
  {  7, AREA_WHISPER_WOODS,   "Forest Owl Choir",      WECAT_CHARACTER,   WRAR_RARE,      75,  45, "Dreamer/Guardian or 3+ Secrets" },
  {  8, AREA_WHISPER_WOODS,   "Hidden Grove Trail",    WECAT_DISCOVERY,   WRAR_EPIC,      90,  55, "Explorer Path or Ascension R1+" },
  // Neon DJ Plaza (9..11)
  {  9, AREA_NEON_DJ_PLAZA,   "Neon Laser Show",       WECAT_VISUAL,      WRAR_UNCOMMON,  60,  30, "Neon DJ Plaza unlocked" },
  { 10, AREA_NEON_DJ_PLAZA,   "Rhythm Overdrive",      WECAT_CELEBRATION, WRAR_RARE,      75,  45, "Champion Path or 1+ Boss" },
  { 11, AREA_NEON_DJ_PLAZA,   "Bass Encore Drop",      WECAT_EVOLUTION,   WRAR_EPIC,      90,  60, "Ascension R2+ or 3+ Cups" },
  // Starlight Peak (12..14)
  { 12, AREA_STARLIGHT_PEAK,  "Meteor Shower",         WECAT_ENV,         WRAR_RARE,      75,  40, "Starlight Peak unlocked" },
  { 13, AREA_STARLIGHT_PEAK,  "Twin Constellation",    WECAT_BOND,        WRAR_EPIC,      90,  65, "Bond Resonance R2+" },
  { 14, AREA_STARLIGHT_PEAK,  "Celestial Convergence", WECAT_CELEBRATION, WRAR_LEGENDARY,120, 100, "Ascension R3+ & Resonance R3+" }
};

struct WorldEventContext {
  uint8_t  unlockedAreaMask = 1;
  uint8_t  visitedAreaMask  = 1;
  uint8_t  worldSecrets     = 0;
  uint8_t  storyMask        = 1;
  uint8_t  personality      = 0; // 0=Playful, 1=Focused, 2=Sleepy, 3=Competitive
  uint8_t  ascRank          = 0; // 0..5
  uint8_t  evoPath          = 0; // 0=None, 1=Guardian, 2=Explorer, 3=Champion, 4=Dreamer
  uint8_t  bondLevel        = 0; // 0..4
  uint8_t  resonanceRank    = 0; // 0..5
  uint8_t  bossesCleared    = 0;
  uint16_t cupsCompleted    = 0;
};

inline bool isWorldEventEligible(uint8_t evtId, const WorldEventContext& c) {
  if (evtId >= WEVT_COUNT) return false;
  const WorldEventDef& d = WORLD_EVENTS[evtId];
  if ((c.unlockedAreaMask & (1U << (uint8_t)d.area)) == 0) return false;
  switch (evtId) {
    case 0:  return true;
    case 1:  return ((c.storyMask & 0x01U) != 0) || c.evoPath == 1 || c.evoPath == 4;
    case 2:  return c.bondLevel >= 2;
    case 3:  return true;
    case 4:  return ((c.visitedAreaMask & (1U << 1)) != 0) || c.personality == 0;
    case 5:  return c.evoPath == 2 || c.worldSecrets >= 2;
    case 6:  return (c.storyMask & (1U << 2)) != 0;
    case 7:  return c.evoPath == 4 || c.evoPath == 1 || c.worldSecrets >= 3;
    case 8:  return c.evoPath == 2 || c.ascRank >= 1;
    case 9:  return true;
    case 10: return c.evoPath == 3 || c.bossesCleared >= 1;
    case 11: return c.ascRank >= 2 || c.cupsCompleted >= 3;
    case 12: return true;
    case 13: return c.resonanceRank >= 2;
    case 14: return c.ascRank >= 3 && c.resonanceRank >= 3;
    default: return false;
  }
}

inline uint16_t eligibleWorldEventMask(const WorldEventContext& c) {
  uint16_t m = 0;
  for (uint8_t i = 0; i < WEVT_COUNT; i++) {
    if (isWorldEventEligible(i, c)) m |= (uint16_t)(1U << i);
  }
  return m;
}

// Fair, bounded weighted selection: Path/Personality affinities + slight undiscovered boost!
inline uint8_t selectWorldEvent(const WorldEventContext& c, uint16_t discoveredMask,
                                uint8_t lastEvtId, uint32_t seed) {
  uint16_t weights[WEVT_COUNT] = {0};
  uint32_t totalW = 0;
  uint8_t  eligCnt = 0;
  for (uint8_t i = 0; i < WEVT_COUNT; i++) {
    if (!isWorldEventEligible(i, c)) continue;
    eligCnt++;
    uint16_t w = worldEventBaseWeight(WORLD_EVENTS[i].rarity);
    // Gentle undiscovered fairness boost so rare/legendary events remain reachable
    if ((discoveredMask & (1U << i)) == 0) w = (uint16_t)(w + 8U);
    // Evolution Path affinity (without locking out other paths!)
    if (c.evoPath == 1 && WORLD_EVENTS[i].area == AREA_COZY_MEADOW)   w = (uint16_t)(w + 6U);
    if (c.evoPath == 2 && WORLD_EVENTS[i].category == WECAT_DISCOVERY)w = (uint16_t)(w + 8U);
    if (c.evoPath == 3 && WORLD_EVENTS[i].area == AREA_NEON_DJ_PLAZA) w = (uint16_t)(w + 8U);
    if (c.evoPath == 4 && WORLD_EVENTS[i].category == WECAT_VISUAL)   w = (uint16_t)(w + 6U);
    weights[i] = w;
    totalW += w;
  }
  if (eligCnt == 0 || totalW == 0) return WEVT_NONE;

  // Anti-repeat: suppress immediate back-to-back repeat when >=2 events are eligible
  if (eligCnt > 1 && lastEvtId < WEVT_COUNT && weights[lastEvtId] > 0) {
    totalW -= weights[lastEvtId];
    weights[lastEvtId] = 0;
  }
  if (totalW == 0) return 0;

  uint32_t pick = seed % totalW;
  uint32_t acc = 0;
  for (uint8_t i = 0; i < WEVT_COUNT; i++) {
    if (weights[i] == 0) continue;
    acc += weights[i];
    if (pick < acc) return i;
  }
  return 0;
}

inline uint8_t popcount16W(uint16_t v) {
  uint8_t c = 0;
  while (v) { v &= (uint16_t)(v - 1U); c++; }
  return c;
}

// Runtime bounded event history entry (temporary session log; zero heap!)
struct WorldEventHistoryEntry {
  uint8_t  evtId      = WEVT_NONE;
  bool     interacted = false;
  uint32_t atMs       = 0;
};

// ==================== LEGACY V1 BLOB (KEPT FOR LOSSLESS V1 -> V2 MIGRATION!) ====================
struct WorldBlobV1 {
  uint8_t  version;
  uint8_t  currentArea;
  uint8_t  visitedMask;
  uint8_t  discoveryMask;
  uint16_t totalVisits;
  uint16_t totalInteractions;
  uint32_t checksum;
};

// ==================== PERSISTED BLOB V2 (NVS "world_v1") ====================
struct WorldBlob {
  uint8_t  version             = 2;
  uint8_t  currentArea         = (uint8_t)AREA_COZY_MEADOW;
  uint8_t  visitedMask         = 1;
  uint8_t  discoveryMask       = 0;
  uint16_t totalVisits         = 0;
  uint16_t totalInteractions   = 0;
  // Phase 10 permanent World Events progression (temporary active event NOT stored!)
  uint16_t eventDiscoveredMask = 0; // Bits 0..14 = permanently discovered world events
  uint16_t eventRewardMask     = 0; // Bits 0..14 = exact-once XP claimed (anti-reboot-farm!)
  uint16_t eventsExperienced   = 0; // Monotonic count of interacted world events
  uint16_t reserved0           = 0;
  uint32_t checksum            = 0;
};

template <typename T>
inline uint32_t computeWorldStructChecksum(const T& b) {
  const uint8_t* p = reinterpret_cast<const uint8_t*>(&b);
  size_t len = sizeof(T) - sizeof(b.checksum);
  uint32_t h = 2166136261UL;
  for (size_t i = 0; i < len; i++) {
    h ^= p[i];
    h *= 16777619UL;
  }
  return h;
}

inline uint32_t computeWorldChecksum(const WorldBlob& b) {
  return computeWorldStructChecksum(b);
}

inline void migrateWorldV1ToV2(const WorldBlobV1& v1, WorldBlob& v2) {
  v2 = WorldBlob{};
  v2.version           = 2;
  v2.currentArea       = isValidAreaId(v1.currentArea) ? v1.currentArea : (uint8_t)AREA_COZY_MEADOW;
  v2.visitedMask       = v1.visitedMask | 1U;
  v2.discoveryMask     = v1.discoveryMask;
  v2.totalVisits       = v1.totalVisits;
  v2.totalInteractions = v1.totalInteractions;
  v2.checksum          = computeWorldChecksum(v2);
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
  uint8_t     activeEventId     = WEVT_NONE;
  uint8_t     eventsDiscovered  = 0;
  uint16_t    eventDiscMask     = 0;
  uint16_t    eventsExperienced = 0;
  bool        dirty             = false;
  uint32_t    nvsWriteCount     = 0;
};

} // namespace WorldMod
