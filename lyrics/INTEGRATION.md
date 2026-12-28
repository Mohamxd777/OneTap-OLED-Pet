# `lyrics/` Module Integration & Tuning Guide

## Architecture
All music visualizer, DJ bot, `.lrc` parsing, Arabic/English BiDi shaping, and non-blocking lyric transitions live inside `lyrics/`:

| File | Responsibility |
| :--- | :--- |
| `LyricsTypes.h` | Fixed-size zero-heap structs (`TrackMetadata`, `LyricCue`, `AudioBands`, `LyricsConfig`) |
| `LrcParser.h` | Parses `[mm:ss.xx]` `.lrc`, `[ti:]`/`[ar:]`, and `ms|text` streams; auto-chunks into 2–4 word lines |
| `BilingualRenderer.h` | UTF-8 Arabic RTL contextual shaper (connected glyphs + Lam-Alif) + English LTR + mixed-line BiDi fallback |
| `LyricTransition.h` | Non-blocking delta-time easing state machine (`TRANS_MORPH`, `TRANS_SLIDE_MASK`, `TRANS_CROSSFADE`) |
| `CircularVisualizerDJ.h` | 16-band Circular Audio Visualizer (with safe silent decay) + Headphone DeskBuddy DJ Bot (5 groove moves) |
| `SamplePlaylist.h` | 3 built-in PROGMEM test tracks: Arabic LRC, English LRC, and Instrumental (no lyrics) |
| `LyricsModule.h` | Top-level zero-allocation facade (`loadTrackLrc`, `feedAudioBands`, `shouldActivate`, `update`, `render`) |

---

## Hooking Into `setup()` and `loop()`

```cpp
#include "lyrics/LyricsModule.h"

Lyrics::LyricsModule lyricsMod;

void setup() {
  Lyrics::LyricsConfig cfg;
  cfg.transitionDurationMs = 500;                  // 200..1200 ms
  cfg.syncOffsetMs         = 0;                    // +/- ms lyric timing shift
  cfg.transitionStyle      = Lyrics::TRANS_MORPH;  // TRANS_MORPH | TRANS_SLIDE_MASK | TRANS_CROSSFADE
  cfg.maxWordsPerChunk     = 4;                    // 2..4 words per chunk
  lyricsMod.begin(cfg);
}

void loop() {
  // 1. Decoupled network/metadata ingestion (outside render loop):
  //    Call lyricsMod.loadTrackLrc(title, artist, rawLrc) when track changes.
  //    Call lyricsMod.feedAudioBands(bands16, bass, level) when FFT arrives.

  // 2. Conditional Activation check:
  if (inLyricsMode && !lyricsMod.shouldActivate()) {
    // Active track is instrumental / has no lyrics -> return to standard mode!
    returnToStandardMode();
  }

  // 3. Fixed 60 FPS update & render (zero heap allocations):
  lyricsMod.update(dtSec, nowMs);
  lyricsMod.render(oled, nowMs, true);
}
```

---

## Tuning Parameters
- **Transition Speed:** `lyricsMod.setTransitionDurationMs(450);` — lower (`250–350 ms`) for fast rap/upbeat tracks, higher (`550–700 ms`) for ballads.
- **Transition Style:** `lyricsMod.setTransitionStyle(Lyrics::TRANS_MORPH);` (or `TRANS_SLIDE_MASK` / `TRANS_CROSSFADE`).
- **Sync Offset:** `lyricsMod.setSyncOffsetMs(+250);` advances lyrics earlier if Bluetooth audio has latency; `-250` delays them.
- **Audio Decay:** `lyricsMod.config().audioDecayPerSec = 4.8f;` controls how quickly the circular spectrum falls smoothly to zero when silent.
- **DJ Groove Interval:** `lyricsMod.config().djMoveIntervalMs = 3200;` changes how frequently the DJ bot switches moves.
- **Companion Protocol (`POST /api/lyrics`):** Send `title`, `artist`, and `lines` (standard `.lrc` or `ms|text`). Sending empty `lines` signals an instrumental track and triggers Conditional Activation fallback to standard mode.
