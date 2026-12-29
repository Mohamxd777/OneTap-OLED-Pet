#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ============================================================================
// animals/AnimalSprites.h
// DeskBuddy v1.0 Phase 4 — Handcrafted 1-bit PROGMEM Animal Pixel-Art Sprites.
//
// All bitmaps live strictly in Flash (PROGMEM) — zero RAM footprint!
// Each animal has its own unmistakable silhouette and multi-frame motion:
//   - Penguin: 6 distinct poses (walk A/B, wave, belly-slide, comic slip, sleep)
//   - Cat    : 2 frames (sit tail-up, playful pounce/paw)
//   - Dog    : 2 frames (floppy-ear trot + tail wag)
//   - Rabbit : 2 frames (seated tall ears, mid-hop)
//   - Duck   : 2 frames (waddle A/B + wing flap)
//   - Fox    : 2 frames (bushy tail trot A/B)
//   - Owl    : 2 frames (wide eyes perched, sleepy blink)
//   - Bear   : 2 frames (round-eared stand, friendly wave)
// ============================================================================

namespace AnimalMod {

// Helper to draw a PROGMEM 1-bit bitmap optionally flipped horizontally (zero heap!)
inline void drawSpriteP(Adafruit_SSD1306& oled, int16_t x, int16_t y,
                        const uint8_t* bmp, uint8_t w, uint8_t h,
                        bool flipX = false, uint16_t color = SSD1306_WHITE) {
  uint8_t rowBytes = (w + 7) >> 3;
  for (uint8_t r = 0; r < h; r++) {
    for (uint8_t c = 0; c < w; c++) {
      uint8_t b = pgm_read_byte(bmp + r * rowBytes + (c >> 3));
      if (b & (0x80 >> (c & 7))) {
        int16_t dx = flipX ? (x + (w - 1 - c)) : (x + c);
        oled.drawPixel(dx, y + r, color);
      }
    }
  }
}

// ==================== PENGUIN (6 UNIQUE FRAMES!) ====================
// 12x14 Walking Frame A (left foot forward, white belly cutout, cute beak!)
static const uint8_t SPR_PENGUIN_WALK_A[] PROGMEM = {
  0x1E, 0x00, // ...####.....
  0x3F, 0x00, // ..######....
  0x2D, 0x80, // ..#.###.#... (eyes)
  0x3F, 0xC0, // ..########.. (beak right)
  0x1E, 0x00, // ...####.....
  0x33, 0x00, // ..##..##.... (belly)
  0x71, 0x80, // .###...##... (flipper)
  0x71, 0xC0, // .###...###..
  0x31, 0x80, // ..##...##...
  0x33, 0x00, // ..##..##....
  0x1E, 0x00, // ...####.....
  0x0C, 0x00, // ....##......
  0x18, 0x60, // ...##....##. (step A)
  0x38, 0x00  // ..###.......
};

// 12x14 Walking Frame B (right foot forward, flippers tucked)
static const uint8_t SPR_PENGUIN_WALK_B[] PROGMEM = {
  0x1E, 0x00,
  0x3F, 0x00,
  0x2D, 0x80,
  0x3F, 0xC0,
  0x1E, 0x00,
  0x33, 0x00,
  0x31, 0x80,
  0x71, 0x80,
  0x71, 0xC0,
  0x33, 0x00,
  0x1E, 0x00,
  0x0C, 0x00,
  0x0C, 0xC0, // ....##..##.. (step B)
  0x00, 0xE0  // ........###.
};

// 12x14 Waving Frame (raised flipper greeting DeskBuddy!)
static const uint8_t SPR_PENGUIN_WAVE[] PROGMEM = {
  0x1E, 0x00,
  0x3F, 0x00,
  0x2D, 0x80,
  0x3F, 0xC0,
  0x1E, 0x40, // ...####..#.. (raised wing tip)
  0x33, 0xC0, // ..##..####.. (waving wing!)
  0x71, 0x80,
  0x71, 0x00,
  0x31, 0x80,
  0x33, 0x00,
  0x1E, 0x00,
  0x0C, 0x00,
  0x1E, 0x00,
  0x33, 0x00
};

// 16x10 Belly-Slide Frame (flat streamlined penguin sliding on ice!)
static const uint8_t SPR_PENGUIN_SLIDE[] PROGMEM = {
  0x00, 0x3C, // ..........####..
  0x00, 0x7E, // .........######.
  0x01, 0xEB, // .......####.#.## (eye + beak)
  0x07, 0xFF, // .....###########
  0x1F, 0xFE, // ...############.
  0x7F, 0x9E, // .#######..####.. (white belly stripe)
  0xFF, 0x0C, // ########....##..
  0x7E, 0x00, // .######......... (trailing feet)
  0x18, 0x00, // ...##...........
  0x00, 0x00
};

// 14x12 Comic Slip Frame (tipped back with feet kicked up in air!)
static const uint8_t SPR_PENGUIN_SLIP[] PROGMEM = {
  0x00, 0x18, // ...........##. (kicked foot!)
  0x00, 0x30, // ..........##..
  0x1E, 0x60, // ...####..##... (head + foot)
  0x3F, 0xC0, // ..########....
  0x2D, 0x80, // ..#.###.#..... (surprised eyes)
  0x7F, 0x00, // .#######......
  0xF3, 0x80, // ####..###..... (belly)
  0x73, 0xC0, // .###..####....
  0x3F, 0xE0, // ..#########...
  0x1F, 0x80, // ...######.....
  0x0E, 0x00, // ....###.......
  0x00, 0x00
};

// 12x10 Sleeping Curled Penguin
static const uint8_t SPR_PENGUIN_SLEEP[] PROGMEM = {
  0x00, 0x00,
  0x0F, 0x00, // ....####....
  0x3F, 0xC0, // ..########..
  0x79, 0xE0, // .####..####. (closed eye slit)
  0x7F, 0xE0, // .##########.
  0xF3, 0xF0, // ####..######
  0xF1, 0xF0, // ####...#####
  0x7F, 0xE0, // .##########.
  0x3F, 0xC0, // ..########..
  0x00, 0x00
};

// ==================== CAT (14x12, 2 FRAMES) ====================
static const uint8_t SPR_CAT_A[] PROGMEM = {
  0x42, 0x00, // .#....#....... (pointy cat ears!)
  0xE7, 0x00, // ###..###......
  0xFF, 0x00, // ########......
  0xDB, 0x00, // ##.##.##...... (eyes)
  0xFF, 0x04, // ########.....# (curled tail tip)
  0x7E, 0x0C, // .######.....##
  0x7E, 0x18, // .######....##.
  0x7F, 0x30, // .#######..##..
  0x7F, 0xE0, // .##########...
  0x7F, 0xC0, // .#########....
  0x6C, 0x00, // .##.##........ (paws)
  0x6C, 0x00
};

static const uint8_t SPR_CAT_B[] PROGMEM = {
  0x42, 0x00,
  0xE7, 0x00,
  0xFF, 0x00,
  0xDB, 0x00,
  0xFF, 0x08, // tail swayed!
  0x7E, 0x18,
  0xFF, 0x10, // raised paw forward!
  0x7F, 0x30,
  0x7F, 0xE0,
  0x7F, 0xC0,
  0x36, 0x00,
  0x36, 0x00
};

// ==================== DOG / PUPPY (15x12, 2 FRAMES) ====================
static const uint8_t SPR_DOG_A[] PROGMEM = {
  0x00, 0x38, // ..........###.. (head)
  0x00, 0x7C, // .........#####.
  0x00, 0xEE, // ........###.### (floppy ear + nose)
  0x40, 0xFE, // .#......####### (tail wag up)
  0x60, 0xFC, // .##.....######.
  0x3F, 0xF8, // ..###########.. (body)
  0x1F, 0xF0, // ...#########...
  0x1F, 0xF0, // ...#########...
  0x1C, 0x70, // ...###...###... (legs)
  0x18, 0x30, // ...##.....##...
  0x30, 0x18, // ..##.......##..
  0x00, 0x00
};

static const uint8_t SPR_DOG_B[] PROGMEM = {
  0x00, 0x38,
  0x00, 0x7C,
  0x00, 0xEE,
  0x00, 0xFE,
  0xC0, 0xFC, // tail wag back!
  0x7F, 0xF8,
  0x1F, 0xF0,
  0x1F, 0xF0,
  0x1C, 0x70,
  0x0C, 0x60, // trot legs swapped!
  0x06, 0xC0,
  0x00, 0x00
};

// ==================== RABBIT / BUNNY (12x14, 2 FRAMES) ====================
static const uint8_t SPR_RABBIT_SIT[] PROGMEM = {
  0x24, 0x00, // ..#..#...... (tall bunny ears!)
  0x24, 0x00,
  0x24, 0x00,
  0x3C, 0x00, // ..####......
  0x7E, 0x00, // .######.....
  0x76, 0x00, // .###.##..... (eye)
  0x7E, 0x00,
  0x3F, 0x00, // ..######....
  0x7F, 0x80, // .########...
  0xFF, 0xC0, // ##########.. (fluffy tail left)
  0x7F, 0xC0,
  0x3F, 0x80,
  0x31, 0x80, // ..##...##...
  0x73, 0xC0  // .###..####..
};

static const uint8_t SPR_RABBIT_HOP[] PROGMEM = {
  0x12, 0x00, // ...#..#..... (ears swept back)
  0x24, 0x00,
  0x24, 0x00,
  0x3C, 0x00,
  0x7E, 0x00,
  0x76, 0x00,
  0x7E, 0x00,
  0x3F, 0x00,
  0xFF, 0x80,
  0xFF, 0xE0, // outstretched hop!
  0x70, 0xE0,
  0xC0, 0x70,
  0x00, 0x00,
  0x00, 0x00
};

// ==================== DUCK (13x11, 2 FRAMES) ====================
static const uint8_t SPR_DUCK_A[] PROGMEM = {
  0x07, 0x00, // .....###.....
  0x0F, 0x80, // ....#####....
  0x0D, 0xF0, // ....##.#####. (eye + flat duck bill!)
  0x0F, 0x80, // ....#####....
  0x07, 0x00, // .....###.....
  0xCF, 0x80, // ##..#####.... (tail + chest)
  0xFF, 0xC0, // ##########...
  0x7F, 0xC0, // .#########...
  0x3F, 0x80, // ..#######....
  0x12, 0x00, // ...#..#...... (legs)
  0x36, 0x00  // ..##.##...... (webbed feet)
};

static const uint8_t SPR_DUCK_B[] PROGMEM = {
  0x07, 0x00,
  0x0F, 0x80,
  0x0D, 0xF0,
  0x0F, 0x80,
  0x47, 0x00, // wing flap!
  0xEF, 0x80,
  0xFF, 0xC0,
  0x7F, 0xC0,
  0x3F, 0x80,
  0x09, 0x00,
  0x1B, 0x00
};

// ==================== FOX (15x12, 2 FRAMES) ====================
static const uint8_t SPR_FOX_A[] PROGMEM = {
  0x00, 0x44, // .........#...#. (pointy fox ears)
  0x00, 0xEE, // ........###.###
  0x00, 0xFE, // ........#######
  0x00, 0x7F, // .........###### (sharp snout!)
  0x60, 0x7C, // .##......#####. (bushy tail)
  0xF3, 0xF8, // ####..#######..
  0xFF, 0xF0, // ############...
  0x7F, 0xF0, // .###########...
  0x1C, 0x70, // ...###...###...
  0x18, 0x30,
  0x30, 0x18,
  0x00, 0x00
};

static const uint8_t SPR_FOX_B[] PROGMEM = {
  0x00, 0x44,
  0x00, 0xEE,
  0x00, 0xFE,
  0x00, 0x7F,
  0xC0, 0x7C,
  0xF7, 0xF8,
  0xFF, 0xF0,
  0x7F, 0xF0,
  0x1C, 0x70,
  0x0C, 0x60,
  0x06, 0xC0,
  0x00, 0x00
};

// ==================== OWL (13x13, 2 FRAMES) ====================
static const uint8_t SPR_OWL_OPEN[] PROGMEM = {
  0x60, 0xC0, // .##.....##... (ear tufts!)
  0x7F, 0xC0, // .#########...
  0xFF, 0xE0, // ###########..
  0xC7, 0x18, // ##...###...## (big round owl eyes!)
  0xDB, 0xB8, // ##.##.###.###
  0xC7, 0x18, // ##...###...##
  0xFF, 0xE0, // ###########.. (beak)
  0xF9, 0xE0, // #####..####.. (chest feathers)
  0xF6, 0xE0, // ####.##.###..
  0xF9, 0xE0, // #####..####..
  0x7F, 0xC0, // .#########...
  0x3F, 0x80, // ..#######....
  0x24, 0x80  // ..#..#..#.... (talons)
};

static const uint8_t SPR_OWL_BLINK[] PROGMEM = {
  0x60, 0xC0,
  0x7F, 0xC0,
  0xFF, 0xE0,
  0xFF, 0xE0,
  0xCF, 0x38, // closed blinking eye lines
  0xFF, 0xE0,
  0xFF, 0xE0,
  0xF9, 0xE0,
  0xF6, 0xE0,
  0xF9, 0xE0,
  0x7F, 0xC0,
  0x3F, 0x80,
  0x24, 0x80
};

// ==================== BEAR (14x13, 2 FRAMES) ====================
static const uint8_t SPR_BEAR_A[] PROGMEM = {
  0x61, 0x80, // .##....##..... (round bear ears!)
  0xFF, 0xC0, // ##########....
  0xFF, 0xC0,
  0xDB, 0x40, // ##.##.##.#.... (eyes)
  0xE7, 0xC0, // ###..#####.... (snout)
  0x7F, 0x80, // .########.....
  0xFF, 0xC0, // ##########....
  0xFF, 0xC0,
  0xF3, 0xC0, // ####..####.... (belly patch)
  0xF3, 0xC0,
  0x7F, 0x80,
  0x61, 0x80,
  0x61, 0x80
};

static const uint8_t SPR_BEAR_WAVE[] PROGMEM = {
  0x61, 0x80,
  0xFF, 0xC0,
  0xFF, 0xC0,
  0xDB, 0x40,
  0xE7, 0xC8, // waving paw up!
  0x7F, 0xD8,
  0xFF, 0xF0,
  0xFF, 0xC0,
  0xF3, 0xC0,
  0xF3, 0xC0,
  0x7F, 0x80,
  0x61, 0x80,
  0x61, 0x80
};

// 5x5 Crisp Snowflake Sprite (PROGMEM)
static const uint8_t SPR_SNOWFLAKE[] PROGMEM = {
  0xA8, // #.#.#
  0x70, // .###.
  0xF8, // #####
  0x70, // .###.
  0xA8  // #.#.#
};

} // namespace AnimalMod
