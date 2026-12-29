#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>
#include "LyricsTypes.h"

// ============================================================================
// lyrics/CircularVisualizerDJ.h
// Smooth Circular Audio Visualizer + DeskBuddy DJ Bot wearing Headphones!
//   - Driven by live 16-band AudioBands (FFT/envelope) with smooth exponential
//     decay when silent (and optional non-blocking groove pulse when playing
//     without an external FFT stream).
//   - Non-blocking DJ idle/groove state machine cycling cute DJ moves every
//     few seconds: Vinyl Scratch, Hands-Up Beat Drop, Headphone Cue,
//     Crossfader Deck Tap, and Cool Shades Head Nod!
// ============================================================================

namespace Lyrics {

class CircularVisualizerDJ {
public:
  void begin() {
    resetAudio();
    djMove_       = 0;
    moveTimerSec_ = 0.0f;
    ringPhase_    = 0.0f;
  }

  void resetAudio() {
    for (uint8_t i = 0; i < AUDIO_BAND_COUNT; i++) smoothBands_[i] = 0.0f;
    smoothBass_  = 0.0f;
    smoothLevel_ = 0.0f;
  }

  void update(float dtSec, uint32_t nowMs, const AudioBands& audio, bool isPlaying, const LyricsConfig& cfg) {
    // Advance non-blocking DJ groove move cycle every cfg.djMoveIntervalMs
    moveTimerSec_ += dtSec;
    float intervalSec = max(1.2f, cfg.djMoveIntervalMs * 0.001f);
    if (moveTimerSec_ >= intervalSec) {
      moveTimerSec_ -= intervalSec;
      djMove_ = (djMove_ + 1) % 5;
    }

    // Determine whether fresh external FFT bands are arriving (< 600ms old)
    bool extFresh = audio.externalActive && (nowMs - audio.lastUpdateMs < 600);
    float decay   = expf(-cfg.audioDecayPerSec * dtSec);
    float rise    = 1.0f - expf(-22.0f * dtSec);
    float t       = nowMs * 0.001f;

    if (extFresh) {
      // Track live external FFT audio bands with smooth attack & safe decay!
      for (uint8_t i = 0; i < AUDIO_BAND_COUNT; i++) {
        float target = constrain(audio.bands[i], 0.0f, 1.0f);
        smoothBands_[i] = (target > smoothBands_[i])
          ? (smoothBands_[i] + (target - smoothBands_[i]) * rise)
          : (smoothBands_[i] * decay);
      }
      smoothBass_  = (audio.bass > smoothBass_)  ? (smoothBass_  + (audio.bass  - smoothBass_)  * rise) : (smoothBass_  * decay);
      smoothLevel_ = (audio.level > smoothLevel_) ? (smoothLevel_ + (audio.level - smoothLevel_) * rise) : (smoothLevel_ * decay);
    } else if (isPlaying && cfg.simulateAudioIfIdle) {
      // Smooth BPM-synced groove synthesizer when no external FFT stream is active
      float bpmScale = constrain((float)cfg.tempoBpm / 118.0f, 0.55f, 1.80f);
      float beat = powf(0.5f + 0.5f * sinf(t * 7.8f * bpmScale), 2.2f);
      smoothBass_  += (beat - smoothBass_) * rise;
      smoothLevel_ += ((0.45f + beat * 0.45f) - smoothLevel_) * rise;
      for (uint8_t i = 0; i < AUDIO_BAND_COUNT; i++) {
        float synth = 0.18f
                    + 0.45f * fabsf(sinf(t * 6.2f * bpmScale + i * 0.85f))
                    + 0.35f * beat * fabsf(cosf(i * 1.6f - t * 4.0f * bpmScale));
        if (djMove_ == 1) synth = min(1.0f, synth + 0.22f);
        smoothBands_[i] += (constrain(synth, 0.0f, 1.0f) - smoothBands_[i]) * rise;
      }
    } else {
      // Silent / Paused -> safe smooth decay cleanly down to 0!
      for (uint8_t i = 0; i < AUDIO_BAND_COUNT; i++) smoothBands_[i] *= decay;
      smoothBass_  *= decay;
      smoothLevel_ *= decay;
    }

    ringPhase_ += (0.35f + smoothLevel_ * 0.55f) * dtSec;
    if (ringPhase_ > 6.283185f) ringPhase_ -= 6.283185f;
  }

  void render(Adafruit_SSD1306& oled, int16_t cx, int16_t cy, uint32_t nowMs) const {
    float t = nowMs * 0.001f;

    // 1. Circular Audio Visualizer ring driven by smoothed 16-band energy
    float baseR = 17.0f + smoothBass_ * 2.2f;
    oled.drawCircle(cx, cy, (int16_t)roundf(baseR), SSD1306_WHITE);

    for (uint8_t i = 0; i < AUDIO_BAND_COUNT; i++) {
      float ang = (i * 6.283185f / AUDIO_BAND_COUNT) + ringPhase_;
      float mag = 1.0f + smoothBands_[i] * 9.5f;
      float r1  = baseR + 1.0f;
      float r2  = min(27.5f, r1 + mag);
      int16_t x1 = cx + (int16_t)roundf(cosf(ang) * r1);
      int16_t y1 = cy + (int16_t)roundf(sinf(ang) * r1);
      int16_t x2 = cx + (int16_t)roundf(cosf(ang) * r2);
      int16_t y2 = cy + (int16_t)roundf(sinf(ang) * r2);
      oled.drawLine(x1, y1, x2, y2, SSD1306_WHITE);
    }

    // Inner circular stage backdrop for DeskBuddy DJ Bot
    oled.fillCircle(cx, cy, 15, SSD1306_BLACK);
    oled.drawCircle(cx, cy, 15, SSD1306_WHITE);

    // 2. DeskBuddy Bot standing integrated on the ring wearing DJ Headphones!
    int16_t bobY  = -(int16_t)roundf(smoothBass_ * 2.6f);
    int16_t swayX = 0;
    if (djMove_ == 2)      swayX = (int16_t)roundf(sinf(t * 7.8f) * 2.0f);
    else if (djMove_ == 4) swayX = (int16_t)roundf(sinf(t * 5.0f) * 1.6f);

    int16_t hx = cx + swayX;
    int16_t hy = cy - 4 + bobY;

    // Over-ear DJ Headphones (curved headband arch + glowing earcups)
    oled.drawCircle(hx, hy, 10, SSD1306_WHITE);
    oled.drawCircle(hx, hy, 9,  SSD1306_WHITE);
    oled.fillRect(hx - 11, hy + 1, 23, 12, SSD1306_BLACK);
    oled.fillRoundRect(hx - 12, hy - 3, 4, 8, 1, SSD1306_WHITE);
    oled.fillRoundRect(hx + 9,  hy - 3, 4, 8, 1, SSD1306_WHITE);

    // DeskBuddy rounded face screen
    oled.fillRoundRect(hx - 8, hy - 5, 17, 12, 3, SSD1306_BLACK);
    oled.drawRoundRect(hx - 8, hy - 5, 17, 12, 3, SSD1306_WHITE);

    // Expressive eyes reacting to current DJ groove move
    bool blink = ((nowMs % 3400) < 120);
    if (djMove_ == 1) {
      // Hands-up ecstatic ^ ^ eyes
      oled.drawLine(hx - 5, hy + 1, hx - 3, hy - 1, SSD1306_WHITE);
      oled.drawLine(hx - 3, hy - 1, hx - 1, hy + 1, SSD1306_WHITE);
      oled.drawLine(hx + 1, hy + 1, hx + 3, hy - 1, SSD1306_WHITE);
      oled.drawLine(hx + 3, hy - 1, hx + 5, hy + 1, SSD1306_WHITE);
    } else if (djMove_ == 4) {
      // Cool DJ shades head nod
      oled.fillRect(hx - 6, hy - 2, 5, 3, SSD1306_WHITE);
      oled.fillRect(hx + 2, hy - 2, 5, 3, SSD1306_WHITE);
      oled.drawFastHLine(hx - 1, hy - 1, 3, SSD1306_WHITE);
    } else if (blink) {
      oled.drawFastHLine(hx - 5, hy, 3, SSD1306_WHITE);
      oled.drawFastHLine(hx + 2, hy, 3, SSD1306_WHITE);
    } else {
      // Iconic mini reference round eyes + tiny pupil
      oled.fillCircle(hx - 4, hy, 2, SSD1306_WHITE);
      oled.drawPixel(hx - 5, hy - 1, SSD1306_BLACK);
      oled.fillCircle(hx + 4, hy, 2, SSD1306_WHITE);
      oled.drawPixel(hx + 3, hy - 1, SSD1306_BLACK);
    }
    oled.drawFastHLine(hx - 1, hy + 4, 3, SSD1306_WHITE); // cute tiny smile

    // DJ Deck / Turntable bar at bottom of ring
    oled.fillRect(cx - 10, cy + 7, 21, 5, SSD1306_WHITE);
    oled.drawFastHLine(cx - 8, cy + 8, 5, SSD1306_BLACK);
    oled.drawFastHLine(cx + 4, cy + 8, 5, SSD1306_BLACK);
    int16_t knobX = (djMove_ == 3) ? (cx + (int16_t)roundf(sinf(t * 10.0f) * 3.0f)) : cx;
    oled.drawPixel(knobX, cy + 10, SSD1306_BLACK);

    // Animated DJ Arms (non-blocking cute DJ moves)
    if (djMove_ == 0) {
      // Vinyl scratch
      int16_t scr = (int16_t)roundf(sinf(t * 20.0f) * 2.5f);
      oled.drawLine(hx - 7, hy + 6, cx - 6 + scr, cy + 6, SSD1306_WHITE);
      oled.drawLine(hx + 7, hy + 6, cx + 6,       cy + 6, SSD1306_WHITE);
    } else if (djMove_ == 1) {
      // Hands-up beat drop!
      int16_t pump = (int16_t)roundf(fabsf(sinf(t * 9.0f)) * 4.0f);
      oled.drawLine(hx - 8, hy + 5, hx - 13, hy - 4 - pump, SSD1306_WHITE);
      oled.drawLine(hx + 8, hy + 5, hx + 13, hy - 4 - pump, SSD1306_WHITE);
      oled.fillCircle(hx - 13, hy - 4 - pump, 1, SSD1306_WHITE);
      oled.fillCircle(hx + 13, hy - 4 - pump, 1, SSD1306_WHITE);
    } else if (djMove_ == 2) {
      // Headphone cue tilt
      oled.drawLine(hx - 8, hy + 5, hx - 12, hy + 1, SSD1306_WHITE);
      oled.drawLine(hx + 7, hy + 6, cx + 6,  cy + 6, SSD1306_WHITE);
    } else if (djMove_ == 3) {
      // Crossfader deck tap
      oled.drawLine(hx - 7, hy + 6, cx - 6, cy + 6, SSD1306_WHITE);
      oled.drawLine(hx + 7, hy + 6, knobX,  cy + 7, SSD1306_WHITE);
    } else {
      // Cool alternating groove wave
      int16_t w = (int16_t)roundf(sinf(t * 8.0f) * 3.0f);
      oled.drawLine(hx - 8, hy + 5, hx - 12, hy + 2 + w, SSD1306_WHITE);
      oled.drawLine(hx + 8, hy + 5, hx + 12, hy + 2 - w, SSD1306_WHITE);
    }

    // Floating musical note when audio is active
    if (smoothLevel_ > 0.12f) {
      float np = fmodf(t * 0.65f, 1.0f);
      int16_t nx = cx + 16 + (int16_t)(sinf(np * 6.28f) * 3.0f);
      int16_t ny = cy - 20 - (int16_t)(np * 10.0f);
      if (ny > 4) {
        oled.fillCircle(nx, ny, 1, SSD1306_WHITE);
        oled.drawFastVLine(nx + 1, ny - 4, 4, SSD1306_WHITE);
        oled.drawPixel(nx + 2, ny - 4, SSD1306_WHITE);
      }
    }
  }

private:
  float   smoothBands_[AUDIO_BAND_COUNT] = {};
  float   smoothBass_   = 0.0f;
  float   smoothLevel_  = 0.0f;
  uint8_t djMove_       = 0;
  float   moveTimerSec_ = 0.0f;
  float   ringPhase_    = 0.0f;
};

} // namespace Lyrics
