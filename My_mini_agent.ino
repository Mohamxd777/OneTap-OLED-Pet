// ============================================================================
// My_mini_agent v0.4 - Animated One-Touch Companion OS
//   + Arabic & English Lyrics DJ Visualizer (Circular Audio Visualizer +
//     DJ Bot w/ Headphones + Cute DJ Moves + 60 FPS Pixel Particle Morph!)
//   + Built-in Phone Web Companion (http://miniagent.local) for Live Synced Lyrics
//   + Animated Icon Carousel Main Menu (60 FPS spring slide + live icons)
//   + 14 Expressive Emotions + 18 Cute Animated Scenes
//   + BLE HID Phone Music Control ("Mini Agent") — 4-tap shortcut removed!
//   + 8 One-Touch Retro Games + Pomodoro + Stopwatch + 101 Quotes + Desk Clock
//   + 7 Fun & Tools (Breathing, 8-Ball, Dice/Coin, Jukebox, 3D Starfield,
//     Matrix Rain, Pet Mood Stats)
// ============================================================================

#include <Arduino.h>
#include <Wire.h>
#include <Preferences.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>

#include "config.h"
#include "input.h"
#include "sound.h"
#include "eyes.h"
#include "games.h"
#include "apps.h"
#include "music.h"
#include "lyrics/LyricsModule.h"
#include "wifi/WifiModule.h"
#include "battery/Battery.h"
#include "web_companion.h"

Adafruit_SSD1306           oled(OLED_WIDTH, OLED_HEIGHT, &Wire, -1, 600000UL, 400000UL);
Preferences                prefs;
TouchManager               touch;
SoundEngine                sound;
EyeEngine                  eyes;
GameSuite                  games;
PomodoroApp                pomodoro;
StopwatchApp               stopwatch;
QuotesApp                  quotes;
DeskClockApp               deskClock;
ToolsSuite                 tools;
MusicControllerApp         music;
Lyrics::LyricsModule       lyrics;
WifiMod::WifiManager       wifiMgr;
WifiMod::WifiUI            wifiUI;
BatteryMod::BatteryModule  battery;
BatteryMod::BatteryUi      batteryUI;
WebCompanion               webUI;

enum AppState : uint8_t {
  STATE_PET = 0,
  STATE_MAIN_MENU,
  STATE_LYRICS,
  STATE_MUSIC,
  STATE_WIFI,
  STATE_BATTERY,
  STATE_GAMES_MENU,
  STATE_GAME_PLAY,
  STATE_SCENES_MENU,
  STATE_SCENE_PLAY,
  STATE_TOOLS_MENU,
  STATE_TOOL_PLAY,
  STATE_SETTINGS_MENU,
  STATE_POMODORO,
  STATE_STOPWATCH,
  STATE_QUOTES,
  STATE_CLOCK
};

AppState appState = STATE_PET;
int8_t   menuSel  = 0;
int8_t   menuTop  = 0;
float    menuAnimOffset = 0.0f; // smooth 60 FPS spring slide animation for Main Menu!

bool     settingAutoMood = true;
bool     settingDimMode  = false;
uint8_t  petLove         = 80;
uint8_t  petFun          = 65;
uint32_t petCuddles      = 0;

uint32_t nextAutoMoodMs = 0;
uint8_t  showcaseIdx    = 0;
uint32_t moodReturnMs   = 0;
bool     wasCuddling    = false;

// Main-Screen Living Showcase: ONLY Home Screen Emotions (14) + Cute Scenes (18) = 32 total!
// (Fun & Tools, Lyrics DJ, and Battery Deck stay inside their own sections.)
enum MainAnimKind : uint8_t {
  ANIM_EMOTION = 0,
  ANIM_SCENE
};

struct MainShowcaseItem {
  MainAnimKind kind;
  uint8_t      param;
  uint16_t     durationMs;
};

static const MainShowcaseItem MAIN_SHOWCASE[] = {
  {ANIM_EMOTION, EMO_NORMAL,        4800},
  {ANIM_SCENE,   SCENE_READING,     4600},
  {ANIM_EMOTION, EMO_HAPPY,         3600},
  {ANIM_SCENE,   SCENE_WORKOUT,     4500},
  {ANIM_EMOTION, EMO_WINK,          3400},
  {ANIM_SCENE,   SCENE_COFFEE,      4500},
  {ANIM_EMOTION, EMO_STARRY,        3600},
  {ANIM_SCENE,   SCENE_GAMER,       4500},
  {ANIM_SCENE,   SCENE_HACKER,      4500},
  {ANIM_EMOTION, EMO_SURPRISED,     3400},
  {ANIM_SCENE,   SCENE_CHEF,        4500},
  {ANIM_EMOTION, EMO_COOL,          3600},
  {ANIM_SCENE,   SCENE_PIZZA,       4500},
  {ANIM_SCENE,   SCENE_RAINY,       4500},
  {ANIM_EMOTION, EMO_ANNOYED,       3400},
  {ANIM_SCENE,   SCENE_SUNNY_COOL,  4500},
  {ANIM_SCENE,   SCENE_ROCKET,      4500},
  {ANIM_SCENE,   SCENE_HEARTBEAT,   4500},
  {ANIM_EMOTION, EMO_SUSPICIOUS,    3400},
  {ANIM_SCENE,   SCENE_MEDITATE,    4500},
  {ANIM_SCENE,   SCENE_PARTY,       4500},
  {ANIM_EMOTION, EMO_LOVE,          3800},
  {ANIM_SCENE,   SCENE_GHOST,       4500},
  {ANIM_EMOTION, EMO_SHY,           3400},
  {ANIM_SCENE,   SCENE_CHARGING,    4500},
  {ANIM_EMOTION, EMO_SAD,           3400},
  {ANIM_SCENE,   SCENE_DJ_PARTY,    4800},
  {ANIM_EMOTION, EMO_ANGRY,         3200},
  {ANIM_SCENE,   SCENE_NIGHT_SLEEP, 4800},
  {ANIM_EMOTION, EMO_SLEEPY,        3600},
  {ANIM_SCENE,   SCENE_MUSIC,       4500},
  {ANIM_EMOTION, EMO_DIZZY,         3400}
};
constexpr uint8_t MAIN_SHOWCASE_LEN = sizeof(MAIN_SHOWCASE) / sizeof(MainShowcaseItem);

MainAnimKind activeMainAnim = ANIM_EMOTION;

// Main Menu (Lyrics + Music + Wi-Fi + Battery + Games + Cute Scenes + Timers + Tools)
static const char* const MAIN_MENU_ITEMS[] = {
  "Lyrics",
  "Music Control",
  "Wi-Fi Manager",
  "Battery Deck",
  "Games (8)",
  "Cute Scenes",
  "Pomodoro",
  "Stopwatch",
  "Desk Clock",
  "Focus Quotes",
  "Fun & Tools",
  "Settings",
  "Back to Pet"
};
constexpr uint8_t MAIN_MENU_COUNT = sizeof(MAIN_MENU_ITEMS) / sizeof(MAIN_MENU_ITEMS[0]);

static const char* const MAIN_MENU_SUBS[] = {
  "DJ Morph AR/EN",
  "BLE Phone Remote",
  "Scan & AP Portal",
  "EQ Power & Charge",
  "8 Retro Classics",
  "18 Animations!",
  "25m Deep Focus",
  "Timer & Laps",
  "Cairo Live NTP",
  "101 Daily Quotes",
  "Starfield & More",
  "Sound & Display",
  "Animated Eyes"
};

uint32_t lastFrameUs = 0;
String   serialLine;

// ============================================================================
// Helpers & State Switching
// ============================================================================
void applyContrast() { oled.dim(settingDimMode); }

void setRobotEmotion(Emotion emo, bool playSfx = true, uint32_t holdMs = 0) {
  eyes.setEmotion(emo);
  moodReturnMs = (holdMs > 0) ? (millis() + holdMs) : 0;
  if (playSfx) {
    switch (emo) {
      case EMO_HAPPY: case EMO_WINK: case EMO_STARRY: sound.play(SFX_HAPPY); break;
      case EMO_LOVE:       sound.play(SFX_LOVE_PURR); break;
      case EMO_ANNOYED:    sound.play(SFX_ANNOYED); break;
      case EMO_ANGRY:      sound.play(SFX_ANGRY); break;
      case EMO_SAD:        sound.play(SFX_SAD); break;
      case EMO_SURPRISED:  sound.play(SFX_SURPRISED); break;
      case EMO_SLEEPY:     sound.play(SFX_SLEEPY); break;
      case EMO_SUSPICIOUS: case EMO_SHY: sound.play(SFX_SUSPICIOUS); break;
      case EMO_DIZZY: case EMO_COOL:     sound.play(SFX_DIZZY); break;
      default: break;
    }
  }
  Serial.printf("[MOOD] %s\n", emotionName(emo));
}

void enterState(AppState s, int8_t defaultSel = 0) {
  appState       = s;
  menuSel        = defaultSel;
  menuTop        = 0;
  menuAnimOffset = 14.0f;
  touch.resetRapidTaps();
  if (s == STATE_PET) {
    activeMainAnim = ANIM_EMOTION;
    eyes.setScene(SCENE_NONE);
    eyes.setEmotion(EMO_NORMAL);
    moodReturnMs   = 0;
    wasCuddling    = false;
    nextAutoMoodMs = millis() + 5000;
  } else if (s == STATE_MUSIC) {
    music.enter();
  } else if (s == STATE_WIFI) {
    wifiUI.enter();
  } else if (s == STATE_LYRICS) {
    // Conditional Activation: if current track has no lyrics (instrumental),
    // load sample Arabic track when user explicitly opens Lyrics folder from menu;
    // otherwise restart active lyrics cleanly!
    if (!lyrics.shouldActivate()) {
      lyrics.loadSampleTrack(0);
    } else {
      lyrics.restartTrack();
    }
  }
  Serial.printf("[STATE] %d\n", (int)s);
}

// Zero-heap top-right status icons (Wi-Fi when WL_CONNECTED + BLE when connected)
void drawTopRightStatusIcons(Adafruit_SSD1306& target, bool wifiConnected, bool bleConnected) {
  int16_t rightX = 127;

  // 1. Crisp 7x7 Wi-Fi icon anchored at top-right when WL_CONNECTED
  if (wifiConnected) {
    const int16_t wx = rightX - 6; // x = 121..127
    target.fillRect(wx - 1, 0, 9, 8, SSD1306_BLACK);
    // 3 concentric Wi-Fi wave arcs + dot
    target.drawFastHLine(wx + 1, 1, 5, SSD1306_WHITE);
    target.drawPixel(wx,     2, SSD1306_WHITE);
    target.drawPixel(wx + 6, 2, SSD1306_WHITE);
    target.drawFastHLine(wx + 2, 3, 3, SSD1306_WHITE);
    target.drawPixel(wx + 1, 4, SSD1306_WHITE);
    target.drawPixel(wx + 5, 4, SSD1306_WHITE);
    target.drawPixel(wx + 3, 5, SSD1306_WHITE);
    target.drawPixel(wx + 3, 6, SSD1306_WHITE);
    rightX = wx - 2;
  }

  // 2. Crisp 5x7 Bluetooth rune icon anchored beside Wi-Fi when BLE connected
  if (bleConnected) {
    const int16_t bx = rightX - 4;
    target.fillRect(bx - 1, 0, 7, 8, SSD1306_BLACK);
    static const uint8_t BT_GLYPH[7] = {
      0b00100,
      0b00110,
      0b10101,
      0b01110,
      0b10101,
      0b00110,
      0b00100
    };
    for (uint8_t r = 0; r < 7; r++) {
      uint8_t row = BT_GLYPH[r];
      for (uint8_t c = 0; c < 5; c++) {
        if (row & (1 << (4 - c))) target.drawPixel(bx + c, 1 + r, SSD1306_WHITE);
      }
    }
  }
}

// Battery state-transition hook: throttles/pauses heavy tasks cleanly before power-off!
void onBatteryStateChange(BatteryMod::BatteryState newState,
                          BatteryMod::BatteryState prevState,
                          const BatteryMod::BatteryTelemetry& info) {
  (void)prevState;
  (void)info;
  if (newState == BatteryMod::BATT_CRITICAL_SHUTDOWN) {
    // Pause heavy subsystems (Wi-Fi radio, visualizer playback, buzzer) before power-off
    wifiMgr.setPowerMode(WifiMod::WIFI_PWR_CRITICAL_SHUTDOWN);
    lyrics.setPlaying(false);
    sound.setMuted(true);
    oled.dim(true);
    enterState(STATE_BATTERY);
  } else if (newState == BatteryMod::BATT_LOW_WARNING) {
    // Throttle Wi-Fi to modem-sleep and dim display to conserve LiPo charge
    wifiMgr.setPowerMode(WifiMod::WIFI_PWR_LOW_WARNING);
    oled.dim(true);
    sound.play(SFX_SAD);
  } else {
    // NORMAL / CHARGING / FULL -> restore normal radio, audio, and display contrast
    wifiMgr.setPowerMode(WifiMod::WIFI_PWR_NORMAL);
    sound.setMuted(prefs.getBool("muted", false));
    applyContrast();
    if (newState == BatteryMod::BATT_CHARGING) sound.play(SFX_SCORE);
  }
}

// Callbacks for the Built-in Local Web Companion
void onWebMode(const char* mode) {
  if (strcmp(mode, "lyrics") == 0) {
    // Conditional Activation guard: only enter Lyrics if active track has lyrics!
    if (lyrics.shouldActivate()) { sound.play(SFX_MENU_OPEN); enterState(STATE_LYRICS); }
    else                         { enterState(STATE_PET); }
  }
  else if (strcmp(mode, "pet") == 0)     { enterState(STATE_PET); }
  else if (strcmp(mode, "clock") == 0)   { enterState(STATE_CLOCK); }
  else if (strcmp(mode, "music") == 0)   { enterState(STATE_MUSIC); }
  else if (strcmp(mode, "battery") == 0) { enterState(STATE_BATTERY); }
}

void onWebEmo(uint8_t emo) {
  if (emo < EMO_COUNT) {
    enterState(STATE_PET);
    activeMainAnim = ANIM_EMOTION;
    eyes.setScene(SCENE_NONE);
    setRobotEmotion((Emotion)emo, true, 9000);
    nextAutoMoodMs = millis() + 10000;
  }
}

void onWebScene(uint8_t sc) {
  if (sc >= 1 && sc < SCENE_COUNT) {
    enterState(STATE_PET);
    activeMainAnim = ANIM_SCENE;
    eyes.setScene((ActivityScene)sc);
    moodReturnMs   = 0;
    nextAutoMoodMs = millis() + 10000;
    sound.play(SFX_MENU_SELECT);
  }
}

void onWebTool(const char* tool) {
  tools.setPetStats(petLove, petFun, petCuddles);
  if (strcmp(tool, "starfield") == 0)    tools.start(TOOL_STARFIELD);
  else if (strcmp(tool, "matrix") == 0)  tools.start(TOOL_MATRIX);
  else if (strcmp(tool, "breathe") == 0) tools.start(TOOL_BREATHE);
  else                                   tools.start(TOOL_JUKEBOX);
  enterState(STATE_TOOL_PLAY);
  sound.play(SFX_MENU_SELECT);
}

void applyMainShowcaseItem(uint8_t idx, uint32_t nowMs);

const char* onWebShowcase(const char* action) {
  if (strcmp(action, "toggle") == 0) {
    settingAutoMood = !settingAutoMood;
    prefs.putBool("automood", settingAutoMood);
    sound.play(SFX_MENU_TICK);
    return settingAutoMood ? "Auto-Cycle: ON" : "Auto-Cycle: OFF";
  }
  if (appState != STATE_PET) enterState(STATE_PET);
  showcaseIdx = (showcaseIdx + 1) % MAIN_SHOWCASE_LEN;
  applyMainShowcaseItem(showcaseIdx, millis());
  sound.play(SFX_MENU_TICK);
  return "Next Showcase Animation";
}

bool isWebBleConnected() { return music.isConnected(); }
bool isWebAutoCycle()    { return settingAutoMood; }

const char* getWebActiveAnimName() {
  switch (appState) {
    case STATE_LYRICS:    return "Lyrics DJ";
    case STATE_BATTERY:   return "Battery Deck";
    case STATE_MUSIC:     return "Music Remote";
    case STATE_CLOCK:     return "Desk Clock";
    case STATE_WIFI:      return "Wi-Fi Setup";
    case STATE_TOOL_PLAY: return "Fun & Tools";
    case STATE_GAME_PLAY: return "Retro Game";
    case STATE_PET:
      return (activeMainAnim == ANIM_SCENE) ? sceneName(eyes.getScene()) : emotionName(eyes.getEmotion());
    default: return "Menu";
  }
}

// ============================================================================
// Animated 60 FPS Main Menu Carousel with Custom Live Pixel Icons!
// ============================================================================
void drawMainMenuIcon(uint8_t idx, int16_t cx, int16_t cy, uint32_t nowMs) {
  float t = nowMs * 0.001f;
  switch (idx) {
    case 0: { // Lyrics: Spinning circular visualizer + bouncing musical note!
      int16_t r = 10 + (int16_t)(fabsf(sinf(t * 7.0f)) * 2.5f);
      oled.drawCircle(cx, cy, r, SSD1306_WHITE);
      for (int i = 0; i < 8; i++) {
        float a = i * 0.785f + t * 1.4f;
        oled.drawLine(cx + (int16_t)(cosf(a)*r), cy + (int16_t)(sinf(a)*r),
                      cx + (int16_t)(cosf(a)*(r+4)), cy + (int16_t)(sinf(a)*(r+4)), SSD1306_WHITE);
      }
      int16_t nb = (int16_t)(sinf(t * 8.0f) * 2.0f);
      oled.fillCircle(cx - 2, cy + 3 + nb, 2, SSD1306_WHITE);
      oled.drawFastVLine(cx, cy - 5 + nb, 9, SSD1306_WHITE);
      oled.drawLine(cx, cy - 5 + nb, cx + 4, cy - 3 + nb, SSD1306_WHITE);
      break;
    }
    case 1: { // Music Control: Speaker + pulsing sound waves!
      oled.fillRect(cx - 11, cy - 3, 5, 7, SSD1306_WHITE);
      oled.fillTriangle(cx - 6, cy - 3, cx - 6, cy + 3, cx + 1, cy - 8, SSD1306_WHITE);
      oled.fillTriangle(cx - 6, cy + 3, cx + 1, cy - 8, cx + 1, cy + 8, SSD1306_WHITE);
      int w = ((nowMs / 220) % 3);
      if (w >= 0) oled.drawCircle(cx + 3, cy, 4, SSD1306_WHITE);
      if (w >= 1) oled.drawCircle(cx + 3, cy, 8, SSD1306_WHITE);
      oled.fillRect(cx - 12, cy - 12, 16, 25, SSD1306_BLACK);
      // Redraw speaker crisp on top
      oled.fillRect(cx - 11, cy - 3, 5, 7, SSD1306_WHITE);
      oled.fillTriangle(cx - 6, cy - 3, cx - 6, cy + 3, cx + 1, cy - 8, SSD1306_WHITE);
      oled.fillTriangle(cx - 6, cy + 3, cx + 1, cy - 8, cx + 1, cy + 8, SSD1306_WHITE);
      break;
    }
    case 2: { // Wi-Fi Manager: Animated pulsing Wi-Fi radar arcs!
      oled.fillCircle(cx, cy + 7, 2, SSD1306_WHITE);
      uint8_t step = (nowMs / 250) % 4;
      if (step >= 1) oled.drawCircle(cx, cy + 7, 6, SSD1306_WHITE);
      if (step >= 2) oled.drawCircle(cx, cy + 7, 10, SSD1306_WHITE);
      if (step >= 3) oled.drawCircle(cx, cy + 7, 14, SSD1306_WHITE);
      // Mask lower half & side corners to form crisp Wi-Fi fan arcs!
      oled.fillRect(cx - 16, cy + 9, 33, 14, SSD1306_BLACK);
      oled.fillTriangle(cx, cy + 7, cx - 16, cy + 7, cx - 16, cy - 8, SSD1306_BLACK);
      oled.fillTriangle(cx, cy + 7, cx + 16, cy + 7, cx + 16, cy - 8, SSD1306_BLACK);
      oled.fillCircle(cx, cy + 7, 2, SSD1306_WHITE);
      break;
    }
    case 3: { // Battery Deck: Animated EQ battery icon!
      BatteryMod::BatteryUi::drawMainMenuIcon(oled, cx, cy, battery.telemetry(), nowMs);
      break;
    }
    case 4: { // Games: Animated bouncing gamepad!
      int16_t by = (int16_t)(sinf(t * 6.0f) * 2.5f);
      oled.drawRoundRect(cx - 12, cy - 7 + by, 24, 14, 5, SSD1306_WHITE);
      oled.fillRect(cx - 9, cy - 1 + by, 5, 2, SSD1306_WHITE);
      oled.fillRect(cx - 7, cy - 3 + by, 2, 6, SSD1306_WHITE);
      bool b = ((nowMs / 180) % 2 == 0);
      if (b) oled.fillCircle(cx + 5, cy + 1 + by, 2, SSD1306_WHITE);
      else   oled.fillCircle(cx + 8, cy - 2 + by, 2, SSD1306_WHITE);
      break;
    }
    case 5: { // Cute Scenes: Beating heart!
      int16_t s = ((nowMs / 320) % 2 == 0) ? 7 : 5;
      oled.fillCircle(cx - s/2, cy - 2, s/2 + 1, SSD1306_WHITE);
      oled.fillCircle(cx + s/2, cy - 2, s/2 + 1, SSD1306_WHITE);
      oled.fillTriangle(cx - s - 1, cy - 1, cx + s + 1, cy - 1, cx, cy + s + 2, SSD1306_WHITE);
      break;
    }
    case 6: { // Pomodoro: Animated ticking tomato clock!
      oled.drawCircle(cx, cy + 2, 10, SSD1306_WHITE);
      oled.drawLine(cx, cy - 8, cx - 3, cy - 11, SSD1306_WHITE);
      oled.drawLine(cx, cy - 8, cx + 3, cy - 11, SSD1306_WHITE);
      float a = t * 2.5f;
      oled.drawLine(cx, cy + 2, cx + (int16_t)(cosf(a)*6), cy + 2 + (int16_t)(sinf(a)*6), SSD1306_WHITE);
      break;
    }
    case 7: { // Stopwatch: Fast sweeping hand!
      oled.drawCircle(cx, cy + 2, 10, SSD1306_WHITE);
      oled.fillRect(cx - 3, cy - 11, 7, 2, SSD1306_WHITE);
      float a = t * 6.5f;
      oled.drawLine(cx, cy + 2, cx + (int16_t)(cosf(a)*7), cy + 2 + (int16_t)(sinf(a)*7), SSD1306_WHITE);
      break;
    }
    case 8: { // Desk Clock: Classic animated clock face!
      oled.drawCircle(cx, cy, 11, SSD1306_WHITE);
      oled.drawLine(cx, cy, cx, cy - 7, SSD1306_WHITE);
      float a = t * 1.5f;
      oled.drawLine(cx, cy, cx + (int16_t)(cosf(a)*5), cy + (int16_t)(sinf(a)*5), SSD1306_WHITE);
      break;
    }
    case 9: { // Focus Quotes: Sparkling 4-point star!
      int16_t r = 7 + (int16_t)(fabsf(sinf(t * 5.0f)) * 4.0f);
      oled.drawFastHLine(cx - r, cy, r * 2 + 1, SSD1306_WHITE);
      oled.drawFastVLine(cx, cy - r, r * 2 + 1, SSD1306_WHITE);
      oled.fillCircle(cx, cy, 3, SSD1306_WHITE);
      break;
    }
    case 10: { // Fun & Tools: Orbiting magic atoms!
      oled.fillCircle(cx, cy, 3, SSD1306_WHITE);
      oled.drawCircle(cx, cy, 10, SSD1306_WHITE);
      float a = t * 3.8f;
      oled.fillCircle(cx + (int16_t)(cosf(a)*10), cy + (int16_t)(sinf(a)*10), 2, SSD1306_WHITE);
      oled.fillCircle(cx - (int16_t)(cosf(a)*10), cy - (int16_t)(sinf(a)*10), 2, SSD1306_WHITE);
      break;
    }
    case 11: { // Settings: Rotating pixel gear!
      oled.drawCircle(cx, cy, 7, SSD1306_WHITE);
      oled.drawCircle(cx, cy, 3, SSD1306_WHITE);
      float a0 = t * 1.8f;
      for (int i = 0; i < 6; i++) {
        float a = a0 + i * 1.047f;
        oled.fillCircle(cx + (int16_t)(cosf(a)*9), cy + (int16_t)(sinf(a)*9), 2, SSD1306_WHITE);
      }
      break;
    }
    default: { // Back to Pet: Blinking mini eyes!
      EyeEngine::drawMiniEyes(oled, cx, cy, nowMs, false);
      break;
    }
  }
}

void drawAnimatedMainMenu(const TouchEvents& ev, float dt, uint32_t nowMs) {
  // Smooth spring decay to 0 for silky slide-in on every tap!
  menuAnimOffset *= expf(-16.0f * dt);
  if (fabsf(menuAnimOffset) < 0.3f) menuAnimOffset = 0.0f;

  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(1);

  // Header with compact segmented Battery bar + top-right Wi-Fi & BLE icons!
  oled.setCursor(2, 1); oled.print(F("MINI"));
  oled.setCursor(28, 1); oled.printf("%2u/%2u", menuSel + 1, MAIN_MENU_COUNT);
  BatteryMod::BatteryUi::drawMiniBar(oled, 88, 1, battery.telemetry(), nowMs);
  drawTopRightStatusIcons(oled, WiFi.status() == WL_CONNECTED, music.isConnected());
  oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

  int16_t slideY = (int16_t)roundf(menuAnimOffset);

  // Left card: Big Live Animated Icon inside rounded frame!
  oled.drawRoundRect(3, 15, 36, 36, 6, SSD1306_WHITE);
  drawMainMenuIcon(menuSel, 21, 33 + slideY / 2, nowMs);

  // Right card: Big highlighted title + subtitle + peeking prev/next items!
  int8_t prevIdx = (menuSel - 1 + MAIN_MENU_COUNT) % MAIN_MENU_COUNT;
  int8_t nextIdx = (menuSel + 1) % MAIN_MENU_COUNT;

  oled.setCursor(45, 13 + slideY);
  oled.print(MAIN_MENU_ITEMS[prevIdx]);

  // Active selection pill!
  oled.fillRoundRect(42, 24 + slideY, 84, 19, 3, SSD1306_WHITE);
  oled.setTextColor(SSD1306_BLACK);
  oled.setCursor(46, 26 + slideY);
  oled.print(MAIN_MENU_ITEMS[menuSel]);
  oled.setCursor(46, 35 + slideY);
  oled.print(MAIN_MENU_SUBS[menuSel]);

  // Hold-to-open fill bar right inside the active pill!
  if (ev.down && ev.heldMs > 50 && ev.heldMs < TOUCH_SELECT_HOLD_MS) {
    float p = (float)ev.heldMs / (float)TOUCH_SELECT_HOLD_MS;
    oled.drawFastHLine(44, 42 + slideY, (int16_t)(p * 80.0f), SSD1306_BLACK);
  }
  oled.setTextColor(SSD1306_WHITE);

  oled.setCursor(45, 46 + slideY);
  oled.print(MAIN_MENU_ITEMS[nextIdx]);

  // Clean footer
  oled.fillRect(0, 55, 128, 9, SSD1306_BLACK);
  oled.setCursor(2, 56);
  oled.print(F("TAP:Next  HOLD:Open"));
  drawAppExitBar(oled, ev);
  oled.display();
}

// Generic sleek OLED list renderer for Submenus
void drawListMenu(const char* title, uint8_t count, const TouchEvents& ev,
                  const char* (*labelFn)(uint8_t)) {
  if (menuSel < menuTop) menuTop = menuSel;
  if (menuSel >= menuTop + 4) menuTop = menuSel - 3;

  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setTextColor(SSD1306_WHITE);
  oled.setCursor(2, 1); oled.print(title);
  oled.setCursor(92, 1); oled.printf("%2u/%2u", menuSel + 1, count);
  oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

  for (uint8_t row = 0; row < 4; row++) {
    uint8_t idx = menuTop + row;
    if (idx >= count) break;
    int16_t y = 13 + row * 11;
    const char* lbl = labelFn(idx);
    if (idx == menuSel) {
      oled.fillRoundRect(1, y - 1, 121, 10, 2, SSD1306_WHITE);
      oled.setTextColor(SSD1306_BLACK);
      oled.setCursor(5, y); oled.print("> "); oled.print(lbl);
      if (ev.down && ev.heldMs > 60 && ev.heldMs < TOUCH_SELECT_HOLD_MS) {
        float p = (float)ev.heldMs / (float)TOUCH_SELECT_HOLD_MS;
        oled.drawFastHLine(3, y + 8, (int16_t)(p * 117.0f), SSD1306_BLACK);
      }
      oled.setTextColor(SSD1306_WHITE);
    } else {
      oled.setCursor(7, y); oled.print(lbl);
    }
  }

  if (count > 4) {
    int16_t trackH = 42;
    int16_t thumbH = max<int16_t>(7, (trackH * 4) / count);
    int16_t thumbY = 12 + ((trackH - thumbH) * menuSel) / (count - 1);
    oled.drawFastVLine(125, 12, trackH, SSD1306_WHITE);
    oled.fillRect(124, thumbY, 3, thumbH, SSD1306_WHITE);
  }

  oled.setCursor(2, 56); oled.print(F("TAP:Next  HOLD:Open"));
  drawAppExitBar(oled, ev);
  oled.display();
}

const char* gamesMenuLabel(uint8_t idx)  { return (idx < GAME_COUNT) ? gameTitle((GameId)idx) : "< Back"; }
const char* scenesMenuLabel(uint8_t idx) { return (idx < SCENE_COUNT - 1) ? sceneName((ActivityScene)(idx + 1)) : "< Back"; }
const char* toolsMenuLabel(uint8_t idx)  { return (idx < TOOL_COUNT) ? toolTitle((ToolId)idx) : "< Back"; }

const char* settingsMenuLabel(uint8_t idx) {
  switch (idx) {
    case 0: return sound.isMuted() ? "Sound: OFF" : "Sound: ON";
    case 1: return settingAutoMood ? "AutoMood: ON" : "AutoMood: OFF";
    case 2: return settingDimMode  ? "Dim Screen: ON" : "Dim Screen: OFF";
    case 3: return "Reset High Scores";
    default: return "< Back";
  }
}

void scanI2CAndInitOLED() {
  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
  Wire.setClock(400000);
  uint8_t foundAddr = OLED_ADDR_PRIMARY;
  for (uint8_t addr : {OLED_ADDR_PRIMARY, OLED_ADDR_SECONDARY}) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) { foundAddr = addr; break; }
  }
  if (!oled.begin(SSD1306_SWITCHCAPVCC, foundAddr)) Serial.println(F("[ERR] SSD1306 init failed!"));
  else { applyContrast(); oled.clearDisplay(); oled.display(); }
}

// ============================================================================
// Serial CLI
// ============================================================================
void printStatus() {
  WifiMod::WifiStatusInfo wi = wifiMgr.getInfo();
  Serial.println(F("=== SYSTEM STATUS v0.7 ==="));
  Serial.printf("  Heap  : free=%lu maxBlk=%lu\n",
                (unsigned long)ESP.getFreeHeap(), (unsigned long)ESP.getMaxAllocHeap());
  Serial.printf("  WiFi  : %s SSID='%s' IP=%s RSSI=%d dBm (bars=%u, lastErr=%u)\n",
                WifiMod::stateName(wi.state), wi.activeSsid, wi.ipStr,
                wi.rssi, wi.signalBars, wi.lastDisconnectReason);
  Serial.print(F("  Saved : "));
  for (uint8_t i = 0; i < wifiMgr.savedCount(); i++) {
    Serial.printf("[%u]%s ", i + 1, wifiMgr.savedSlot(i)->ssid);
  }
  Serial.println();
  Serial.printf("  WebUI : http://%s/ (or http://miniagent.local/) | /wifi\n", wi.ipStr);
  Serial.printf("  Place : %s\n", deskClock.getPlace().c_str());
  struct tm ti;
  if (getLocalTime(&ti, 10)) {
    char buf[32]; strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &ti);
    Serial.printf("  Time  : %s\n", buf);
  }
  Serial.printf("  BLE   : %s ('%s')\n", music.isConnected() ? "CONNECTED" : "ADVERTISING", BLE_DEVICE_NAME);
  const BatteryMod::BatteryTelemetry& bt = battery.telemetry();
  Serial.printf("  Batt  : %s %.2fV (raw=%.2fV, bars=%u/10, %s)\n",
                BatteryMod::stateName(bt.state), bt.filteredVolts, bt.rawVolts, bt.segments,
                bt.mockActive ? "MOCK" : (bt.sensorValid ? "LIVE" : "USB-FALLBACK"));
  Serial.printf("  Lyrics: '%s' (cues=%u, active=%s, style=%s) | State=%d\n",
                lyrics.metadata().title, lyrics.cueCount(),
                lyrics.shouldActivate() ? "YES" : "NO",
                lyrics.transitionStyleName(), (int)appState);
}

void applyMainShowcaseItem(uint8_t idx, uint32_t nowMs) {
  const MainShowcaseItem& it = MAIN_SHOWCASE[idx % MAIN_SHOWCASE_LEN];
  activeMainAnim = it.kind;
  nextAutoMoodMs = nowMs + it.durationMs;

  if (it.kind == ANIM_EMOTION) {
    eyes.setScene(SCENE_NONE);
    setRobotEmotion((Emotion)it.param, true);
    Serial.printf("[SHOWCASE] %u/%u Emotion: %s\n", idx + 1, MAIN_SHOWCASE_LEN, emotionName((Emotion)it.param));
  } else {
    eyes.setScene((ActivityScene)it.param);
    Serial.printf("[SHOWCASE] %u/%u Scene: %s\n", idx + 1, MAIN_SHOWCASE_LEN, sceneName((ActivityScene)it.param));
  }
}

void processSerialLine(const String& cmd) {
  if (cmd == "next" || cmd == "n") {
    if (appState != STATE_PET) enterState(STATE_PET);
    showcaseIdx = (showcaseIdx + 1) % MAIN_SHOWCASE_LEN;
    applyMainShowcaseItem(showcaseIdx, millis());
    return;
  }
  if (cmd.startsWith("batt")) {
    String arg = (cmd.length() > 5) ? cmd.substring(5) : "";
    arg.trim(); arg.toLowerCase();
    if      (arg == "normal") battery.setMockState(BatteryMod::BATT_NORMAL);
    else if (arg == "low")    battery.setMockState(BatteryMod::BATT_LOW_WARNING);
    else if (arg == "crit")   battery.setMockState(BatteryMod::BATT_CRITICAL_SHUTDOWN);
    else if (arg == "charge") battery.setMockState(BatteryMod::BATT_CHARGING);
    else if (arg == "full")   battery.setMockState(BatteryMod::BATT_FULL);
    else if (arg == "live")   battery.clearMock();
    else                      enterState(STATE_BATTERY);
    return;
  }
  if (cmd.startsWith("lyric ")) {
    lyrics.pushLiveLine("Live", cmd.substring(6).c_str());
    if (lyrics.shouldActivate()) enterState(STATE_LYRICS);
    return;
  }
  if (cmd.startsWith("sample ")) {
    uint8_t idx = (uint8_t)cmd.substring(7).toInt();
    if (lyrics.loadSampleTrack(idx)) enterState(STATE_LYRICS);
    else                             enterState(STATE_PET);
    return;
  }
  if (cmd.length() == 1) {
    switch (cmd[0]) {
      case 'p': case 'P': printStatus(); break;
      case 'w': case 'W': wifiMgr.startPriorityScanAndConnect(); break;
      case 'a': case 'A': if (wifiMgr.isPortalOpen()) wifiMgr.stopPortal(); else wifiMgr.startPortal(); break;
      case 't': case 'T': touch.injectTap(); break;
      case 's': case 'S': touch.injectSelectHold(); break;
      case 'x': case 'X': touch.injectExitHold(); break;
      case 'y': if (lyrics.shouldActivate()) enterState(STATE_LYRICS); break;
      case 'b': enterState(STATE_BATTERY); break;
      case 'm': enterState(STATE_MUSIC); break;
      case 'c': enterState(STATE_CLOCK); break;
      case 'q': sound.setMuted(!sound.isMuted()); prefs.putBool("muted", sound.isMuted()); break;
      default: break;
    }
  }
}

void handleSerial() {
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\r' || c == '\n') {
      serialLine.trim();
      if (serialLine.length() > 0) processSerialLine(serialLine);
      serialLine = "";
    } else if (serialLine.length() < 96) {
      serialLine += c;
    }
  }
}

// ============================================================================
// Pet Mode (4-tap Music shortcut REMOVED -> restores classic playful reactions!)
// ============================================================================
void updatePetMode(const TouchEvents& ev, float dt, uint32_t nowMs) {
  if (ev.exitHold) {
    wasCuddling = false;
    sound.play(SFX_MENU_OPEN);
    enterState(STATE_MAIN_MENU, 0);
    return;
  }

  if (ev.cuddleHold) {
    activeMainAnim = ANIM_EMOTION;
    eyes.setScene(SCENE_NONE);
    wasCuddling = true;
    petCuddles++;
    petLove = min<uint8_t>(100, petLove + 5);
    prefs.putUInt("cuddles", petCuddles);
    setRobotEmotion(EMO_LOVE, true, 0);
    nextAutoMoodMs = nowMs + 10000;
  }

  if (ev.released && wasCuddling) {
    wasCuddling = false;
    activeMainAnim = ANIM_EMOTION;
    eyes.setScene(SCENE_NONE);
    setRobotEmotion(EMO_HAPPY, false, 2400);
    nextAutoMoodMs = nowMs + 9000;
  }

  if (ev.tap) {
    activeMainAnim = ANIM_EMOTION;
    eyes.setScene(SCENE_NONE);
    if (ev.rapidTapCount >= 5) {
      setRobotEmotion(EMO_ANGRY, true, 3000);
      touch.resetRapidTaps();
    } else if (ev.rapidTapCount >= 3) {
      setRobotEmotion(EMO_ANNOYED, true, 2400);
    } else if (ev.rapidTapCount == 2) {
      setRobotEmotion(EMO_WINK, true, 1800);
    } else {
      petLove = min<uint8_t>(100, petLove + 1);
      if (eyes.getEmotion() == EMO_SLEEPY) setRobotEmotion(EMO_SURPRISED, true, 1500);
      else                                 setRobotEmotion(EMO_HAPPY, true, 2600);
    }
    nextAutoMoodMs = nowMs + 9000;
  }

  if (moodReturnMs != 0 && nowMs >= moodReturnMs && !ev.down) {
    moodReturnMs = 0;
    activeMainAnim = ANIM_EMOTION;
    eyes.setScene(SCENE_NONE);
    setRobotEmotion(EMO_NORMAL, false);
  }

  if (settingAutoMood && !ev.down && moodReturnMs == 0 && nowMs >= nextAutoMoodMs) {
    showcaseIdx = (showcaseIdx + 1) % MAIN_SHOWCASE_LEN;
    applyMainShowcaseItem(showcaseIdx, nowMs);
  }

  float menuProg = (ev.down && ev.heldMs > 850)
    ? constrain((float)(ev.heldMs - 850) / (float)(TOUCH_EXIT_HOLD_MS - 850), 0.0f, 1.0f)
    : 0.0f;

  // Render ONLY Home Screen Emotions & Cute Scenes on the Main Screen (zero heap!)
  eyes.update(dt, nowMs);
  eyes.draw(oled, nowMs, menuProg, false);

  // Keep compact Battery mini-bar & top-right Wi-Fi + BLE icons anchored cleanly!
  BatteryMod::BatteryUi::drawMiniBar(oled, 1, 1, battery.telemetry(), nowMs);
  drawTopRightStatusIcons(oled, WiFi.status() == WL_CONNECTED, music.isConnected());
  BatteryMod::BatteryUi::drawLowOverlayIfNeeded(oled, battery.telemetry(), nowMs);
  oled.display();
}

// ============================================================================
// Setup & Main 60 FPS Loop
// ============================================================================
void setup() {
  Serial.begin(115200);
  delay(250);

  prefs.begin("mini_agent", false);
  settingAutoMood = prefs.getBool("automood", true);
  settingDimMode  = prefs.getBool("dim", false);
  petCuddles      = prefs.getUInt("cuddles", 0);

  touch.begin();
  sound.begin();
  sound.setMuted(prefs.getBool("muted", false));

  scanI2CAndInitOLED();
  eyes.begin();
  Serial.printf("[HEAP] Post-OLED   : free=%lu maxBlk=%lu\n", (unsigned long)ESP.getFreeHeap(), (unsigned long)ESP.getMaxAllocHeap());

  games.begin(&prefs, &sound);
  pomodoro.begin(&sound);
  stopwatch.begin(&sound);
  quotes.begin(&sound);
  tools.begin(&sound);

  // Initialize BLE first, then Wi-Fi + LwIP, then WebUI so heap packs cleanly!
  music.begin(&sound);
  Serial.printf("[HEAP] Post-BLE    : free=%lu maxBlk=%lu\n", (unsigned long)ESP.getFreeHeap(), (unsigned long)ESP.getMaxAllocHeap());

  Lyrics::LyricsConfig lcfg;
  lcfg.transitionDurationMs = 500;
  lcfg.syncOffsetMs         = 0;
  lcfg.transitionStyle      = Lyrics::TRANS_MORPH;
  lcfg.maxWordsPerChunk     = 4;
  lyrics.begin(lcfg);

  wifiMgr.begin(DEFAULT_UTC_OFFSET_SEC);
  wifiUI.begin(&wifiMgr, &sound);
  deskClock.begin(&prefs, &sound, &wifiMgr);
  Serial.printf("[HEAP] Post-WiFi   : free=%lu maxBlk=%lu\n", (unsigned long)ESP.getFreeHeap(), (unsigned long)ESP.getMaxAllocHeap());

  BatteryMod::BatteryConfig bcfg;
  bcfg.adcPin            = PIN_BATT_ADC;
  bcfg.chrgPin           = PIN_BATT_CHRG;
  bcfg.stdbyPin          = PIN_BATT_STDBY;
  bcfg.dividerRatio      = BATT_DIVIDER_RATIO;
  bcfg.calibrationFactor = BATT_CAL_FACTOR;
  battery.begin(bcfg);
  battery.setStateCallback(onBatteryStateChange);
  batteryUI.begin(&battery, &sound);

  WebCompanion::Hooks webHooks;
  webHooks.onMode        = onWebMode;
  webHooks.onEmo         = onWebEmo;
  webHooks.onScene       = onWebScene;
  webHooks.onTool        = onWebTool;
  webHooks.onShowcase    = onWebShowcase;
  webHooks.isBleOnline   = isWebBleConnected;
  webHooks.getActiveAnim = getWebActiveAnimName;
  webHooks.isAutoCycle   = isWebAutoCycle;
  webUI.begin(&lyrics, &wifiMgr, &battery, webHooks);
  Serial.printf("[HEAP] Post-WebUI  : free=%lu maxBlk=%lu\n", (unsigned long)ESP.getFreeHeap(), (unsigned long)ESP.getMaxAllocHeap());

  eyes.draw(oled, millis(), 0.0f, true);
  sound.play(SFX_BOOT);

  nextAutoMoodMs = millis() + 5500;
  lastFrameUs    = micros();

  Serial.println(F("\n========================================"));
  Serial.println(F("  My_mini_agent v0.6 - Ready! (60 FPS)"));
  Serial.println(F("  Modular wifi/ + lyrics/ + BLE Remote"));
  Serial.println(F("========================================"));
}

void loop() {
  uint32_t nowMs = millis();
  uint32_t nowUs = micros();

  sound.update(nowMs);
  handleSerial();
  battery.update(nowMs);
  if (!battery.shouldShutdownHeavyTasks()) {
    wifiMgr.update(nowMs);
    webUI.update();
  }

  uint32_t dtUs = nowUs - lastFrameUs;
  if (dtUs < FRAME_INTERVAL_US) return;
  lastFrameUs = nowUs;
  float dtSec = min(dtUs * 1e-6f, 0.08f);

  TouchEvents ev = touch.update(nowMs);

  switch (appState) {
    case STATE_PET:
      updatePetMode(ev, dtSec, nowMs);
      break;

    case STATE_MAIN_MENU:
      if (ev.exitHold) { sound.play(SFX_MENU_BACK); enterState(STATE_PET); break; }
      if (ev.tap) {
        menuSel = (menuSel + 1) % MAIN_MENU_COUNT;
        menuAnimOffset = 12.0f;
        sound.play(SFX_MENU_TICK);
      }
      if (ev.selectHold) {
        sound.play(SFX_MENU_SELECT);
        switch (menuSel) {
          case 0: enterState(STATE_LYRICS); break;
          case 1: enterState(STATE_MUSIC); break;
          case 2: enterState(STATE_WIFI); break;
          case 3: enterState(STATE_BATTERY); break;
          case 4: enterState(STATE_GAMES_MENU); break;
          case 5: enterState(STATE_SCENES_MENU); break;
          case 6: enterState(STATE_POMODORO); break;
          case 7: enterState(STATE_STOPWATCH); break;
          case 8: enterState(STATE_CLOCK); break;
          case 9: enterState(STATE_QUOTES); break;
          case 10: enterState(STATE_TOOLS_MENU); break;
          case 11: enterState(STATE_SETTINGS_MENU); break;
          default: enterState(STATE_PET); break;
        }
        break;
      }
      drawAnimatedMainMenu(ev, dtSec, nowMs);
      break;

    case STATE_WIFI:
      if (wifiUI.updateAndDraw(oled, ev, nowMs)) enterState(STATE_MAIN_MENU, 2);
      break;

    case STATE_BATTERY:
      if (batteryUI.updateAndDraw(oled, ev, nowMs)) enterState(STATE_MAIN_MENU, 3);
      break;

    case STATE_LYRICS:
      if (ev.exitHold) { sound.play(SFX_MENU_BACK); enterState(STATE_MAIN_MENU, 0); break; }
      if (ev.tripleTap) {
        lyrics.cycleTransitionStyle();
        sound.play(SFX_SCORE);
      } else if (ev.tap) {
        lyrics.nextCue(nowMs);
        sound.play(SFX_MENU_TICK);
      }
      if (ev.selectHold) {
        // Cycle built-in sample playlist: Arabic -> English -> Instrumental (Conditional fallback!)
        bool hasLrc = lyrics.nextSampleTrack();
        if (!hasLrc) {
          sound.play(SFX_MENU_BACK);
          enterState(STATE_PET); // Instrumental track -> Conditional Activation returns to Pet Mode!
          break;
        }
        sound.play(SFX_MENU_SELECT);
      }
      // Conditional Activation guard: if track no longer has lyrics, return to standard mode!
      if (!lyrics.shouldActivate()) { enterState(STATE_PET); break; }
      lyrics.update(dtSec, nowMs);
      lyrics.render(oled, nowMs, false);
      drawTopRightStatusIcons(oled, WiFi.status() == WL_CONNECTED, music.isConnected());
      BatteryMod::BatteryUi::drawLowOverlayIfNeeded(oled, battery.telemetry(), nowMs);
      drawAppExitBar(oled, ev);
      oled.display();
      break;

    case STATE_MUSIC:
      if (music.updateAndDraw(oled, ev, nowMs)) enterState(STATE_MAIN_MENU, 1);
      break;

    case STATE_GAMES_MENU: {
      const uint8_t cnt = GAME_COUNT + 1;
      if (ev.exitHold) { sound.play(SFX_MENU_BACK); enterState(STATE_MAIN_MENU, 4); break; }
      if (ev.tap)      { menuSel = (menuSel + 1) % cnt; sound.play(SFX_MENU_TICK); }
      if (ev.selectHold) {
        if (menuSel < GAME_COUNT) {
          sound.play(SFX_MENU_SELECT);
          petFun = min<uint8_t>(100, petFun + 8);
          games.start((GameId)menuSel);
          enterState(STATE_GAME_PLAY);
        } else {
          sound.play(SFX_MENU_BACK);
          enterState(STATE_MAIN_MENU, 4);
        }
        break;
      }
      drawListMenu("GAMES ARCADE", cnt, ev, gamesMenuLabel);
      break;
    }

    case STATE_GAME_PLAY:
      if (games.updateAndDraw(oled, ev, dtSec, nowMs)) enterState(STATE_GAMES_MENU, 0);
      break;

    case STATE_SCENES_MENU: {
      const uint8_t cnt = SCENE_COUNT; // 18 scenes + "< Back"
      if (ev.exitHold) { sound.play(SFX_MENU_BACK); enterState(STATE_MAIN_MENU, 5); break; }
      if (ev.tap)      { menuSel = (menuSel + 1) % cnt; sound.play(SFX_MENU_TICK); }
      if (ev.selectHold) {
        if (menuSel < SCENE_COUNT - 1) {
          sound.play(SFX_MENU_SELECT);
          eyes.setScene((ActivityScene)(menuSel + 1));
          enterState(STATE_SCENE_PLAY);
        } else {
          sound.play(SFX_MENU_BACK);
          enterState(STATE_MAIN_MENU, 5);
        }
        break;
      }
      drawListMenu("CUTE SCENES", cnt, ev, scenesMenuLabel);
      break;
    }

    case STATE_SCENE_PLAY: {
      if (ev.exitHold) { sound.play(SFX_MENU_BACK); enterState(STATE_SCENES_MENU, 0); break; }
      if (ev.tap) {
        uint8_t nextS = ((uint8_t)eyes.getScene() % (SCENE_COUNT - 1)) + 1;
        eyes.setScene((ActivityScene)nextS);
        sound.play(SFX_MENU_TICK);
      }
      float prog = (ev.down && ev.heldMs > 520)
        ? constrain((float)(ev.heldMs - 520) / (float)(TOUCH_EXIT_HOLD_MS - 520), 0.0f, 1.0f)
        : 0.0f;
      eyes.update(dtSec, nowMs);
      eyes.draw(oled, nowMs, prog, false);
      drawTopRightStatusIcons(oled, WiFi.status() == WL_CONNECTED, music.isConnected());
      BatteryMod::BatteryUi::drawLowOverlayIfNeeded(oled, battery.telemetry(), nowMs);
      oled.display();
      break;
    }

    case STATE_TOOLS_MENU: {
      const uint8_t cnt = TOOL_COUNT + 1;
      if (ev.exitHold) { sound.play(SFX_MENU_BACK); enterState(STATE_MAIN_MENU, 10); break; }
      if (ev.tap)      { menuSel = (menuSel + 1) % cnt; sound.play(SFX_MENU_TICK); }
      if (ev.selectHold) {
        if (menuSel < TOOL_COUNT) {
          sound.play(SFX_MENU_SELECT);
          tools.setPetStats(petLove, petFun, petCuddles);
          tools.start((ToolId)menuSel);
          enterState(STATE_TOOL_PLAY);
        } else {
          sound.play(SFX_MENU_BACK);
          enterState(STATE_MAIN_MENU, 10);
        }
        break;
      }
      drawListMenu("FUN & TOOLS", cnt, ev, toolsMenuLabel);
      break;
    }

    case STATE_TOOL_PLAY:
      if (tools.updateAndDraw(oled, ev, nowMs)) enterState(STATE_TOOLS_MENU, 0);
      break;

    case STATE_SETTINGS_MENU: {
      const uint8_t cnt = 5;
      if (ev.exitHold) { sound.play(SFX_MENU_BACK); enterState(STATE_MAIN_MENU, 11); break; }
      if (ev.tap)      { menuSel = (menuSel + 1) % cnt; sound.play(SFX_MENU_TICK); }
      if (ev.selectHold) {
        if (menuSel == 0) {
          sound.setMuted(!sound.isMuted());
          prefs.putBool("muted", sound.isMuted());
          sound.play(SFX_MENU_SELECT);
        } else if (menuSel == 1) {
          settingAutoMood = !settingAutoMood;
          prefs.putBool("automood", settingAutoMood);
          sound.play(SFX_MENU_SELECT);
        } else if (menuSel == 2) {
          settingDimMode = !settingDimMode;
          prefs.putBool("dim", settingDimMode);
          applyContrast();
          sound.play(SFX_MENU_SELECT);
        } else if (menuSel == 3) {
          games.resetHighScores();
          sound.play(SFX_WIN);
        } else {
          sound.play(SFX_MENU_BACK);
          enterState(STATE_MAIN_MENU, 11);
          break;
        }
      }
      drawListMenu("SETTINGS", cnt, ev, settingsMenuLabel);
      break;
    }

    case STATE_POMODORO:
      if (pomodoro.updateAndDraw(oled, ev, nowMs)) enterState(STATE_MAIN_MENU, 6);
      break;

    case STATE_STOPWATCH:
      if (stopwatch.updateAndDraw(oled, ev, nowMs)) enterState(STATE_MAIN_MENU, 7);
      break;

    case STATE_CLOCK:
      if (deskClock.updateAndDraw(oled, ev, nowMs)) enterState(STATE_MAIN_MENU, 8);
      break;

    case STATE_QUOTES:
      if (quotes.updateAndDraw(oled, ev, nowMs)) enterState(STATE_MAIN_MENU, 9);
      break;
  }
}
