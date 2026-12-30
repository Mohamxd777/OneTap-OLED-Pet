#pragma once
#include <stdint.h>
#include <stddef.h>
#include "../evolution/EvolutionTypes.h"
#include "FormsTypes.h"

// ============================================================================
// customization/CustomizationTypes.h
// DeskBuddy Phase 4 Customization + Phase 11 Identity Studio Types.
//
// Host-testable (zero Arduino dependency!) so CI regression tests directly
// verify all 6 Identity Presets, 12 Expressions, 6 Ambient Effects,
// Evolution/Bond/World unlock gating, and lossless V1 -> V2 NVS migration.
// ============================================================================

namespace CustomMod {

// --- 1. Eye Styles (PRESERVED) ---
enum EyeStyle : uint8_t {
  EYE_CLASSIC     = 0, // Iconic DeskBuddy glossy eyes (Baby+)
  EYE_SPARKLE     = 1, // Twinkling corner glints (Baby+)
  EYE_COZY        = 2, // Soft warm half-lids (Baby+)
  EYE_CYBER       = 3, // Crisp scanline visor glints (Buddy+)
  EYE_ROYAL       = 4, // Twin starlight shimmer (Elite+)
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

// --- 2. Accessories (6 Original Preserved + 6 Phase 17 Expanded = 12 Total!) ---
enum AccessoryId : uint8_t {
  ACC_NONE            = 0,  // Clean face (Baby+)
  ACC_WINTER_SCARF    = 1,  // Cozy knitted winter scarf w/ fluttering fringe (Baby+)
  ACC_BEANIE          = 2,  // Warm knitted beanie hat w/ pom-pom (Baby+)
  ACC_SHADES          = 3,  // Sleek pixel sunglasses (Baby+)
  ACC_HEADPHONES      = 4,  // DJ headphones (Buddy+)
  ACC_CROWN           = 5,  // Gleaming Elite crown (Elite+)
  // Phase 17 Additions (zero duplicates with existing 0..5!)
  ACC_WIZARD_HAT      = 6,  // Pointed wizard hat w/ expression-reactive star (3 World Sec or Buddy+)
  ACC_ANGEL_HALO      = 7,  // Floating bobbing halo w/ love/happy glow (Bond Lv3+)
  ACC_DEVIL_HORNS     = 8,  // Curved horns w/ playful angry/wink twitch (1+ Boss)
  ACC_FLOWER_CROWN    = 9,  // 3-blossom pixel garland w/ blooming center (1 World Sec or Winter Brz)
  ACC_SPACE_HELMET    = 10, // Rounded visor rim + blinking comm antenna (1 Secret Dim or Elite)
  ACC_BUTTERFLY_WINGS = 11, // Animated outer-edge wings (5+ Ach or Bond Lv4+)
  ACC_COUNT           = 12
};

inline const char* accessoryName(AccessoryId a) {
  switch (a) {
    case ACC_NONE:            return "None";
    case ACC_WINTER_SCARF:    return "Winter Scarf";
    case ACC_BEANIE:          return "Winter Beanie";
    case ACC_SHADES:          return "Shades";
    case ACC_HEADPHONES:      return "DJ Phones";
    case ACC_CROWN:           return "Elite Crown";
    case ACC_WIZARD_HAT:      return "Wizard Hat";
    case ACC_ANGEL_HALO:      return "Angel Halo";
    case ACC_DEVIL_HORNS:     return "Devil Horns";
    case ACC_FLOWER_CROWN:    return "Flower Crown";
    case ACC_SPACE_HELMET:    return "Space Helmet";
    case ACC_BUTTERFLY_WINGS: return "Butterfly Wings";
    default:                  return "None";
  }
}

inline EvolutionMod::EvolutionStage requiredStageForAccessory(AccessoryId a) {
  if (a == ACC_CROWN)      return EvolutionMod::EVO_ELITE;
  if (a == ACC_HEADPHONES) return EvolutionMod::EVO_BUDDY;
  return EvolutionMod::EVO_BABY;
}

// Phase 17 Challenge/Discovery unlock rule for all 12 accessories (preserves 0..5 unchanged!)
inline bool isAccessoryUnlockedForContext(AccessoryId a, const FormUnlockContext& c) {
  switch (a) {
    case ACC_NONE: case ACC_WINTER_SCARF: case ACC_BEANIE: case ACC_SHADES:
      return true;
    case ACC_HEADPHONES:      return c.evoStage >= (uint8_t)EvolutionMod::EVO_BUDDY;
    case ACC_CROWN:           return c.evoStage >= (uint8_t)EvolutionMod::EVO_ELITE;
    case ACC_WIZARD_HAT:      return (c.worldSecrets >= 3U) || (c.evoStage >= (uint8_t)EvolutionMod::EVO_BUDDY);
    case ACC_ANGEL_HALO:      return (c.bondLevel >= 2U);
    case ACC_DEVIL_HORNS:     return (c.bossesCleared >= 1U);
    case ACC_FLOWER_CROWN:    return (c.worldSecrets >= 1U) || (c.winterAchTier >= 1U);
    case ACC_SPACE_HELMET:    return (c.dimsDiscovered >= 1U) || (c.evoStage >= (uint8_t)EvolutionMod::EVO_ELITE);
    case ACC_BUTTERFLY_WINGS: return (c.achCount >= 5U) || (c.bondLevel >= 3U);
    default:                  return false;
  }
}

// Strict monochrome OLED bounding boxes for all 12 accessories (verified inside [0..127] x [0..63])
inline OledRectBounds accessoryOledBounds(AccessoryId a) {
  switch (a) {
    case ACC_WINTER_SCARF:    return { 16, 41, 112, 63 };
    case ACC_BEANIE:          return { 28,  0,  99, 10 };
    case ACC_SHADES:          return { 16, 17, 112, 32 };
    case ACC_HEADPHONES:      return {  4,  2, 123, 41 };
    case ACC_CROWN:           return { 48,  0,  79, 12 };
    case ACC_WIZARD_HAT:      return { 40,  0,  88, 11 };
    case ACC_ANGEL_HALO:      return { 48,  0,  80,  7 };
    case ACC_DEVIL_HORNS:     return { 26,  1, 101, 11 };
    case ACC_FLOWER_CROWN:    return { 34,  0,  94,  9 };
    case ACC_SPACE_HELMET:    return {  4,  0, 123, 52 };
    case ACC_BUTTERFLY_WINGS: return {  1, 20, 126, 45 };
    default:                  return {  0,  0,   0,  0 };
  }
}

// Form + Accessory visual compatibility rule:
// Butterfly Wings and Apex Champion both ornament outer edges (x=1..13 & 114..126),
// so resolveEffectiveAccessory() falls back safely without erasing user's saved accessory!
inline bool isAccessoryCompatibleWithForm(AccessoryId a, AlternateFormId f) {
  if (a == ACC_BUTTERFLY_WINGS && f == FORM_CHAMPION) return false;
  return true;
}

inline AccessoryId resolveEffectiveAccessory(AccessoryId a, AlternateFormId f) {
  if ((uint8_t)a >= ACC_COUNT) return ACC_NONE;
  return isAccessoryCompatibleWithForm(a, f) ? a : ACC_NONE;
}

// --- 3. Themes (PRESERVED) ---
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

// --- 4. Animation Preferences (PRESERVED) ---
enum IdleCategory : uint8_t {
  IDLE_ALL       = 0, // Emotions + Scenes + Animals
  IDLE_CLASSIC   = 1, // Classic Emotions & Cute Scenes only
  IDLE_ANIMALS   = 2, // Prioritize Animal Animations
  IDLE_WINTER    = 3, // Prioritize Cozy Winter & Penguins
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

// --- 5. Secret Events (PRESERVED) ---
enum SecretEventId : uint8_t {
  SECRET_NONE          = 0,
  SECRET_PENGUIN_VISIT = 1,
  SECRET_TINY_SIDEKICK = 2,
  SECRET_WINTER_FLURRY = 3,
  SECRET_FUNNY_HAT     = 4,
  SECRET_PENGUIN_SLIP  = 5,
  SECRET_ANIMAL_PARADE = 6,
  SECRET_EVENT_COUNT   = 6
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

// ==================== PHASE 11: IDENTITY STUDIO ====================

// Read-only progression signals for authentic unlocks (NEVER fabricates unlock history!)
struct IdentityUnlockContext {
  uint8_t evoStage      = 0; // 0=Baby, 1=Buddy, 2=Elite
  uint8_t ascRank       = 0; // 0..5
  uint8_t evoPath       = 0; // 0=None, 1=Guardian, 2=Explorer, 3=Champion, 4=Dreamer
  uint8_t bondLevel     = 0; // 0..4
  uint8_t resonanceRank = 0; // 0..5
  uint8_t bossesCleared = 0; // 0..3
  uint8_t worldSecrets  = 0; // 0..5
  uint8_t achCount      = 0; // 0..14
};

// --- 6. Structured Expression Collection (12 Expressions reusing existing Emotion faces!) ---
enum ExpressionId : uint8_t {
  EXPR_HAPPY      = 0,  // Core: Happy (EMO_HAPPY=1)
  EXPR_CURIOUS    = 1,  // Core: Curious (EMO_NORMAL=0)
  EXPR_SLEEPY     = 2,  // Core: Sleepy (EMO_SLEEPY=7)
  EXPR_PLAYFUL    = 3,  // Core: Playful (EMO_WINK=10)
  EXPR_SURPRISED  = 4,  // Core: Surprised (EMO_SURPRISED=6)
  EXPR_FOCUSED    = 5,  // Core: Focused (EMO_SUSPICIOUS=8)
  EXPR_PROUD      = 6,  // Core/Milestone: Proud (EMO_COOL=12 + glint)
  EXPR_SHY_BLUSH  = 7,  // Rare/World: Shy Blush (EMO_SHY=13 + shimmer)
  EXPR_STARRY     = 8,  // Rare/Evo: Starry Wonder (EMO_STARRY=11)
  EXPR_SOULBOUND  = 9,  // Bond: Soulbound Love (EMO_LOVE=2 + aura hearts)
  EXPR_ASCENDED   = 10, // Evolution: Ascended Radiance (EMO_STARRY=11 + orbital halo)
  EXPR_CELESTIAL  = 11, // Bond+Evo: Celestial Harmony (EMO_HAPPY=1 + starlight crest)
  EXPR_COUNT      = 12
};

struct ExpressionDef {
  ExpressionId id;
  const char*  name;
  const char*  category;
  uint8_t      baseEmotion; // Maps directly onto existing Emotion enum (0..13)
  uint8_t      auraStyle;   // 0=none, 1=glint, 2=shimmer, 3=hearts, 4=halo, 5=crest
  const char*  unlockHint;
};

static const ExpressionDef EXPRESSION_DEFS[EXPR_COUNT] = {
  { EXPR_HAPPY,     "Happy Smile",     "Happy",     1,  0, "Always unlocked" },
  { EXPR_CURIOUS,   "Curious Gaze",    "Curious",   0,  0, "Always unlocked" },
  { EXPR_SLEEPY,    "Cozy Sleepy",     "Sleepy",    7,  0, "Always unlocked" },
  { EXPR_PLAYFUL,   "Playful Wink",    "Playful",   10, 0, "Always unlocked" },
  { EXPR_SURPRISED, "Bright Surprise", "Surprised", 6,  0, "Always unlocked" },
  { EXPR_FOCUSED,   "Focused Lock",    "Focused",   8,  0, "Always unlocked" },
  { EXPR_PROUD,     "Proud Shades",    "Proud",     12, 1, "1+ Boss or 5+ Achievements" },
  { EXPR_SHY_BLUSH, "Meadow Blush",    "Rare",      13, 2, "3+ Living World Secrets" },
  { EXPR_STARRY,    "Starry Wonder",   "Rare",      11, 1, "Buddy Bot Evolution" },
  { EXPR_SOULBOUND, "Soulbound Love",  "Bond",      2,  3, "Trusted Bond (Lv3+)" },
  { EXPR_ASCENDED,  "Ascended Glow",   "Evolution", 11, 4, "Evolution Ascension R1+" },
  { EXPR_CELESTIAL, "Celestial Crown", "Evolution", 1,  5, "Ascension R2+ & Resonance R2+" }
};

inline const char* expressionName(ExpressionId e) {
  return ((uint8_t)e < EXPR_COUNT) ? EXPRESSION_DEFS[(uint8_t)e].name : "Curious Gaze";
}

inline bool isExpressionUnlocked(ExpressionId e, const IdentityUnlockContext& c) {
  switch (e) {
    case EXPR_HAPPY: case EXPR_CURIOUS: case EXPR_SLEEPY:
    case EXPR_PLAYFUL: case EXPR_SURPRISED: case EXPR_FOCUSED:
      return true;
    case EXPR_PROUD:     return (c.bossesCleared >= 1) || (c.achCount >= 5);
    case EXPR_SHY_BLUSH: return (c.worldSecrets >= 3);
    case EXPR_STARRY:    return (c.evoStage >= 1);
    case EXPR_SOULBOUND: return (c.bondLevel >= 2);
    case EXPR_ASCENDED:  return (c.ascRank >= 1);
    case EXPR_CELESTIAL: return (c.ascRank >= 2) && (c.resonanceRank >= 2);
    default:             return false;
  }
}

// --- 7. Greeting Styles (Affects actual Home greeting caption & tone!) ---
enum GreetingStyle : uint8_t {
  GREET_WARM      = 0, // Always: "Hi buddy!"
  GREET_COZY      = 1, // Always: "Cozy desk vibes"
  GREET_HYPE      = 2, // Always: "Let's crush it!"
  GREET_WORLD     = 3, // 2+ World Secrets or Explorer/Guardian: "Realm awaits!"
  GREET_SOULBOUND = 4, // Trusted Bond (Lv3+): "Always with you"
  GREET_CELESTIAL = 5, // Ascension R1+ or Resonance R2+: "Starlight ready"
  GREET_COUNT     = 6
};

inline const char* greetingStyleName(GreetingStyle g) {
  switch (g) {
    case GREET_COZY:      return "Cozy";
    case GREET_HYPE:      return "Hype";
    case GREET_WORLD:     return "Explorer";
    case GREET_SOULBOUND: return "Soulbound";
    case GREET_CELESTIAL: return "Celestial";
    default:              return "Warm";
  }
}

inline const char* greetingCaption(GreetingStyle g) {
  switch (g) {
    case GREET_COZY:      return "Cozy desk vibes";
    case GREET_HYPE:      return "Ready to win!";
    case GREET_WORLD:     return "Realm awaits!";
    case GREET_SOULBOUND: return "Always with you";
    case GREET_CELESTIAL: return "Starlight synced";
    default:              return "Hi buddy!";
  }
}

inline bool isGreetingUnlocked(GreetingStyle g, const IdentityUnlockContext& c) {
  switch (g) {
    case GREET_WARM: case GREET_COZY: case GREET_HYPE: return true;
    case GREET_WORLD:     return (c.worldSecrets >= 2) || (c.evoPath == 1) || (c.evoPath == 2);
    case GREET_SOULBOUND: return (c.bondLevel >= 2);
    case GREET_CELESTIAL: return (c.ascRank >= 1) || (c.resonanceRank >= 2);
    default:              return false;
  }
}

// --- 8. Reaction Intensity (Scales actual tap hold duration & sound energy!) ---
enum ReactionIntensity : uint8_t {
  REACT_SUBTLE     = 0, // Calm, short holds, quieter chime
  REACT_BALANCED   = 1, // Standard DeskBuddy feel
  REACT_EXPRESSIVE = 2, // Lively, extended holds & energetic sparkle
  REACT_COUNT      = 3
};

inline const char* reactionIntensityName(ReactionIntensity r) {
  switch (r) {
    case REACT_SUBTLE:     return "Subtle";
    case REACT_EXPRESSIVE: return "Expressive";
    default:               return "Balanced";
  }
}

// --- 9. Ambient Visual Effects (Live 60 FPS OLED + WebUI Canvas overlays!) ---
enum AmbientEffectId : uint8_t {
  FX_NONE      = 0, // Clean face (Always)
  FX_SPARKLES  = 1, // Gentle floating corner glints (Always)
  FX_SNOW_DUST = 2, // Cozy soft drifting snow motes (Always)
  FX_FIREFLIES = 3, // Floating meadow fireflies (2+ World Secrets or Explorer/Guardian)
  FX_PULSE     = 4, // Arena rhythm pulse ticks (1+ Boss or Champion)
  FX_CELESTIAL = 5, // Orbital starlight aura (Ascension R2+ or Resonance R2+)
  FX_COUNT     = 6
};

inline const char* ambientEffectName(AmbientEffectId fx) {
  switch (fx) {
    case FX_SPARKLES:  return "Sparkles";
    case FX_SNOW_DUST: return "Snow Dust";
    case FX_FIREFLIES: return "Fireflies";
    case FX_PULSE:     return "Pulse Ticks";
    case FX_CELESTIAL: return "Celestial Aura";
    default:           return "None";
  }
}

inline bool isAmbientUnlocked(AmbientEffectId fx, const IdentityUnlockContext& c) {
  switch (fx) {
    case FX_NONE: case FX_SPARKLES: case FX_SNOW_DUST: return true;
    case FX_FIREFLIES: return (c.worldSecrets >= 2) || (c.evoPath == 1) || (c.evoPath == 2);
    case FX_PULSE:     return (c.bossesCleared >= 1) || (c.evoPath == 3);
    case FX_CELESTIAL: return (c.ascRank >= 2) || (c.resonanceRank >= 2);
    default:           return false;
  }
}

// --- 10. Favorite Idle Animation (Biases Home idle showcase cleanly!) ---
enum FavoriteIdleId : uint8_t {
  FAV_IDLE_AUTO    = 0, // Natural Personality/Category mix
  FAV_IDLE_READING = 1, // Cute Scene: Reading Book (id 1)
  FAV_IDLE_COFFEE  = 2, // Cute Scene: Coffee Break (id 3)
  FAV_IDLE_PARTY   = 3, // Cute Scene: Party Confetti (id 15)
  FAV_IDLE_OCEAN   = 4, // Cute Scene: Ocean Wave (id 26)
  FAV_IDLE_STARS   = 5, // Cute Scene: Shooting Stars (id 27)
  FAV_IDLE_RETRO   = 6, // Cute Scene: Retro Game (id 28)
  FAV_IDLE_PENGUIN = 7, // Animal Scene: Penguin Winter (ani 0)
  FAV_IDLE_COUNT   = 8
};

inline const char* favoriteIdleName(FavoriteIdleId f) {
  switch (f) {
    case FAV_IDLE_READING: return "Reading Book";
    case FAV_IDLE_COFFEE:  return "Coffee Break";
    case FAV_IDLE_PARTY:   return "Party Confetti";
    case FAV_IDLE_OCEAN:   return "Ocean Wave";
    case FAV_IDLE_STARS:   return "Shooting Stars";
    case FAV_IDLE_RETRO:   return "Retro Game";
    case FAV_IDLE_PENGUIN: return "Penguin Winter";
    default:               return "Auto Mix";
  }
}

// --- 11. Identity Presets (6 Curated Presets + Custom State) ---
enum IdentityPresetId : uint8_t {
  PRESET_COZY      = 0, // Always unlocked
  PRESET_PLAYFUL   = 1, // Always unlocked
  PRESET_EXPLORER  = 2, // 3+ World Secrets or Explorer Path
  PRESET_CHAMPION  = 3, // 1+ Boss Cleared or Champion Path
  PRESET_DREAMER   = 4, // Trusted Bond (Lv3+) or Dreamer Path
  PRESET_CELESTIAL = 5, // Ascension R2+ or Bond Resonance R2+
  PRESET_COUNT     = 6, // 0..5 selectable presets
  PRESET_CUSTOM    = 6  // Set automatically after manual edits
};

struct IdentityPresetDef {
  IdentityPresetId  id;
  const char*       name;
  const char*       unlockHint;
  ThemeId           theme;
  AccessoryId       accessory;
  EyeStyle          eyeStyle;
  ExpressionId      expression;
  GreetingStyle     greeting;
  ReactionIntensity intensity;
  AmbientEffectId   ambient;
  IdleCategory      idleCat;
  AnimFreq          animFreq;
  FavoriteIdleId    favIdle;
};

static const IdentityPresetDef IDENTITY_PRESETS[PRESET_COUNT] = {
  { PRESET_COZY,      "Cozy",      "Always unlocked",
    THEME_WINTER_ICE, ACC_WINTER_SCARF, EYE_COZY,    EXPR_SLEEPY,    GREET_COZY,      REACT_SUBTLE,     FX_SNOW_DUST, IDLE_WINTER,  FREQ_LOW,    FAV_IDLE_PENGUIN },
  { PRESET_PLAYFUL,   "Playful",   "Always unlocked",
    THEME_CLASSIC,    ACC_NONE,         EYE_SPARKLE, EXPR_HAPPY,     GREET_WARM,      REACT_EXPRESSIVE, FX_SPARKLES,  IDLE_ALL,     FREQ_HIGH,   FAV_IDLE_PARTY   },
  { PRESET_EXPLORER,  "Explorer",  "3+ Secrets or Explorer Path",
    THEME_FOREST,     ACC_BEANIE,       EYE_SPARKLE, EXPR_CURIOUS,   GREET_WORLD,     REACT_BALANCED,   FX_FIREFLIES, IDLE_ANIMALS, FREQ_NORMAL, FAV_IDLE_OCEAN   },
  { PRESET_CHAMPION,  "Champion",  "1+ Boss or Champion Path",
    THEME_RETRO,      ACC_SHADES,       EYE_CYBER,   EXPR_PROUD,     GREET_HYPE,      REACT_EXPRESSIVE, FX_PULSE,     IDLE_CLASSIC, FREQ_HIGH,   FAV_IDLE_RETRO   },
  { PRESET_DREAMER,   "Dreamer",   "Trusted Bond or Dreamer Path",
    THEME_SPACE,      ACC_HEADPHONES,   EYE_SPARKLE, EXPR_STARRY,    GREET_SOULBOUND, REACT_BALANCED,   FX_SPARKLES,  IDLE_ALL,     FREQ_NORMAL, FAV_IDLE_STARS   },
  { PRESET_CELESTIAL, "Celestial", "Ascension R2+ or Resonance R2+",
    THEME_SPACE,      ACC_CROWN,        EYE_ROYAL,   EXPR_CELESTIAL, GREET_CELESTIAL, REACT_EXPRESSIVE, FX_CELESTIAL, IDLE_ALL,     FREQ_NORMAL, FAV_IDLE_STARS   }
};

inline const char* identityPresetName(uint8_t id) {
  if (id < PRESET_COUNT) return IDENTITY_PRESETS[id].name;
  return "Custom";
}

inline bool isPresetUnlocked(IdentityPresetId p, const IdentityUnlockContext& c) {
  switch (p) {
    case PRESET_COZY:      return true;
    case PRESET_PLAYFUL:   return true;
    case PRESET_EXPLORER:  return (c.worldSecrets >= 3) || (c.evoPath == 2);
    case PRESET_CHAMPION:  return (c.bossesCleared >= 1) || (c.evoPath == 3);
    case PRESET_DREAMER:   return (c.bondLevel >= 2) || (c.evoPath == 4);
    case PRESET_CELESTIAL: return (c.ascRank >= 2) || (c.resonanceRank >= 2);
    default:               return false;
  }
}

// ==================== LEGACY V1 BLOB (PRESERVED FOR LOSSLESS V1 -> V2 MIGRATION!) ====================
struct CustomizationBlobV1 {
  uint8_t  version;
  uint8_t  eyeStyle;
  uint8_t  accessory;
  uint8_t  theme;
  uint8_t  animalsEnabled;
  uint8_t  secretEventsEnabled;
  uint8_t  idleCategory;
  uint8_t  animFreq;
  uint16_t animalSeenMask;
  uint16_t secretSeenMask;
  uint32_t checksum;
};

// ==================== PERSISTED BLOB V2 (NVS "cust_v1") ====================
struct CustomizationBlob {
  uint8_t  version             = 2;
  uint8_t  eyeStyle            = (uint8_t)EYE_CLASSIC;
  uint8_t  accessory           = (uint8_t)ACC_NONE;
  uint8_t  theme               = (uint8_t)THEME_CLASSIC;
  uint8_t  animalsEnabled      = 1;
  uint8_t  secretEventsEnabled = 1;
  uint8_t  idleCategory        = (uint8_t)IDLE_ALL;
  uint8_t  animFreq            = (uint8_t)FREQ_NORMAL;
  uint16_t animalSeenMask      = 0;
  uint16_t secretSeenMask      = 0;
  // Phase 11 Identity Studio fields
  uint8_t  presetId            = (uint8_t)PRESET_CUSTOM;
  uint8_t  preferredExpr       = (uint8_t)EXPR_CURIOUS;
  uint8_t  greetingStyle       = (uint8_t)GREET_WARM;
  uint8_t  reactionIntensity   = (uint8_t)REACT_BALANCED;
  uint8_t  ambientEffect       = (uint8_t)FX_NONE;
  uint8_t  favoriteIdle        = (uint8_t)FAV_IDLE_AUTO;
  uint16_t reserved0           = 0;
  uint32_t checksum            = 0;
};

template <typename T>
inline uint32_t computeCustomStructChecksum(const T& b) {
  const uint8_t* p = reinterpret_cast<const uint8_t*>(&b);
  size_t len = sizeof(T) - sizeof(b.checksum);
  uint32_t h = 2166136261UL;
  for (size_t i = 0; i < len; i++) {
    h ^= p[i];
    h *= 16777619UL;
  }
  return h;
}

inline uint32_t computeCustomChecksum(const CustomizationBlob& b) {
  return computeCustomStructChecksum(b);
}

inline void migrateCustomV1ToV2(const CustomizationBlobV1& v1, CustomizationBlob& v2) {
  v2 = CustomizationBlob{};
  v2.version             = 2;
  v2.eyeStyle            = (v1.eyeStyle < EYE_STYLE_COUNT) ? v1.eyeStyle : (uint8_t)EYE_CLASSIC;
  v2.accessory           = (v1.accessory < ACC_COUNT) ? v1.accessory : (uint8_t)ACC_NONE;
  v2.theme               = (v1.theme < THEME_COUNT) ? v1.theme : (uint8_t)THEME_CLASSIC;
  v2.animalsEnabled      = v1.animalsEnabled ? 1 : 0;
  v2.secretEventsEnabled = v1.secretEventsEnabled ? 1 : 0;
  v2.idleCategory        = (v1.idleCategory < IDLE_CAT_COUNT) ? v1.idleCategory : (uint8_t)IDLE_ALL;
  v2.animFreq            = (v1.animFreq < FREQ_COUNT) ? v1.animFreq : (uint8_t)FREQ_NORMAL;
  v2.animalSeenMask      = v1.animalSeenMask;
  v2.secretSeenMask      = v1.secretSeenMask;
  v2.presetId            = (uint8_t)PRESET_CUSTOM;
  v2.preferredExpr       = (uint8_t)EXPR_CURIOUS;
  v2.greetingStyle       = (uint8_t)GREET_WARM;
  v2.reactionIntensity   = (uint8_t)REACT_BALANCED;
  v2.ambientEffect       = (uint8_t)FX_NONE;
  v2.favoriteIdle        = (uint8_t)FAV_IDLE_AUTO;
  v2.checksum            = computeCustomChecksum(v2);
}

struct CustomizationSnapshot {
  EyeStyle          eyeStyle            = EYE_CLASSIC;
  AccessoryId       accessory           = ACC_NONE;
  ThemeId           theme               = THEME_CLASSIC;
  bool              animalsEnabled      = true;
  bool              secretEventsEnabled = true;
  IdleCategory      idleCategory        = IDLE_ALL;
  AnimFreq          animFreq            = FREQ_NORMAL;
  SecretEventId     activeSecret        = SECRET_NONE;
  uint8_t           presetId            = (uint8_t)PRESET_CUSTOM;
  ExpressionId      preferredExpr       = EXPR_CURIOUS;
  GreetingStyle     greetingStyle       = GREET_WARM;
  ReactionIntensity reactionIntensity   = REACT_BALANCED;
  AmbientEffectId   ambientEffect       = FX_NONE;
  FavoriteIdleId    favoriteIdle        = FAV_IDLE_AUTO;
  bool              dirty               = false;
  uint32_t          nvsWriteCount       = 0;
};

} // namespace CustomMod
