#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

// ============================================================================
// customization/FormsTypes.h
// DeskBuddy Evolution Phase 17 — Alternate Forms & Accessory Expansion Logic.
//
// Pure C++17 portable types (zero Arduino/OLED dependencies!) so both
// ESP32-C3 firmware and host C++17 CI unit tests execute identical form
// unlock rules, compatibility fallbacks, OLED bounding box checks, and
// lossless FormBlobV0 -> FormBlob v1 migration/recovery.
//
// Display-agnostic accent metadata prepares cleanly for future displays
// without assuming or inventing any unverified display hardware.
// ============================================================================

namespace CustomMod {

static constexpr uint32_t FORM_MAGIC_V0  = 0x46524D30UL; // 'FRM0' (migration compat)
static constexpr uint32_t FORM_MAGIC_V1  = 0x46524D31UL; // 'FRM1'
static constexpr uint8_t  FORM_VERSION   = 1;
static constexpr uint8_t  FORM_COUNT     = 6;            // Standard + 5 Alternate Forms

// Display-agnostic semantic accent hint (maps to SSD1306_WHITE on monochrome 128x64)
enum RenderAccentHint : uint8_t {
  ACCENT_PRIMARY = 0,
  ACCENT_CYAN    = 1,
  ACCENT_GOLD    = 2,
  ACCENT_ROSE    = 3,
  ACCENT_VIOLET  = 4,
  ACCENT_EMERALD = 5
};

enum AlternateFormId : uint8_t {
  FORM_STANDARD = 0, // Preserves 100% original DeskBuddy behavior
  FORM_GUARDIAN = 1, // Aegis Guardian (protective shield silhouette, warm resolute behavior)
  FORM_EXPLORER = 2, // Rift Pathfinder (compass & scan arc, curious world-biased idle)
  FORM_CHAMPION = 3, // Apex Champion (victory wing silhouette, hype game reactions)
  FORM_DREAMER  = 4, // Astral Dreamer (crescent moon & dream motes, serene slow cadence)
  FORM_PHANTOM  = 5  // Rare Secret Form: Chrono Phantom (dimensional orbital phase rings)
};

// Safe monochrome OLED bounding rectangle (must remain inside [0..127] x [0..63])
struct OledRectBounds {
  int16_t x0, y0, x1, y1;
};

struct AlternateFormDef {
  AlternateFormId  id;
  const char*      code;
  const char*      name;
  const char*      shortTag;
  uint8_t          homeEmotion;       // Preferred base Emotion raw (0..13)
  uint8_t          tapEmotion;        // Form-specific tap reaction Emotion raw
  uint8_t          fallbackEmotion;   // Safe fallback Emotion if special anim unavailable
  uint8_t          idlePacePct;       // Idle duration multiplier % (100=normal, 125=calm, 85=lively)
  uint8_t          cuddleBonusPct;    // Cuddle hold scale %
  bool             usesOuterSideWings;// True if form renders outer-edge wing ornaments
  bool             isSecret;          // Hidden rare form flag
  RenderAccentHint accent;
  const char*      caption;           // Form-specific personality reaction caption
  const char*      unlockHint;
  OledRectBounds   bounds;            // Worst-case monochrome drawing bounds
};

static constexpr AlternateFormDef ALTERNATE_FORM_DEFS[FORM_COUNT] = {
  { FORM_STANDARD, "FRM-STD", "Classic Form",    "STD",  0,  1,  0, 100, 100, false, false, ACCENT_PRIMARY,
    "DeskBuddy Classic", "Always unlocked",              {  0,  0, 127, 63 } },
  { FORM_GUARDIAN, "FRM-GRD", "Aegis Guardian",  "GRD",  1, 10,  0, 110, 125, false, false, ACCENT_EMERALD,
    "Desk guarded!",     "Bond Lv3+ & (Guard/Focus)",    {  2, 12, 125, 52 } },
  { FORM_EXPLORER, "FRM-EXP", "Rift Pathfinder", "EXP", 11,  6,  0,  95, 100, false, false, ACCENT_CYAN,
    "Charting rifts!",   "3 World Sec & (Exp/1 Dim)",    {  2, 10, 125, 58 } },
  { FORM_CHAMPION, "FRM-CHP", "Apex Champion",   "CHP", 12, 10,  1,  85, 105, true,  false, ACCENT_GOLD,
    "Peak focus!",       "1 Boss + 1 Cup + (Chp/Slv)",   {  2, 20, 125, 44 } },
  { FORM_DREAMER,  "FRM-DRM", "Astral Dreamer",  "DRM", 13, 11,  7, 125, 120, false, false, ACCENT_ROSE,
    "Starlight dreams",  "Resonance R1+ & (Drm/Ch.5)",   {  4, 12, 123, 52 } },
  { FORM_PHANTOM,  "FRM-SEC", "Chrono Phantom",  "SEC", 11, 11, 12, 100, 115, false, true,  ACCENT_VIOLET,
    "Time synced!",      "1 Dim + Asc R2 + Res R2 + Plt",{  2,  6, 125, 58 } }
};

// Aggregated read-only unlock signals for Alternate Forms & Expanded Accessories
struct FormUnlockContext {
  uint8_t  evoStage       = 0; // 0=Baby, 1=Buddy, 2=Elite
  uint8_t  ascRank        = 0; // 0..5
  uint8_t  evoPath        = 0; // 0..4 (1=Guard, 2=Exp, 3=Champ, 4=Dream)
  uint8_t  bondLevel      = 0; // 0..4 (2=Trusted, 3=Close, 4=Legendary)
  uint8_t  resonanceRank  = 0; // 0..5
  bool     storyCh5Done   = false;
  uint8_t  worldSecrets   = 0; // 0..5
  uint8_t  bossesCleared  = 0; // 0..3
  uint16_t cupsCompleted  = 0;
  uint8_t  achCount       = 0; // 0..14
  uint8_t  platinumCount  = 0; // 0..14
  uint8_t  focusAchTier   = 0; // ACH_FOCUS_MASTER tier (0..4)
  uint8_t  winterAchTier  = 0; // ACH_WINTER_FRIEND tier (0..4)
  uint8_t  bossAchTier    = 0; // ACH_BOSS_SLAYER tier (0..4)
  uint8_t  dimsDiscovered = 0; // Phase 16 Secret Dimensions discovered (0..4)
};

// Legacy V0 form blob layout for lossless V0 -> V1 migration verification
struct FormBlobV0 {
  uint32_t magic;
  uint8_t  version;
  uint8_t  activeForm;
  uint8_t  unlockedMask;
  uint8_t  reserved;
  uint32_t checksum;
};

// Versioned V1 persisted blob stored in isolated NVS namespace "form_v1"
struct FormBlob {
  uint32_t magic          = FORM_MAGIC_V1;
  uint8_t  version        = FORM_VERSION;
  uint8_t  activeForm     = (uint8_t)FORM_STANDARD;
  uint8_t  prevForm       = (uint8_t)FORM_STANDARD; // Quick revert target!
  uint8_t  unlockedMask   = 0x01U;                  // Bit 0 (FORM_STANDARD) always unlocked
  uint8_t  rareAccVariant = 0;                      // 1 = enable rare visual variant on supported accessories
  uint16_t switchCount    = 0;
  uint32_t unlockDay[FORM_COUNT] = {0, 0, 0, 0, 0, 0};
  uint32_t checksum       = 0;
};

struct FormSnapshot {
  AlternateFormId activeForm     = FORM_STANDARD;
  AlternateFormId prevForm       = FORM_STANDARD;
  uint8_t         unlockedMask   = 0x01U;
  uint8_t         unlockedCount  = 1;
  bool            rareAccVariant = false;
  uint16_t        switchCount    = 0;
  bool            dirty          = false;
  uint32_t        nvsWriteCount  = 0;
};

// ============================================================================
// Pure Checksum, Unlock Rules, Bounds Validation & Compatibility Helpers
// ============================================================================

inline bool isValidFormId(int32_t v) {
  return v >= 0 && v < (int32_t)FORM_COUNT;
}

inline const char* formName(AlternateFormId f) {
  return ((uint8_t)f < FORM_COUNT) ? ALTERNATE_FORM_DEFS[(uint8_t)f].name : "Classic Form";
}

inline const char* formShort(AlternateFormId f) {
  return ((uint8_t)f < FORM_COUNT) ? ALTERNATE_FORM_DEFS[(uint8_t)f].shortTag : "STD";
}

inline uint8_t popcount8Frm(uint8_t m) {
  uint8_t c = 0;
  while (m) { c += (uint8_t)(m & 1U); m >>= 1; }
  return c;
}

inline uint32_t fnv1aFrmBytes(const uint8_t* bytes, size_t len) {
  uint32_t h = 2166136261UL;
  for (size_t i = 0; i < len; i++) {
    h ^= bytes[i];
    h *= 16777619UL;
  }
  return h;
}

inline uint32_t computeFormChecksum(const FormBlob& b) {
  return fnv1aFrmBytes(reinterpret_cast<const uint8_t*>(&b), offsetof(FormBlob, checksum));
}

inline uint32_t computeFormV0Checksum(const FormBlobV0& b) {
  return fnv1aFrmBytes(reinterpret_cast<const uint8_t*>(&b), offsetof(FormBlobV0, checksum));
}

inline bool isRectInsideOled(const OledRectBounds& r) {
  return r.x0 >= 0 && r.y0 >= 0 && r.x1 <= 127 && r.y1 <= 63 && r.x0 <= r.x1 && r.y0 <= r.y1;
}

// Deterministic multi-system unlock evaluator for all 6 forms
inline bool meetsFormUnlock(AlternateFormId f, const FormUnlockContext& c) {
  switch (f) {
    case FORM_STANDARD:
      return true;
    case FORM_GUARDIAN:
      return (c.bondLevel >= 2U) && ((c.evoPath == 1U) || (c.focusAchTier >= 1U));
    case FORM_EXPLORER:
      return (c.worldSecrets >= 3U) && ((c.evoPath == 2U) || (c.dimsDiscovered >= 1U));
    case FORM_CHAMPION:
      return (c.bossesCleared >= 1U) && (c.cupsCompleted >= 1U) &&
             ((c.evoPath == 3U) || (c.bossAchTier >= 2U));
    case FORM_DREAMER:
      return (c.resonanceRank >= 1U) && ((c.evoPath == 4U) || c.storyCh5Done);
    case FORM_PHANTOM: // Rare Secret Form!
      return (c.dimsDiscovered >= 1U) && (c.ascRank >= 2U) &&
             (c.resonanceRank >= 2U) && (c.platinumCount >= 1U);
    default:
      return false;
  }
}

inline uint8_t computeUnlockedFormMask(uint8_t existingMask, const FormUnlockContext& c) {
  uint8_t m = existingMask | 0x01U; // Standard always unlocked; once unlocked, forms stay unlocked!
  for (uint8_t i = 1; i < FORM_COUNT; i++) {
    if (meetsFormUnlock((AlternateFormId)i, c)) m |= (uint8_t)(1U << i);
  }
  return m & (uint8_t)((1U << FORM_COUNT) - 1U);
}

inline bool switchFormInBlob(FormBlob& b, int32_t rawForm, const FormUnlockContext& c, uint32_t dayKey) {
  if (!isValidFormId(rawForm)) return false;
  b.unlockedMask = computeUnlockedFormMask(b.unlockedMask, c);
  uint8_t bit = (uint8_t)(1U << (uint8_t)rawForm);
  if ((b.unlockedMask & bit) == 0) return false;
  if (dayKey > 0 && b.unlockDay[(uint8_t)rawForm] == 0) b.unlockDay[(uint8_t)rawForm] = dayKey;
  if (b.activeForm == (uint8_t)rawForm) {
    b.checksum = computeFormChecksum(b);
    return true; // Idempotent no-op
  }
  b.prevForm   = b.activeForm;
  b.activeForm = (uint8_t)rawForm;
  if (b.switchCount < 65000U) b.switchCount++;
  b.checksum   = computeFormChecksum(b);
  return true;
}

inline bool revertFormInBlob(FormBlob& b, const FormUnlockContext& c, uint32_t dayKey) {
  uint8_t target = (b.prevForm < FORM_COUNT) ? b.prevForm : (uint8_t)FORM_STANDARD;
  return switchFormInBlob(b, (int32_t)target, c, dayKey);
}

// Form-aware animation fallback helper:
// When special animation is unavailable (e.g. inside a game/scene or locked state),
// returns the form's guaranteed valid fallback Emotion (0..13) safely.
inline uint8_t resolveFormEmotion(AlternateFormId f, bool isTapReaction, bool specialAvailable, uint8_t defaultEmo) {
  if (f == FORM_STANDARD || (uint8_t)f >= FORM_COUNT) return defaultEmo;
  const AlternateFormDef& d = ALTERNATE_FORM_DEFS[(uint8_t)f];
  if (!specialAvailable) return d.fallbackEmotion;
  return isTapReaction ? d.tapEmotion : d.homeEmotion;
}

inline bool validateAndRecoverFormBlob(FormBlob& b) {
  const uint8_t validMask = (uint8_t)((1U << FORM_COUNT) - 1U);
  if (b.magic == FORM_MAGIC_V1 &&
      b.version == FORM_VERSION &&
      b.activeForm < FORM_COUNT &&
      b.prevForm < FORM_COUNT &&
      (b.unlockedMask & ~validMask) == 0 &&
      (b.unlockedMask & 0x01U) != 0 &&
      (b.unlockedMask & (1U << b.activeForm)) != 0 &&
      b.checksum == computeFormChecksum(b)) {
    return true;
  }
  b = FormBlob{};
  b.checksum = computeFormChecksum(b);
  return false;
}

inline bool migrateFormV0ToV1(const FormBlobV0& v0, FormBlob& outV1) {
  const uint8_t validMask = (uint8_t)((1U << FORM_COUNT) - 1U);
  if (v0.magic != FORM_MAGIC_V0 || v0.version != 0 ||
      v0.activeForm >= FORM_COUNT ||
      (v0.unlockedMask & ~validMask) != 0 ||
      v0.checksum != computeFormV0Checksum(v0)) {
    outV1 = FormBlob{};
    outV1.checksum = computeFormChecksum(outV1);
    return false;
  }
  outV1 = FormBlob{};
  outV1.unlockedMask = (uint8_t)(v0.unlockedMask | 0x01U);
  outV1.activeForm   = ((outV1.unlockedMask & (1U << v0.activeForm)) != 0) ? v0.activeForm : (uint8_t)FORM_STANDARD;
  outV1.prevForm     = (uint8_t)FORM_STANDARD;
  outV1.checksum     = computeFormChecksum(outV1);
  return true;
}

} // namespace CustomMod
