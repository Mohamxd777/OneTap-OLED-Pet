#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>
#include "AnimalSprites.h"
#include "PenguinWinterScene.h"
#include "../eyes.h"

// ============================================================================
// animals/AnimalScenes.h
// DeskBuddy v1.0 Phase 4 — Complete Original Animal Animation Collection.
//
// 8 Distinct Animal Animations (128x64 monochrome, 60 FPS, zero heap!):
//   0: Penguin Winter  (SIGNATURE scene: snowy world, playing penguins, DeskBuddy
//                       wrapped in cozy scarf/blanket from the cold!)
//   1: Penguin Parade  (4 penguins marching single-file; one slips & catches up)
//   2: Penguin Dance   (Two penguins dancing & waving with DeskBuddy cheering)
//   3: Sleepy Penguin  (Moonlit ice floe, curled penguin snoring zZ, calm snow)
//   4: Curious Cat     (Cat batting bouncing yarn ball beside DeskBuddy's eyes)
//   5: Happy Puppy     (Floppy-eared puppy trotting, wagging tail & hopping)
//   6: Bunny Meadow    (Rabbit hopping in arcs across grassy hills, tall ears)
//   7: Forest Friends  (Blinking Owl on branch, Fox trotting, Duck & Bear wave)
// ============================================================================

namespace AnimalMod {

enum AnimalSceneId : uint8_t {
  ANIMAL_PENGUIN_WINTER = 0,
  ANIMAL_PENGUIN_PARADE = 1,
  ANIMAL_PENGUIN_DANCE  = 2,
  ANIMAL_PENGUIN_NAP    = 3,
  ANIMAL_CURIOUS_CAT    = 4,
  ANIMAL_HAPPY_PUPPY    = 5,
  ANIMAL_BUNNY_MEADOW   = 6,
  ANIMAL_FOREST_FRIENDS = 7,
  ANIMAL_SCENE_COUNT    = 8
};

inline bool isValidAnimalScene(int32_t idx) {
  return idx >= 0 && idx < (int32_t)ANIMAL_SCENE_COUNT;
}

inline const char* animalSceneName(AnimalSceneId id) {
  switch (id) {
    case ANIMAL_PENGUIN_WINTER: return "Penguin Winter";
    case ANIMAL_PENGUIN_PARADE: return "Penguin Parade";
    case ANIMAL_PENGUIN_DANCE:  return "Penguin Dance";
    case ANIMAL_PENGUIN_NAP:    return "Sleepy Penguin";
    case ANIMAL_CURIOUS_CAT:    return "Curious Cat";
    case ANIMAL_HAPPY_PUPPY:    return "Happy Puppy";
    case ANIMAL_BUNNY_MEADOW:   return "Bunny Meadow";
    case ANIMAL_FOREST_FRIENDS: return "Forest Friends";
    default:                    return "Penguin Winter";
  }
}

class AnimalShow {
public:
  void begin() {
    winter_.begin();
    active_    = ANIMAL_PENGUIN_WINTER;
    sceneSec_  = 0.0f;
  }

  void setScene(AnimalSceneId id) {
    active_   = (AnimalSceneId)((uint8_t)id % ANIMAL_SCENE_COUNT);
    sceneSec_ = 0.0f;
  }

  void nextScene() {
    setScene((AnimalSceneId)(((uint8_t)active_ + 1) % ANIMAL_SCENE_COUNT));
  }

  AnimalSceneId activeScene() const { return active_; }

  void update(float dt, uint32_t nowMs) {
    sceneSec_ += dt;
    if (active_ == ANIMAL_PENGUIN_WINTER) {
      winter_.update(dt, nowMs);
    }
  }

  void render(Adafruit_SSD1306& oled, uint32_t nowMs, bool showLabel = true) const {
    switch (active_) {
      case ANIMAL_PENGUIN_WINTER:
        winter_.render(oled, nowMs);
        break;
      case ANIMAL_PENGUIN_PARADE:
        drawPenguinParade(oled, nowMs);
        break;
      case ANIMAL_PENGUIN_DANCE:
        drawPenguinDance(oled, nowMs);
        break;
      case ANIMAL_PENGUIN_NAP:
        drawPenguinNap(oled, nowMs);
        break;
      case ANIMAL_CURIOUS_CAT:
        drawCuriousCat(oled, nowMs);
        break;
      case ANIMAL_HAPPY_PUPPY:
        drawHappyPuppy(oled, nowMs);
        break;
      case ANIMAL_BUNNY_MEADOW:
        drawBunnyMeadow(oled, nowMs);
        break;
      case ANIMAL_FOREST_FRIENDS:
        drawForestFriends(oled, nowMs);
        break;
      default:
        winter_.render(oled, nowMs);
        break;
    }

    // Subtle auto-fading scene title pill for first 1.6s (keeps full screen unobstructed!)
    if (showLabel && sceneSec_ < 1.6f) {
      oled.fillRect(0, 0, 128, 10, SSD1306_BLACK);
      oled.setTextSize(1);
      oled.setTextColor(SSD1306_WHITE);
      oled.setCursor(3, 1);
      oled.print(animalSceneName(active_));
      oled.drawFastHLine(0, 9, 128, SSD1306_WHITE);
    }
  }

  // Reusable mini animal visitor helper for Secret Events & Home idle cameos!
  static void drawMiniVisitor(Adafruit_SSD1306& oled, uint8_t kind,
                              int16_t x, int16_t y, bool flipX, uint32_t nowMs) {
    bool f = ((nowMs / 220) & 1) == 0;
    switch (kind % 6) {
      case 0: drawSpriteP(oled, x, y, f ? SPR_PENGUIN_WALK_A : SPR_PENGUIN_WALK_B, 12, 14, flipX); break;
      case 1: drawSpriteP(oled, x, y, f ? SPR_CAT_A : SPR_CAT_B, 14, 12, flipX); break;
      case 2: drawSpriteP(oled, x, y, f ? SPR_DOG_A : SPR_DOG_B, 15, 12, flipX); break;
      case 3: drawSpriteP(oled, x, y, f ? SPR_RABBIT_SIT : SPR_RABBIT_HOP, 12, 14, flipX); break;
      case 4: drawSpriteP(oled, x, y, f ? SPR_DUCK_A : SPR_DUCK_B, 13, 11, flipX); break;
      default:drawSpriteP(oled, x, y, f ? SPR_BEAR_A : SPR_BEAR_WAVE, 14, 13, flipX); break;
    }
  }

private:
  // 1) PENGUIN PARADE: 4 penguins marching; #3 slips comically & scurries back!
  void drawPenguinParade(Adafruit_SSD1306& oled, uint32_t nowMs) const {
    oled.clearDisplay();
    oled.drawFastHLine(0, 54, 128, SSD1306_WHITE);
    for (int16_t x = 4; x < 124; x += 14) oled.drawFastHLine(x, 58, 5, SSD1306_WHITE);

    // DeskBuddy peeking curiously from above!
    EyeEngine::drawMiniEyes(oled, 64, 16, nowMs, false);

    float cycle = fmodf(sceneSec_, 7.5f);
    int16_t leadX = (int16_t)(-16.0f + (cycle / 7.5f) * 195.0f);
    for (int8_t i = 0; i < 4; i++) {
      int16_t px = leadX - i * 20;
      if (px < -16 || px > 132) continue;
      if (i == 2 && cycle > 2.4f && cycle < 4.0f) {
        drawSpriteP(oled, px, 43, SPR_PENGUIN_SLIP, 14, 12, false);
        oled.drawPixel(px + 4, 39, SSD1306_WHITE);
        oled.drawPixel(px + 9, 40, SSD1306_WHITE);
      } else {
        bool a = (((nowMs / 180) + i) & 1) == 0;
        drawSpriteP(oled, px, 40, a ? SPR_PENGUIN_WALK_A : SPR_PENGUIN_WALK_B, 12, 14, false);
      }
    }
    // Gently drifting snow dots
    for (uint8_t k = 0; k < 8; k++) {
      oled.drawPixel((k * 19 + nowMs / 45) % 128, (k * 13 + nowMs / 35) % 52, SSD1306_WHITE);
    }
  }

  // 2) PENGUIN DANCE: Two penguins grooving with musical sparkles & DeskBuddy happy!
  void drawPenguinDance(Adafruit_SSD1306& oled, uint32_t nowMs) const {
    oled.clearDisplay();
    oled.drawFastHLine(0, 56, 128, SSD1306_WHITE);
    EyeEngine::drawMiniEyes(oled, 64, 15, nowMs, true);

    float beat = sinf(nowMs * 0.0085f);
    int16_t hop1 = (beat > 0.0f) ? (int16_t)(-beat * 6.0f) : 0;
    int16_t hop2 = (beat < 0.0f) ? (int16_t)(beat * 6.0f) : 0;
    bool wave = ((nowMs / 360) & 1) == 0;

    drawSpriteP(oled, 24, 41 + hop1, wave ? SPR_PENGUIN_WAVE : SPR_PENGUIN_WALK_A, 12, 14, false);
    drawSpriteP(oled, 90, 41 + hop2, wave ? SPR_PENGUIN_WALK_B : SPR_PENGUIN_WAVE, 12, 14, true);

    // Center mini dancing penguin
    drawSpriteP(oled, 58, 43 + ((hop1 + hop2) / 2), ((nowMs / 240) & 1) ? SPR_PENGUIN_WALK_A : SPR_PENGUIN_WAVE, 12, 14, false);

    // Bouncing music notes
    int16_t ny = 28 + (int16_t)(sinf(nowMs * 0.007f) * 3.0f);
    oled.fillCircle(44, ny, 2, SSD1306_WHITE); oled.drawFastVLine(46, ny - 6, 7, SSD1306_WHITE);
    oled.fillCircle(80, ny - 2, 2, SSD1306_WHITE); oled.drawFastVLine(82, ny - 8, 7, SSD1306_WHITE);
  }

  // 3) SLEEPY PENGUIN: Cozy moonlit ice floe + gentle zZ snoring + calm snow
  void drawPenguinNap(Adafruit_SSD1306& oled, uint32_t nowMs) const {
    oled.clearDisplay();
    // Crescent moon & quiet stars
    oled.fillCircle(104, 14, 7, SSD1306_WHITE);
    oled.fillCircle(107, 12, 6, SSD1306_BLACK);
    if ((nowMs / 500) & 1) oled.drawPixel(18, 12, SSD1306_WHITE);
    oled.drawPixel(34, 8, SSD1306_WHITE);
    oled.drawPixel(82, 10, SSD1306_WHITE);

    // Floating ice floe + gently rippling icy water
    int16_t bob = (int16_t)roundf(sinf(nowMs * 0.002f) * 1.4f);
    oled.drawRoundRect(24, 46 + bob, 80, 10, 4, SSD1306_WHITE);
    for (int16_t x = 4; x < 120; x += 16) {
      int16_t wx = (x + (int16_t)(nowMs / 120)) % 120;
      oled.drawFastHLine(wx, 60, 7, SSD1306_WHITE);
    }

    // Two cozy curled sleeping penguins side by side
    drawSpriteP(oled, 44, 37 + bob, SPR_PENGUIN_SLEEP, 12, 10, false);
    drawSpriteP(oled, 68, 37 + bob, SPR_PENGUIN_SLEEP, 12, 10, true);

    // Drifting 'z' / 'Z' snore letters
    int16_t zOff = (int16_t)((nowMs / 260) % 14);
    oled.setTextSize(1); oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(54 + zOff / 3, 30 - zOff); oled.print('z');
    oled.setCursor(74 + ((zOff + 7) % 14) / 3, 31 - ((zOff + 7) % 14)); oled.print('Z');
  }

  // 4) CURIOUS CAT: Cat batting a bouncing yarn ball while DeskBuddy watches!
  void drawCuriousCat(Adafruit_SSD1306& oled, uint32_t nowMs) const {
    oled.clearDisplay();
    oled.drawFastHLine(0, 56, 128, SSD1306_WHITE);
    EyeEngine::drawMiniEyes(oled, 64, 15, nowMs, false);

    float t = nowMs * 0.001f;
    float cx = 64.0f + sinf(t * 1.25f) * 34.0f;
    bool faceLeft = (cosf(t * 1.25f) < 0.0f);
    bool pounce   = ((nowMs / 230) & 1) == 0;

    drawSpriteP(oled, (int16_t)cx - 7, 44, pounce ? SPR_CAT_B : SPR_CAT_A, 14, 12, faceLeft);

    // Bouncing yarn ball just ahead of the cat!
    int16_t bx = (int16_t)cx + (faceLeft ? -16 : 16);
    int16_t by = 52 - (int16_t)(fabsf(sinf(t * 4.5f)) * 12.0f);
    oled.drawCircle(bx, by, 4, SSD1306_WHITE);
    oled.drawLine(bx - 2, by - 2, bx + 2, by + 2, SSD1306_WHITE);
    oled.drawLine(bx - 2, by + 2, bx + 2, by - 2, SSD1306_WHITE);
  }

  // 5) HAPPY PUPPY: Floppy-eared puppy trotting, tail wagging & hopping happily!
  void drawHappyPuppy(Adafruit_SSD1306& oled, uint32_t nowMs) const {
    oled.clearDisplay();
    oled.drawFastHLine(0, 56, 128, SSD1306_WHITE);
    EyeEngine::drawMiniEyes(oled, 64, 15, nowMs, true);

    float t = nowMs * 0.001f;
    float dx = 64.0f + sinf(t * 1.6f) * 40.0f;
    bool flip = (cosf(t * 1.6f) < 0.0f);
    int16_t hop = (int16_t)(-fabsf(sinf(t * 6.5f)) * 5.0f);
    bool f = ((nowMs / 160) & 1) == 0;

    drawSpriteP(oled, (int16_t)dx - 7, 44 + hop, f ? SPR_DOG_A : SPR_DOG_B, 15, 12, flip);

    // Cute pixel bone treat bouncing gently at center
    int16_t ty = 52;
    oled.drawFastHLine(60, ty, 8, SSD1306_WHITE);
    oled.fillCircle(59, ty - 1, 1, SSD1306_WHITE); oled.fillCircle(59, ty + 1, 1, SSD1306_WHITE);
    oled.fillCircle(69, ty - 1, 1, SSD1306_WHITE); oled.fillCircle(69, ty + 1, 1, SSD1306_WHITE);
  }

  // 6) BUNNY MEADOW: Rabbit hopping in parabolic arcs across grassy hills!
  void drawBunnyMeadow(Adafruit_SSD1306& oled, uint32_t nowMs) const {
    oled.clearDisplay();
    // Rolling meadow hills & little sun
    oled.drawCircle(112, 12, 5, SSD1306_WHITE);
    for (int16_t x = 0; x < 128; x++) {
      int16_t gy = 53 + (int16_t)roundf(sinf(x * 0.06f) * 2.5f);
      oled.drawPixel(x, gy, SSD1306_WHITE);
    }

    float cyc = fmodf(sceneSec_, 6.0f);
    float bx  = -12.0f + (cyc / 6.0f) * 150.0f;
    float hopPhase = fmodf(cyc * 1.7f, 1.0f);
    bool inAir = (hopPhase < 0.65f);
    int16_t arcY = inAir ? (int16_t)(sinf((hopPhase / 0.65f) * 3.14159f) * 16.0f) : 0;

    drawSpriteP(oled, (int16_t)bx, 41 - arcY, inAir ? SPR_RABBIT_HOP : SPR_RABBIT_SIT, 12, 14, false);

    // Second bunny sitting & watching curiously on the hill
    drawSpriteP(oled, 96, 40, SPR_RABBIT_SIT, 12, 14, true);
  }

  // 7) FOREST FRIENDS: Blinking Owl on branch, Fox trotting, Duck waddling & Bear waving!
  void drawForestFriends(Adafruit_SSD1306& oled, uint32_t nowMs) const {
    oled.clearDisplay();
    // Tree branch top-left for Owl
    oled.drawFastHLine(0, 26, 36, SSD1306_WHITE);
    oled.drawFastHLine(0, 27, 34, SSD1306_WHITE);
    bool owlBlink = ((nowMs % 2800) < 160);
    drawSpriteP(oled, 12, 13, owlBlink ? SPR_OWL_BLINK : SPR_OWL_OPEN, 13, 13, false);

    // Ground line
    oled.drawFastHLine(0, 56, 128, SSD1306_WHITE);

    // Friendly Bear waving on the right
    bool bearWave = ((nowMs / 420) & 1) == 0;
    drawSpriteP(oled, 102, 43, bearWave ? SPR_BEAR_WAVE : SPR_BEAR_A, 14, 13, true);

    // Fox trotting across the center & Duck waddling behind!
    float p = fmodf(sceneSec_, 7.0f) / 7.0f;
    int16_t fx = (int16_t)(-16.0f + p * 124.0f);
    int16_t dx = fx - 24;
    bool step  = ((nowMs / 200) & 1) == 0;
    if (fx > -16 && fx < 100) drawSpriteP(oled, fx, 44, step ? SPR_FOX_A : SPR_FOX_B, 15, 12, false);
    if (dx > -14 && dx < 96)  drawSpriteP(oled, dx, 45, step ? SPR_DUCK_A : SPR_DUCK_B, 13, 11, false);
  }

  PenguinWinterScene winter_;
  AnimalSceneId      active_   = ANIMAL_PENGUIN_WINTER;
  float              sceneSec_ = 0.0f;
};

} // namespace AnimalMod
