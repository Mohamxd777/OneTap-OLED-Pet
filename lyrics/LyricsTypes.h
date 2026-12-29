#pragma once
#include <Arduino.h>
#include <stdint.h>

// ============================================================================
// lyrics/LyricsTypes.h
// Fixed-size, zero-heap data structures for the Lyrics & DJ Visualizer module.
// Keeping all runtime buffers fixed-size guarantees zero heap fragmentation
// and rock-solid 60 FPS frame pacing on ESP32-C3.
// ============================================================================

namespace Lyrics {

static constexpr uint8_t  MAX_CUES          = 24;  // Compact fixed active cue buffer (PROGMEM safe!)
static constexpr uint8_t  CUE_TEXT_MAX      = 44;  // UTF-8 bytes per chunk/line
static constexpr uint8_t  TITLE_MAX         = 28;
static constexpr uint8_t  ARTIST_MAX        = 24;
static constexpr uint8_t  AUDIO_BAND_COUNT  = 16;

// Offscreen 1-bit lyric canvas dimensions (right stage of 128x64 OLED)
static constexpr uint8_t  CANVAS_W          = 68;
static constexpr uint8_t  CANVAS_H          = 42;
static constexpr uint8_t  CANVAS_STRIDE     = (CANVAS_W + 7) / 8;
static constexpr uint16_t MAX_MORPH_PIXELS  = 220;

enum TransitionStyle : uint8_t {
  TRANS_MORPH = 0,     // Pixel-swarm ease-in-out morph (default!)
  TRANS_SLIDE_MASK,    // Smooth vertical slide-up with clip mask
  TRANS_CROSSFADE      // Ordered Bayer dither crossfade dissolve
};

struct LyricCue {
  uint32_t timeMs;
  char     text[CUE_TEXT_MAX];
};

struct TrackMetadata {
  char     title[TITLE_MAX];
  char     artist[ARTIST_MAX];
  uint32_t durationMs;
  bool     hasLyrics;
  bool     isPlaying;
};

// Audio spectrum input for the Circular Audio Visualizer (0.0 .. 1.0 per band)
struct AudioBands {
  float    bands[AUDIO_BAND_COUNT];
  float    bass;           // 0.0 .. 1.0 low-end punch
  float    level;          // 0.0 .. 1.0 overall RMS energy
  uint32_t lastUpdateMs;   // timestamp of last external audio packet
  bool     externalActive; // true when external FFT/audio stream is driving bands
};

// Tunable runtime configuration (transition speed, style, and LRC sync offset)
struct LyricsConfig {
  uint16_t        transitionDurationMs = 500;       // 200..1200 ms recommended
  int32_t         syncOffsetMs         = 0;         // +delays lyrics, -advances lyrics
  TransitionStyle transitionStyle      = TRANS_MORPH;
  uint8_t         maxWordsPerChunk     = 4;         // auto-chunk long lines into 2-4 words
  float           audioDecayPerSec     = 4.8f;      // safe decay rate when silent
  uint32_t        djMoveIntervalMs     = 3200;      // how often DJ bot switches groove move
  uint16_t        tempoBpm             = 118;       // Beat/Tempo preset (90 / 118 / 140 / 165 BPM)
  bool            simulateAudioIfIdle  = true;      // subtle groove beat when no external FFT
};

} // namespace Lyrics
