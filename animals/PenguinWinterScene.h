#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>
#include "AnimalSprites.h"

// ============================================================================
// animals/PenguinWinterScene.h
// DeskBuddy v1.0 Phase 4 — THE SIGNATURE PENGUIN WINTER SCENE!
//
// Concept:
//   "DeskBuddy قاعد في الجو الساقع ومغطي وشه بشال / بطانية من البرد"
//   - Rich icy frozen world: snow hills, twinkling ice glints, hanging icicles,
//     tiny frozen pines/crystals, and multi-speed snowfall with periodic gusts.
//   - DeskBuddy seated cozily at center with a woven pixel-art winter scarf /
//     blanket wrapped up over its lower face (scalloped folds, knit pattern,
//     fluttering fringed tail, gentle breathing, blinking eyes, warm breath puff).
//   - 3 adorable penguins actively playing in a 5-act choreographed loop:
//       Act 0: Two penguins belly-sliding & chasing across the ice
//       Act 1: Penguin slips comically on ice (feet up + stars) & recovers
//       Act 2: Snowball toss arc & penguins gathering beside DeskBuddy
//       Act 3: Penguins waving at DeskBuddy while DeskBuddy looks & blinks
//       Act 4: Penguin parade march across a gentle snowfall gust
//
// 100% zero-heap, non-blocking 60 FPS!
// ============================================================================

namespace AnimalMod {

// Reusable Cozy Knitted Winter Scarf / Blanket renderer!
// Used BOTH in the Signature Penguin Winter Scene AND as a standalone
// Customization Accessory on DeskBuddy's Home face!
inline void drawCozyWinterScarf(Adafruit_SSD1306& oled, int16_t cx, int16_t topY,
                                int16_t halfW, int16_t height, uint32_t nowMs,
                                bool fullBlanketWrap = false) {
  float t = nowMs * 0.001f;
  int16_t breath = (int16_t)roundf(sinf(t * 2.4f) * 0.9f);
  int16_t sy     = topY + breath;

  // 1. Soft organic curved fabric mask covering cheeks/mouth (NOT a flat rectangle!)
  for (int16_t dx = -halfW; dx <= halfW; dx++) {
    // Cozy curved rim: rises gently at cheeks, dips slightly in center so eyes peek over!
    float norm  = (float)dx / (float)halfW;
    int16_t rim = (int16_t)roundf(-2.5f * (norm * norm) + cosf(dx * 0.35f) * 0.8f);
    int16_t y0  = sy + rim;
    int16_t colH = height - rim;
    if (colH < 4) colH = 4;

    // Clear underneath so the blanket/scarf cleanly covers DeskBuddy's lower face
    oled.drawFastVLine(cx + dx, y0, colH, SSD1306_BLACK);

    // Crisp fabric top hem & bottom hem
    oled.drawPixel(cx + dx, y0,     SSD1306_WHITE);
    oled.drawPixel(cx + dx, y0 + 1, (dx & 1) ? SSD1306_WHITE : SSD1306_BLACK); // ribbed cuff!
    if (y0 + colH - 1 < 64) oled.drawPixel(cx + dx, y0 + colH - 1, SSD1306_WHITE);

    // Woven knit / plaid pixel-art fold texture inside fabric
    for (int16_t py = y0 + 3; py < y0 + colH - 1 && py < 64; py++) {
      bool foldLine = (abs(dx) == halfW - 1) || (abs(dx) == (halfW / 2));
      bool knitDot  = (((dx + py) & 3) == 0) || (fullBlanketWrap && (((dx - py) & 5) == 0));
      if (foldLine || knitDot) {
        oled.drawPixel(cx + dx, py, SSD1306_WHITE);
      }
    }
  }

  // 2. Cozy scarf knot on right cheek + fluttering fringed tail in the winter breeze!
  int16_t kx = cx + halfW - 5;
  int16_t ky = sy + 2;
  oled.fillRoundRect(kx - 2, ky, 7, 7, 2, SSD1306_BLACK);
  oled.drawRoundRect(kx - 2, ky, 7, 7, 2, SSD1306_WHITE);
  oled.drawPixel(kx + 1, ky + 3, SSD1306_WHITE);

  // Fluttering scarf tail + pixel fringe tassels!
  int8_t flutter = (int8_t)roundf(sinf(t * 5.2f) * 2.2f);
  int16_t tx0 = kx + 3;
  int16_t ty0 = ky + 4;
  int16_t tx1 = min<int16_t>(124, tx0 + 9 + flutter / 2);
  int16_t ty1 = min<int16_t>(61,  ty0 + 8);
  oled.drawLine(tx0,     ty0,     tx1,     ty1,     SSD1306_WHITE);
  oled.drawLine(tx0 + 1, ty0 - 1, tx1 + 1, ty1 - 1, SSD1306_WHITE);
  oled.drawLine(tx0 + 2, ty0 - 2, tx1 + 2, ty1 - 2, SSD1306_WHITE);
  // Fringe tassels swaying at end of tail
  oled.drawPixel(tx1 + 1 + (flutter > 0 ? 1 : 0), ty1 + 1, SSD1306_WHITE);
  oled.drawPixel(tx1 + 3,                         ty1,     SSD1306_WHITE);
  oled.drawPixel(tx1 + 2,                         ty1 - 1, SSD1306_WHITE);
}

class PenguinWinterScene {
public:
  static constexpr uint8_t SNOW_COUNT = 18;

  struct SnowFlake {
    float   x;
    float   y;
    float   vy;
    uint8_t size; // 0=dot, 1=2px, 2=5x5 crystal
  };

  void begin() {
    for (uint8_t i = 0; i < SNOW_COUNT; i++) {
      flakes_[i].x    = (float)((i * 23 + 7) % 128);
      flakes_[i].y    = (float)((i * 19 + 3) % 52);
      flakes_[i].size = (i % 6 == 0) ? 2 : ((i % 3 == 0) ? 1 : 0);
      flakes_[i].vy   = 9.0f + (float)(i % 4) * 4.5f;
    }
    phaseSec_ = 0.0f;
  }

  void update(float dt, uint32_t nowMs) {
    phaseSec_ = fmodf(phaseSec_ + dt, 22.0f);
    // Occasional gentle snowfall wind gust every ~11s!
    float gustWave = sinf(nowMs * 0.00055f);
    gust_ = (gustWave > 0.55f) ? ((gustWave - 0.55f) * 2.2f) : 0.0f;

    float windVx = -6.0f - gust_ * 22.0f;
    for (uint8_t i = 0; i < SNOW_COUNT; i++) {
      float layerScale = (flakes_[i].size == 2) ? 1.15f : ((flakes_[i].size == 1) ? 0.9f : 0.65f);
      flakes_[i].x += (windVx * layerScale + sinf(nowMs * 0.002f + i) * 3.5f) * dt;
      flakes_[i].y += (flakes_[i].vy * (1.0f + gust_ * 0.6f)) * dt;
      if (flakes_[i].y > 53.0f) {
        flakes_[i].y = -3.0f;
        flakes_[i].x = (float)(((int)(flakes_[i].x + 37 + i * 11)) & 127);
      }
      if (flakes_[i].x < -4.0f)  flakes_[i].x += 132.0f;
      if (flakes_[i].x > 130.0f) flakes_[i].x -= 132.0f;
    }
  }

  void render(Adafruit_SSD1306& oled, uint32_t nowMs) const {
    float t = nowMs * 0.001f;
    oled.clearDisplay();

    // --- 1. Icy Environment: Hanging Icicles, Frozen Pines & Shimmering Ice Ground ---
    drawWinterEnvironment(oled, t, nowMs);

    // --- 2. DeskBuddy Seated in the Cold Wrapped in Cozy Scarf/Blanket! ---
    // DeskBuddy looks toward the penguins depending on the active act!
    int8_t lookX = 0;
    if (phaseSec_ < 5.0f)       lookX = (phaseSec_ < 2.5f) ? -3 : 3;
    else if (phaseSec_ < 9.5f)  lookX = -3; // Watching penguin slip on left!
    else if (phaseSec_ < 14.0f) lookX = (int8_t)roundf(sinf(t * 2.5f) * 3.0f);
    else if (phaseSec_ < 18.0f) lookX = ((nowMs / 900) % 2 == 0) ? -2 : 2;
    else                        lookX = 2;

    drawBundledDeskBuddy(oled, 64, 24, lookX, t, nowMs);

    // --- 3. Choreographed Playful Penguins (5 Distinct Multi-Frame Acts!) ---
    drawPenguinActors(oled, t, nowMs);

    // --- 4. Multi-Speed Falling Snowflakes & Gust Flurries ---
    for (uint8_t i = 0; i < SNOW_COUNT; i++) {
      int16_t sx = (int16_t)flakes_[i].x;
      int16_t sy = (int16_t)flakes_[i].y;
      if (flakes_[i].size == 2) {
        drawSpriteP(oled, sx - 2, sy - 2, SPR_SNOWFLAKE, 5, 5, false);
      } else if (flakes_[i].size == 1) {
        oled.fillRect(sx, sy, 2, 2, SSD1306_WHITE);
      } else {
        oled.drawPixel(sx, sy, SSD1306_WHITE);
      }
    }
    // Extra flurry dots during wind gusts
    if (gust_ > 0.2f) {
      for (uint8_t k = 0; k < 8; k++) {
        int16_t gx = (int16_t)((127 - ((nowMs / 18 + k * 29) % 128)));
        int16_t gy = (int16_t)(((nowMs / 24 + k * 17) % 50));
        oled.drawFastHLine(gx, gy, 2, SSD1306_WHITE);
      }
    }
  }

private:
  void drawWinterEnvironment(Adafruit_SSD1306& oled, float t, uint32_t nowMs) const {
    // Hanging frozen icicles along top-left & top-right edges
    static const uint8_t ICICLE_L[6] = { 7, 4, 9, 5, 3, 6 };
    static const uint8_t ICICLE_R[6] = { 5, 8, 4, 6, 3, 7 };
    for (uint8_t i = 0; i < 6; i++) {
      oled.drawFastVLine(2 + i * 3, 0, ICICLE_L[i], SSD1306_WHITE);
      oled.drawFastVLine(125 - i * 3, 0, ICICLE_R[i], SSD1306_WHITE);
    }

    // Small snow-dusted frozen pine trees & crystal rock in background
    // Left pine (x=10, y=38..50)
    oled.drawTriangle(10, 35, 5, 43, 15, 43, SSD1306_WHITE);
    oled.drawTriangle(10, 40, 4, 49, 16, 49, SSD1306_WHITE);
    oled.drawFastVLine(10, 49, 3, SSD1306_WHITE);
    // Right ice crystal spire (x=116, y=38..50)
    oled.drawTriangle(116, 36, 111, 50, 121, 50, SSD1306_WHITE);
    oled.drawTriangle(122, 41, 119, 50, 126, 50, SSD1306_WHITE);

    // Undulating snow & ice ground line (y = 51..63)
    for (int16_t x = 0; x < 128; x++) {
      int16_t gy = 52 + (int16_t)roundf(sinf(x * 0.07f) * 1.4f);
      oled.drawPixel(x, gy, SSD1306_WHITE);
      if ((x & 3) == 0) oled.drawPixel(x, gy + 2, SSD1306_WHITE);
    }

    // Shimmering specular ice glints sliding across the frozen ground
    int16_t glintX = (int16_t)((nowMs / 55) % 120);
    oled.drawFastHLine(glintX, 56, 6, SSD1306_WHITE);
    oled.drawFastHLine((glintX + 62) % 118, 59, 5, SSD1306_WHITE);
    oled.drawFastHLine((glintX + 95) % 118, 61, 4, SSD1306_WHITE);
    (void)t;
  }

  // DeskBuddy sitting in the cold with its lower face wrapped cozily in a scarf/blanket!
  void drawBundledDeskBuddy(Adafruit_SSD1306& oled, int16_t cx, int16_t cy,
                            int8_t lookX, float t, uint32_t nowMs) const {
    // Occasional gentle cold shiver every ~5.5 seconds (subtle 1px tremor)
    bool shivering = ((nowMs % 5600) < 340);
    int8_t shivX   = shivering ? (((nowMs / 55) & 1) ? 1 : -1) : 0;
    int16_t bx     = cx + shivX;
    int16_t by     = cy + (int16_t)roundf(sinf(t * 2.2f) * 0.8f);

    // Cozy knitted beanie cap sitting atop DeskBuddy's head!
    oled.drawCircle(bx, by - 4, 21, SSD1306_WHITE);
    oled.fillRect(bx - 22, by - 9, 45, 30, SSD1306_BLACK); // Keep dome arc only
    oled.drawFastHLine(bx - 20, by - 10, 41, SSD1306_WHITE);
    oled.drawFastHLine(bx - 19, by - 12, 39, SSD1306_WHITE);
    oled.fillCircle(bx, by - 25, 3, SSD1306_WHITE); // Cute beanie pom-pom!

    // DeskBuddy's signature big glossy eyes (100% recognizable identity!)
    bool blink = ((nowMs % 3600) < 130);
    int16_t lx = bx - 13;
    int16_t rx = bx + 13;
    int16_t ey = by - 1;
    if (blink) {
      oled.drawFastHLine(lx - 7, ey, 15, SSD1306_WHITE);
      oled.drawFastHLine(lx - 6, ey + 1, 13, SSD1306_WHITE);
      oled.drawFastHLine(rx - 7, ey, 15, SSD1306_WHITE);
      oled.drawFastHLine(rx - 6, ey + 1, 13, SSD1306_WHITE);
    } else {
      // Iconic glossy round DeskBuddy eyes (outer white ring, dark pupil, bright glint!)
      oled.fillCircle(lx, ey, 9, SSD1306_WHITE);
      oled.fillCircle(lx + lookX, ey, 5, SSD1306_BLACK);
      oled.fillCircle(lx + lookX - 2, ey - 2, 1, SSD1306_WHITE);

      oled.fillCircle(rx, ey, 9, SSD1306_WHITE);
      oled.fillCircle(rx + lookX, ey, 5, SSD1306_BLACK);
      oled.fillCircle(rx + lookX - 2, ey - 2, 1, SSD1306_WHITE);
    }

    // THE COZY WINTER SCARF / BLANKET wrapping up over the lower face & cheeks!
    // Covers mouth & bottom cheek curve while letting DeskBuddy's expressive eyes peek over!
    drawCozyWinterScarf(oled, bx, by + 5, 24, 19, nowMs, true);

    // Subtle warm breath puff rising from the scarf edge in the cold air!
    uint32_t breathCycle = nowMs % 3200;
    if (breathCycle < 950) {
      int16_t rise = (int16_t)(breathCycle / 95);
      oled.drawCircle(bx + 3 + (rise / 3), by + 4 - rise, (rise > 5) ? 2 : 1, SSD1306_WHITE);
    }
  }

  void drawPenguinActors(Adafruit_SSD1306& oled, float t, uint32_t nowMs) const {
    bool stepA = ((nowMs / 210) & 1) == 0;
    const uint8_t* walkSpr = stepA ? SPR_PENGUIN_WALK_A : SPR_PENGUIN_WALK_B;

    if (phaseSec_ < 5.0f) {
      // ACT 0: Two penguins belly-sliding across the ice while a 3rd chases!
      float p = phaseSec_ / 5.0f;
      int16_t s1x = (int16_t)(-16.0f + p * 148.0f);
      int16_t s2x = (int16_t)(-40.0f + p * 154.0f);
      int16_t chx = (int16_t)(128.0f - p * 44.0f);
      drawSpriteP(oled, s1x, 45, SPR_PENGUIN_SLIDE, 16, 10, false);
      drawSpriteP(oled, s2x, 49, SPR_PENGUIN_SLIDE, 16, 10, false);
      drawSpriteP(oled, chx, 42, walkSpr, 12, 14, true);
      // Ice spray pixels behind sliding penguins
      if (s1x > 4 && s1x < 124) {
        oled.drawPixel(s1x - 2, 52, SSD1306_WHITE);
        oled.drawPixel(s1x - 4, 50, SSD1306_WHITE);
      }
    } else if (phaseSec_ < 9.5f) {
      // ACT 1: Left penguin walks, slips comically on ice & recovers; right penguin laughs/waves!
      float a = phaseSec_ - 5.0f;
      if (a < 1.3f) {
        int16_t px = (int16_t)(4.0f + (a / 1.3f) * 20.0f);
        drawSpriteP(oled, px, 42, walkSpr, 12, 14, false);
      } else if (a < 3.1f) {
        // Comic slip feet-up + dizzy ice stars!
        int16_t slide = (int16_t)(24.0f + (a - 1.3f) * 4.5f);
        drawSpriteP(oled, slide, 44, SPR_PENGUIN_SLIP, 14, 12, false);
        if (((nowMs / 160) & 1) == 0) {
          oled.drawPixel(slide + 1, 41, SSD1306_WHITE);
          oled.drawPixel(slide + 6, 39, SSD1306_WHITE);
          oled.drawPixel(slide + 11, 41, SSD1306_WHITE);
        }
      } else {
        // Recovers & hops back up happily!
        int16_t hop = (a < 3.7f) ? -3 : 0;
        drawSpriteP(oled, 30, 42 + hop, SPR_PENGUIN_WAVE, 12, 14, false);
      }
      // Companion penguin on the right watching & waving
      drawSpriteP(oled, 98, 42, ((nowMs / 260) & 1) ? SPR_PENGUIN_WAVE : SPR_PENGUIN_WALK_A, 12, 14, true);
    } else if (phaseSec_ < 14.0f) {
      // ACT 2: Snowball toss arc between two penguins gathered around DeskBuddy!
      float a = phaseSec_ - 9.5f;
      drawSpriteP(oled, 16, 42, (a < 1.2f || a > 3.2f) ? SPR_PENGUIN_WAVE : SPR_PENGUIN_WALK_A, 12, 14, false);
      drawSpriteP(oled, 100, 42, (a > 1.8f && a < 3.2f) ? SPR_PENGUIN_WAVE : SPR_PENGUIN_WALK_B, 12, 14, true);
      // Parabolic snowball flight over ice
      float sp = fmodf(a, 2.25f) / 2.25f;
      bool toRight = (a < 2.25f);
      int16_t bx = toRight ? (int16_t)(28 + sp * 70) : (int16_t)(98 - sp * 70);
      int16_t by = (int16_t)(46 - sinf(sp * 3.14159f) * 26.0f);
      oled.fillCircle(bx, by, 2, SSD1306_WHITE);
      // Third tiny penguin peeking on far right
      drawSpriteP(oled, 113, 46, SPR_PENGUIN_SLEEP, 12, 10, true);
    } else if (phaseSec_ < 18.0f) {
      // ACT 3: Penguins gather around DeskBuddy & wave cheerfully!
      int16_t bounce1 = ((nowMs / 240) & 1) ? -2 : 0;
      int16_t bounce2 = (((nowMs + 120) / 240) & 1) ? -2 : 0;
      drawSpriteP(oled, 20, 42 + bounce1, SPR_PENGUIN_WAVE, 12, 14, false);
      drawSpriteP(oled, 96, 42 + bounce2, SPR_PENGUIN_WAVE, 12, 14, true);
      // Little penguin sliding gently across bottom foreground
      float p = (phaseSec_ - 14.0f) / 4.0f;
      drawSpriteP(oled, (int16_t)(12 + p * 88.0f), 50, SPR_PENGUIN_SLIDE, 16, 10, false);
    } else {
      // ACT 4: Cute 3-penguin parade marching in single file across the ice!
      float p = (phaseSec_ - 18.0f) / 4.0f;
      int16_t leadX = (int16_t)(-12.0f + p * 144.0f);
      for (int8_t k = 0; k < 3; k++) {
        int16_t px = leadX - k * 18;
        const uint8_t* spr = (((nowMs / 190) + k) & 1) ? SPR_PENGUIN_WALK_A : SPR_PENGUIN_WALK_B;
        if (px > -14 && px < 130) {
          drawSpriteP(oled, px, 43 + (k & 1), spr, 12, 14, false);
        }
      }
    }
    (void)t;
  }

  SnowFlake flakes_[SNOW_COUNT];
  float     phaseSec_ = 0.0f;
  float     gust_     = 0.0f;
};

} // namespace AnimalMod
