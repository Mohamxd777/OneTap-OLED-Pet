#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>
#include "LyricsTypes.h"
#include "BilingualRenderer.h"

// ============================================================================
// lyrics/LyricTransition.h
// Non-blocking delta-time Lyric Transition State Machine (Zero Heap Allocs!).
// Supports 3 silky 60 FPS transitions:
//   - TRANS_MORPH      : Pixel-Swarm Cubic Ease-In-Out Morph (default)
//   - TRANS_SLIDE_MASK : Vertical Slide-Up with Clean Clip Mask
//   - TRANS_CROSSFADE  : Ordered 4x4 Bayer Matrix Dither Crossfade
// ============================================================================

namespace Lyrics {

class LyricTransition {
public:
  enum State : uint8_t {
    STATE_EMPTY = 0,
    STATE_TRANSITIONING,
    STATE_HOLD
  };

  void reset() {
    memset(bufFrom_, 0, sizeof(bufFrom_));
    memset(bufTo_,   0, sizeof(bufTo_));
    state_     = STATE_EMPTY;
    progress_  = 1.0f;
    partCount_ = 0;
  }

  // Smooth fade-in from blank (so even the very first lyric never pops in!)
  void transitionFromBlank(const char* utf8, const LyricsConfig& cfg) {
    memset(bufTo_, 0, sizeof(bufTo_));
    transitionTo(utf8, cfg);
  }

  void transitionTo(const char* utf8, const LyricsConfig& cfg) {
    memcpy(bufFrom_, bufTo_, sizeof(bufTo_));
    Bilingual::renderToCanvas(utf8, bufTo_);

    durationSec_ = max(0.15f, cfg.transitionDurationMs * 0.001f);
    style_       = cfg.transitionStyle;
    progress_    = 0.0f;
    state_       = STATE_TRANSITIONING;

    if (style_ == TRANS_MORPH) {
      buildMorphParticles();
    }
  }

  void update(float dtSec) {
    if (state_ == STATE_TRANSITIONING) {
      progress_ += dtSec / durationSec_;
      if (progress_ >= 1.0f) {
        progress_ = 1.0f;
        state_    = STATE_HOLD;
      }
    }
  }

  void render(Adafruit_SSD1306& oled, int16_t ox, int16_t oy, uint32_t nowMs) const {
    if (state_ == STATE_EMPTY) return;

    if (state_ == STATE_TRANSITIONING) {
      float t = progress_;
      // Cubic ease-in-out
      float e = (t < 0.5f) ? (4.0f * t * t * t) : (1.0f - powf(-2.0f * t + 2.0f, 3.0f) * 0.5f);

      if (style_ == TRANS_MORPH) {
        float swirl = sinf(t * 3.14159f) * 3.0f;
        for (uint16_t i = 0; i < partCount_; i++) {
          float px = parts_[i].x0 + (parts_[i].x1 - parts_[i].x0) * e;
          float py = parts_[i].y0 + (parts_[i].y1 - parts_[i].y0) * e
                     + sinf(i * 0.55f + t * 5.0f) * swirl;
          int16_t dx = (int16_t)roundf(px);
          int16_t dy = (int16_t)roundf(py);
          if (dx >= 0 && dx < CANVAS_W && dy >= 0 && dy < CANVAS_H) {
            oled.drawPixel(ox + dx, oy + dy, SSD1306_WHITE);
          }
        }
        return;
      }

      if (style_ == TRANS_SLIDE_MASK) {
        int16_t shiftOut = -(int16_t)roundf(e * CANVAS_H);
        int16_t shiftIn  = (int16_t)roundf((1.0f - e) * CANVAS_H);
        for (uint8_t y = 0; y < CANVAS_H; y++) {
          for (uint8_t x = 0; x < CANVAS_W; x++) {
            if (getPx(bufFrom_, x, y)) {
              int16_t ny = y + shiftOut;
              if (ny >= 0 && ny < CANVAS_H) oled.drawPixel(ox + x, oy + ny, SSD1306_WHITE);
            }
            if (getPx(bufTo_, x, y)) {
              int16_t ny = y + shiftIn;
              if (ny >= 0 && ny < CANVAS_H) oled.drawPixel(ox + x, oy + ny, SSD1306_WHITE);
            }
          }
        }
        return;
      }

      // TRANS_CROSSFADE (4x4 ordered Bayer dissolve)
      static const uint8_t BAYER[4][4] = {
        { 0,  8,  2, 10}, {12,  4, 14,  6},
        { 3, 11,  1,  9}, {15,  7, 13,  5}
      };
      uint8_t thresh = (uint8_t)(e * 16.0f);
      for (uint8_t y = 0; y < CANVAS_H; y++) {
        for (uint8_t x = 0; x < CANVAS_W; x++) {
          uint8_t b = BAYER[y & 3][x & 3];
          bool lit = (b < thresh) ? getPx(bufTo_, x, y) : getPx(bufFrom_, x, y);
          if (lit) oled.drawPixel(ox + x, oy + y, SSD1306_WHITE);
        }
      }
      return;
    }

    // STATE_HOLD: Crisp final lyric with gentle subtle breathing float
    int16_t floatY = (int16_t)roundf(sinf(nowMs * 0.0028f) * 0.7f);
    for (uint8_t y = 0; y < CANVAS_H; y++) {
      for (uint8_t x = 0; x < CANVAS_W; x++) {
        if (getPx(bufTo_, x, y)) {
          oled.drawPixel(ox + x, oy + y + floatY, SSD1306_WHITE);
        }
      }
    }
  }

  bool isTransitioning() const { return state_ == STATE_TRANSITIONING; }

private:
  struct Particle { uint8_t x0, y0, x1, y1; };

  static inline bool getPx(const uint8_t buf[CANVAS_H][CANVAS_STRIDE], uint8_t x, uint8_t y) {
    return (buf[y][x >> 3] & (1 << (x & 7))) != 0;
  }

  uint16_t collectPixels(const uint8_t buf[CANVAS_H][CANVAS_STRIDE], uint8_t* ox, uint8_t* oy) {
    uint16_t total = 0;
    for (uint8_t y = 0; y < CANVAS_H; y++)
      for (uint8_t x = 0; x < CANVAS_W; x++)
        if (getPx(buf, x, y)) total++;
    if (total == 0) return 0;

    uint16_t n = 0, seen = 0;
    for (uint8_t y = 0; y < CANVAS_H; y++) {
      for (uint8_t x = 0; x < CANVAS_W; x++) {
        if (getPx(buf, x, y)) {
          if (total <= MAX_MORPH_PIXELS || ((seen * MAX_MORPH_PIXELS) / total) >= n) {
            if (n < MAX_MORPH_PIXELS) { ox[n] = x; oy[n] = y; n++; }
          }
          seen++;
        }
      }
    }
    return n;
  }

  void buildMorphParticles() {
    uint8_t srcX[MAX_MORPH_PIXELS], srcY[MAX_MORPH_PIXELS];
    uint8_t dstX[MAX_MORPH_PIXELS], dstY[MAX_MORPH_PIXELS];
    uint16_t nSrc = collectPixels(bufFrom_, srcX, srcY);
    uint16_t nDst = collectPixels(bufTo_,   dstX, dstY);
    uint16_t cnt  = max(nSrc, nDst);
    if (cnt > MAX_MORPH_PIXELS) cnt = MAX_MORPH_PIXELS;
    partCount_ = cnt;

    for (uint16_t i = 0; i < cnt; i++) {
      uint16_t si = (nSrc > 0) ? (((i * nSrc) / cnt) * 7 % nSrc) : 0;
      uint16_t di = (nDst > 0) ? ((i * nDst) / cnt) : 0;
      parts_[i].x0 = (nSrc > 0) ? srcX[si] : (CANVAS_W / 2);
      parts_[i].y0 = (nSrc > 0) ? srcY[si] : (CANVAS_H / 2);
      parts_[i].x1 = (nDst > 0) ? dstX[di] : (CANVAS_W / 2);
      parts_[i].y1 = (nDst > 0) ? dstY[di] : (CANVAS_H / 2);
    }
  }

  uint8_t         bufFrom_[CANVAS_H][CANVAS_STRIDE] = {};
  uint8_t         bufTo_[CANVAS_H][CANVAS_STRIDE]   = {};
  Particle        parts_[MAX_MORPH_PIXELS];
  uint16_t        partCount_   = 0;
  State           state_       = STATE_EMPTY;
  TransitionStyle style_       = TRANS_MORPH;
  float           progress_    = 1.0f;
  float           durationSec_ = 0.5f;
};

} // namespace Lyrics
