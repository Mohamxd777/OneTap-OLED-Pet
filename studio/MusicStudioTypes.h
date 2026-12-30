#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

// ============================================================================
// studio/MusicStudioTypes.h
// DeskBuddy Evolution Phase 22 (Part B) — Buzzer Melody Studio Types.
//
// Pure C++17 portable note sequence model, strict validator, built-in original
// non-copyrighted melodies + short SFX, and checksummed bounded custom slots.
// Uses passive buzzer on GPIO3 ONLY (never claims full audio playback!).
// ============================================================================

namespace StudioMod {

static constexpr uint32_t MELODY_MAGIC         = 0x4D454C31UL; // 'MEL1'
static constexpr uint8_t  MELODY_VERSION       = 1;
static constexpr uint8_t  MELODY_MAX_NOTES     = 24;           // Safe bounded sequence length
static constexpr uint8_t  MELODY_CUSTOM_SLOTS  = 4;
static constexpr uint8_t  MELODY_BUILTIN_COUNT = 4;            // 4 original built-in melodies
static constexpr uint8_t  MELODY_SFX_COUNT     = 3;            // 3 original short SFX
static constexpr uint16_t MELODY_TEMPO_MIN     = 60;
static constexpr uint16_t MELODY_TEMPO_MAX     = 220;
static constexpr uint16_t MELODY_FREQ_MIN      = 110;          // A2
static constexpr uint16_t MELODY_FREQ_MAX      = 4186;         // C8 (0 = rest!)
static constexpr uint16_t MELODY_MAX_TOTAL_MS  = 12000;        // Hard 12s duration safety cap

struct MelodyNote {
  uint16_t freqHz;  // 0 = rest, or 110..4186 Hz
  uint8_t  beats16; // Duration in 16th-note units (1..16)
  uint8_t  rest16;  // Trailing rest gap in 16th-note units (0..8)
};

struct MelodyTrack {
  char       name[16] = {};
  uint16_t   tempoBpm = 120;
  uint8_t    noteCount= 0;
  uint8_t    used     = 0;
  MelodyNote notes[MELODY_MAX_NOTES] = {};
};

struct MelodyStoreBlob {
  uint32_t    magic   = MELODY_MAGIC;
  uint8_t     version = MELODY_VERSION;
  uint8_t     reserved[3] = {};
  MelodyTrack custom[MELODY_CUSTOM_SLOTS] = {};
  uint32_t    checksum = 0;
};

struct BuiltinMelodyDef {
  const char*       name;
  bool              isSfx;
  uint16_t          tempoBpm;
  uint8_t           noteCount;
  const MelodyNote* notes;
};

// Original non-copyrighted buzzer melodies & short SFX
static constexpr MelodyNote BUILTIN_SUNRISE[] = {
  {523,2,1},{659,2,1},{784,2,1},{1047,4,1},{880,2,1},{1047,4,0}
};
static constexpr MelodyNote BUILTIN_RETRO[] = {
  {440,2,0},{554,2,0},{659,2,0},{880,2,1},{659,2,0},{880,4,0}
};
static constexpr MelodyNote BUILTIN_WALTZ[] = {
  {392,3,1},{494,3,1},{587,3,1},{784,6,1},{587,3,1},{494,6,0}
};
static constexpr MelodyNote BUILTIN_FANFARE[] = {
  {523,2,0},{523,2,0},{784,4,1},{659,2,0},{784,2,0},{1047,6,0}
};
static constexpr MelodyNote BUILTIN_SFX_CHIRP[] = {
  {988,1,0},{1319,1,0},{1760,2,0}
};
static constexpr MelodyNote BUILTIN_SFX_COIN[] = {
  {988,1,0},{1319,3,0}
};
static constexpr MelodyNote BUILTIN_SFX_BELL[] = {
  {1568,2,1},{1175,3,0}
};

static constexpr uint8_t MELODY_PRESET_TOTAL = MELODY_BUILTIN_COUNT + MELODY_SFX_COUNT;

static constexpr BuiltinMelodyDef BUILTIN_MELODIES[MELODY_PRESET_TOTAL] = {
  { "Sunrise Chime",   false, 128, 6, BUILTIN_SUNRISE   },
  { "Retro Pulse",     false, 144, 6, BUILTIN_RETRO     },
  { "Starlight Waltz", false, 108, 6, BUILTIN_WALTZ     },
  { "Desk Fanfare",    false, 136, 6, BUILTIN_FANFARE   },
  { "Chirp Up",        true,  180, 3, BUILTIN_SFX_CHIRP },
  { "Coin Spark",      true,  180, 2, BUILTIN_SFX_COIN  },
  { "Soft Bell",       true,  140, 2, BUILTIN_SFX_BELL  }
};

inline uint32_t noteStepDurationMs(uint8_t units16, uint16_t tempoBpm) {
  if (units16 == 0 || tempoBpm == 0) return 0;
  // 1 quarter note = 60000 / bpm ms; 1 sixteenth note = 15000 / bpm ms
  return ((uint32_t)units16 * 15000UL) / (uint32_t)tempoBpm;
}

inline uint32_t computeMelodyTotalMs(const MelodyNote* notes, uint8_t count, uint16_t tempoBpm) {
  if (!notes || count == 0 || tempoBpm < MELODY_TEMPO_MIN || tempoBpm > MELODY_TEMPO_MAX) return 0;
  uint32_t total = 0;
  for (uint8_t i = 0; i < count; i++) {
    total += noteStepDurationMs(notes[i].beats16, tempoBpm);
    total += noteStepDurationMs(notes[i].rest16, tempoBpm);
  }
  return total;
}

inline bool validateMelodyTrack(const MelodyTrack& tr) {
  if (tr.noteCount == 0 || tr.noteCount > MELODY_MAX_NOTES) return false;
  if (tr.tempoBpm < MELODY_TEMPO_MIN || tr.tempoBpm > MELODY_TEMPO_MAX) return false;
  uint32_t totalMs = 0;
  for (uint8_t i = 0; i < tr.noteCount; i++) {
    const MelodyNote& n = tr.notes[i];
    if (n.freqHz != 0 && (n.freqHz < MELODY_FREQ_MIN || n.freqHz > MELODY_FREQ_MAX)) return false;
    if (n.beats16 == 0 || n.beats16 > 16U) return false;
    if (n.rest16 > 8U) return false;
    totalMs += noteStepDurationMs(n.beats16, tr.tempoBpm);
    totalMs += noteStepDurationMs(n.rest16, tr.tempoBpm);
    if (totalMs > MELODY_MAX_TOTAL_MS) return false;
  }
  return totalMs > 0;
}

inline uint32_t computeMelodyStoreChecksum(const MelodyStoreBlob& b) {
  const uint8_t* p = reinterpret_cast<const uint8_t*>(&b);
  uint32_t h = 2166136261UL;
  for (size_t i = 0; i < offsetof(MelodyStoreBlob, checksum); i++) {
    h ^= p[i]; h *= 16777619UL;
  }
  return h;
}

inline bool validateAndRecoverMelodyStore(MelodyStoreBlob& b) {
  bool ok = (b.magic == MELODY_MAGIC) && (b.version == MELODY_VERSION) &&
            (b.checksum == computeMelodyStoreChecksum(b));
  if (ok) {
    for (uint8_t i = 0; i < MELODY_CUSTOM_SLOTS; i++) {
      if (b.custom[i].used && !validateMelodyTrack(b.custom[i])) { ok = false; break; }
    }
  }
  if (!ok) {
    b = MelodyStoreBlob{};
    b.checksum = computeMelodyStoreChecksum(b);
    return false;
  }
  return true;
}

} // namespace StudioMod
