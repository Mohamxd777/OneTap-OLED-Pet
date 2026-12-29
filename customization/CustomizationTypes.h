#pragma once
#include <Arduino.h>
#include "../evolution/EvolutionTypes.h"

// ============================================================================
// customization/CustomizationTypes.h
// DeskBuddy v1.0 Phase 4 — Lightweight Customization & Secret Event Types.
//
// Zero dynamic heap allocations; Evolution-gated unlocks never alter XP math!
// ============================================================================

namespace CustomMod {

// --- 1. Eye Styles ---
enum EyeStyle : uint8_t {
  EYE_CLASSIC = 0, // Iconic DeskBuddy glossy eyes (Baby+)
  EYE_SPARKLE = 1, // Twinkling corner glints (Baby+)
  EYE_COZY    = 2, // Soft warm half-lids (Baby+)
  EYE_CYBER   = 3, // Crisp scanline visor glints (Buddy+)
  EYE_ROYAL   = 4, // Twin starlight shimmer (Elite+)
  EYE_STYLE_COUNT = 5
};

inline const char* eyeStyleName(EyeStyle e) {
  switch (e) {
    case EYE_CLASSIC: return "Classic";
    case EYE_SPARKLE: return "Sparkle";
    case EYE_COZY:    return "Cozy";
    case EYE_CYBER:   return "Cyber";
    case EYE_ROYAL:   return "Royal";
    default:          return "Classic";
  }
}

inline EvolutionMod::EvolutionStage requiredStageForEye(EyeStyle e) {
  if (e == EYE_ROYAL) return EvolutionMod::EVO_ELITE;
  if (e == EYE_CYBER) return EvolutionMod::EVO_BUDDY;
  return EvolutionMod::EVO_BABY;
}

// --- 2. Accessories (Winter Scarf available immediately!) ---
enum AccessoryId : uint8_t {
  ACC_NONE         = 0, // Clean face (Baby+)
  ACC_WINTER_SCARF = 1, // Cozy knitted winter scarf w/ fluttering fringe (Baby+)
  ACC_BEANIE       = 2, // Warm knitted beanie hat w/ pom-pom (Baby+)
  ACC_SHADES       = 3, // Sleek pixel sunglasses (Baby+)
  ACC_HEADPHONES   = 4, // DJ headphones (Buddy+)
  ACC_CROWN        = 5, // Gleaming Elite crown (Elite+)
  ACC_COUNT        = 6
};

inline const char* accessoryName(AccessoryId a) {
  switch (a) {
    case ACC_NONE:         return "None";
    case ACC_WINTER_SCARF: return "Winter Scarf";
    case ACC_BEANIE:       return "Winter Beanie";
    case ACC_SHADES:       return "Shades";
    case ACC_HEADPHONES:   return "DJ Phones";
    case ACC_CROWN:        return "Elite Crown";
    default:               return "None";
  }
}

inline EvolutionMod::EvolutionStage requiredStageForAccessory(AccessoryId a) {
  if (a == ACC_CROWN)      return EvolutionMod::EVO_ELITE;
  if (a == ACC_HEADPHONES) return EvolutionMod::EVO_BUDDY;
  return EvolutionMod::EVO_BABY;
}

// --- 3. Themes ---
enum ThemeId : uint8_t {
  THEME_CLASSIC    = 0, // Clean minimal frame (Baby+)
  THEME_WINTER_ICE = 1, // Falling snow + corner icicles (Baby+)
  THEME_FOREST     = 2, // Corner pines + drifting fireflies (Baby+)
  THEME_SPACE      = 3, // Twinkling stars + orbiting moon (Buddy+)
  THEME_RETRO      = 4, // Arcade corner brackets + scan ticks (Elite+)
  THEME_COUNT      = 5
};

inline const char* themeName(ThemeId t) {
  switch (t) {
    case THEME_CLASSIC:    return "Classic";
    case THEME_WINTER_ICE: return "Winter Ice";
    case THEME_FOREST:     return "Forest";
    case THEME_SPACE:      return "Space";
    case THEME_RETRO:      return "Retro";
    default:               return "Classic";
  }
}

inline EvolutionMod::EvolutionStage requiredStageForTheme(ThemeId t) {
  if (t == THEME_RETRO) return EvolutionMod::EVO_ELITE;
  if (t == THEME_SPACE) return EvolutionMod::EVO_BUDDY;
  return EvolutionMod::EVO_BABY;
}

// --- 4. Animation Preferences ---
enum IdleCategory : uint8_t {
  IDLE_ALL     = 0, // Emotions + Scenes + Animals
  IDLE_CLASSIC = 1, // Classic Emotions & Cute Scenes only
  IDLE_ANIMALS = 2, // Prioritize Animal Animations
  IDLE_WINTER  = 3, // Prioritize Cozy Winter & Penguins
  IDLE_CAT_COUNT = 4
};

inline const char* idleCategoryName(IdleCategory c) {
  switch (c) {
    case IDLE_ALL:     return "All Mix";
    case IDLE_CLASSIC: return "Classic";
    case IDLE_ANIMALS: return "Animals";
    case IDLE_WINTER:  return "Winter";
    default:           return "All Mix";
  }
}

enum AnimFreq : uint8_t {
  FREQ_LOW    = 0, // Calm & uncommon
  FREQ_NORMAL = 1, // Balanced default
  FREQ_HIGH   = 2, // Lively & frequent
  FREQ_COUNT  = 3
};

inline const char* animFreqName(AnimFreq f) {
  switch (f) {
    case FREQ_LOW:    return "Low";
    case FREQ_NORMAL: return "Normal";
    case FREQ_HIGH:   return "High";
    default:          return "Normal";
  }
}

// --- 5. Secret Events (6 rare local surprises) ---
enum SecretEventId : uint8_t {
  SECRET_NONE          = 0,
  SECRET_PENGUIN_VISIT = 1, // Unexpected penguin waddles in & waves!
  SECRET_TINY_SIDEKICK = 2, // Tiny cat/bunny/duck visits beside DeskBuddy!
  SECRET_WINTER_FLURRY = 3, // Sudden sparkling snowstorm swirl!
  SECRET_FUNNY_HAT     = 4, // DeskBuddy briefly wears a funny party hat!
  SECRET_PENGUIN_SLIP  = 5, // Penguin rushes across, slips on ice & recovers!
  SECRET_ANIMAL_PARADE = 6, // Rare mini animal group parade!
  SECRET_EVENT_COUNT   = 6  // 1..6 valid events
};

inline const char* secretEventName(SecretEventId id) {
  switch (id) {
    case SECRET_PENGUIN_VISIT: return "Penguin Visit";
    case SECRET_TINY_SIDEKICK: return "Tiny Sidekick";
    case SECRET_WINTER_FLURRY: return "Winter Flurry";
    case SECRET_FUNNY_HAT:     return "Funny Hat";
    case SECRET_PENGUIN_SLIP:  return "Penguin Slip";
    case SECRET_ANIMAL_PARADE: return "Mini Parade";
    default:                   return "None";
  }
}

// --- Fixed-size persisted blob (isolated NVS namespace "cust_v1") ---
struct CustomizationBlob {
  uint8_t  version             = 1;
  uint8_t  eyeStyle            = (uint8_t)EYE_CLASSIC;
  uint8_t  accessory           = (uint8_t)ACC_NONE;
  uint8_t  theme               = (uint8_t)THEME_CLASSIC;
  uint8_t  animalsEnabled      = 1;
  uint8_t  secretEventsEnabled = 1;
  uint8_t  idleCategory        = (uint8_t)IDLE_ALL;
  uint8_t  animFreq            = (uint8_t)FREQ_NORMAL;
  uint16_t animalSeenMask      = 0;
  uint16_t secretSeenMask      = 0;
  uint32_t checksum            = 0;
};

inline uint32_t computeCustomChecksum(const CustomizationBlob& b) {
  const uint8_t* p = reinterpret_cast<const uint8_t*>(&b);
  size_t len = sizeof(CustomizationBlob) - sizeof(b.checksum);
  uint32_t h = 2166136261UL;
  for (size_t i = 0; i < len; i++) {
    h ^= p[i];
    h *= 16777619UL;
  }
  return h;
}

struct CustomizationSnapshot {
  EyeStyle      eyeStyle            = EYE_CLASSIC;
  AccessoryId   accessory           = ACC_NONE;
  ThemeId       theme               = THEME_CLASSIC;
  bool          animalsEnabled      = true;
  bool          secretEventsEnabled = true;
  IdleCategory  idleCategory        = IDLE_ALL;
  AnimFreq      animFreq            = FREQ_NORMAL;
  SecretEventId activeSecret        = SECRET_NONE;
  bool          dirty               = false;
  uint32_t      nvsWriteCount       = 0;
};

} // namespace CustomMod
