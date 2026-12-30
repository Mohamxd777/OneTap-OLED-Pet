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
#include <LittleFS.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>

#include "config.h"
#include "input.h"
#include "sound.h"
#include "eyes.h"
#include "games.h"
#include "games_2p.h"
#include "apps.h"
#include "music.h"
#include "lyrics/LyricsModule.h"
#include "wifi/WifiModule.h"
#include "battery/Battery.h"
#include "evolution/Evolution.h"
#include "personality/Personality.h"
#include "progression/Progression.h"
#include "animals/Animals.h"
#include "customization/Customization.h"
#include "boss/Boss.h"
#include "world/World.h"
#include "arcade/Arcade.h"
#include "legacy/LegacyModule.h"
#include "ghost/Ghost.h"
#include "backup/Backup.h"
#include "life/Life.h"
#include "diagnostics/Diagnostics.h"
#include "smartdesk/SmartDesk.h"
#include "timeline/TimelineModule.h"
#include "dimensions/DimensionModule.h"
#include "contracts/Contracts.h"
#include "constellation/ConstellationModule.h"
#include "highlights/Highlights.h"
#include "recovery/Recovery.h"
#include "studio/Studio.h"
#include "progression_reset.h"
#include "web_companion.h"

Adafruit_SSD1306           oled(OLED_WIDTH, OLED_HEIGHT, &Wire, -1, 600000UL, 400000UL);
Preferences                prefs;
TouchManager               touch;
ButtonManager              navBtn;
SoundEngine                sound;
EyeEngine                  eyes;
GameSuite                  games;
TwoPlayerSuite             games2P;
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
EvolutionMod::EvolutionModule     evolution;
EvolutionMod::EvolutionUI         evolutionUI;
PersonalityMod::PersonalityModule personality;
PersonalityMod::PersonalityUI     personalityUI;
ProgressionMod::ProgressionModule progression;
ProgressionMod::ProgressionUI     progressionUI;
AnimalMod::AnimalShow             animals;
CustomMod::CustomizationModule    custom;
CustomMod::CustomizationUI        customUI;
BossMod::BossModule               boss;
WorldMod::WorldModule             world;
ArcadeMod::ArcadeModule           arcade;
ArcadeMod::SecretRoomModule       secretRoom;
LegacyMod::LegacyModule           legacy;
GhostMod::GhostModule             ghost;
BackupMod::BackupModule           backup;
BackupMod::BackupUI               backupUI;
LifeMod::LifeModule               life;
DiagMod::DiagnosticsModule        diag;
DiagMod::DiagnosticsUI            diagUI;
SmartDeskMod::SmartDeskModule     smartDesk;
SmartDeskMod::SmartDeskUI         smartDeskUI;
TimelineMod::TimelineModule       timeline;
DimensionMod::DimensionModule     dimensions;
ContractMod::ContractModule       contracts;
ContractMod::ContractUI           contractUI;
ConstellationMod::ConstellationModule constellation;
HighlightMod::HighlightModule     highlights;
RecoveryMod::RecoveryModule       recovery;
StudioMod::PixelWorkshopModule    pixelShop;
StudioMod::MusicStudioModule      musicStudio;
StudioMod::MailboxCalendarModule  mailCal;
StudioMod::KnowledgePairingModule knowPair;
StudioMod::DeskSequenceModule     deskSeq;
WebCompanion               webUI;

bool     oledInitOk   = false;
uint8_t  oledI2cAddr  = OLED_ADDR_PRIMARY;
bool     nvsInitOk    = false;
bool     studioFsOk   = false;

enum AppState : uint8_t {
  STATE_PET = 0,
  STATE_MAIN_MENU,
  STATE_LYRICS,
  STATE_MUSIC,
  STATE_WIFI,
  STATE_BATTERY,
  STATE_EVOLUTION,
  STATE_PERSONALITY,
  STATE_ACHIEVEMENTS,
  STATE_MISSIONS,
  STATE_ANIMALS,
  STATE_CUSTOMIZE,
  STATE_BOSS,
  STATE_WORLD,
  STATE_CHAMPIONSHIP,
  STATE_SECRET_ROOM,
  STATE_GAMES_MODE,
  STATE_GAMES_MENU,
  STATE_GAME_PLAY,
  STATE_GAMES_2P_MENU,
  STATE_GAME_2P_PLAY,
  STATE_RECORDS,
  STATE_SCENES_MENU,
  STATE_SCENE_PLAY,
  STATE_TOOLS_MENU,
  STATE_TOOL_PLAY,
  STATE_SETTINGS_MENU,
  STATE_POMODORO,
  STATE_STOPWATCH,
  STATE_QUOTES,
  STATE_CLOCK,
  STATE_BACKUP_CONFIRM,
  STATE_PROGRESSION_RESET_CONFIRM,
  STATE_DIAGNOSTICS,
  STATE_SMART_DESK,
  STATE_CONTRACTS
};

ProgressionResetMod::ResetConfirmation progResetConfirm;
uint32_t                               progResetHoldStartMs = 0;
bool                                   progResetWaitRelease = false;

AppState appState = STATE_PET;
int8_t   menuSel  = 0;
int8_t   menuTop  = 0;
float    menuAnimOffset = 0.0f; // smooth 60 FPS spring slide animation for Main Menu!

bool     settingAutoMood = true;
bool     settingDimMode  = false;
bool     settingLocked   = false;
bool     quickSleepMode  = false;
uint16_t activeTempoBpm  = 118;
uint8_t  petLove         = 80;
uint8_t  petFun          = 65;
uint32_t petCuddles      = 0;

uint32_t nextAutoMoodMs      = 0;
uint8_t  showcaseIdx         = 0;
uint32_t moodReturnMs        = 0;
bool     wasCuddling         = false;
uint32_t lastPhysicalInputMs = 0; // Device-First physical input priority timestamp
bool     physicalHeldNow     = false;
uint8_t  recordsPage         = 0;

// Main-Screen Living Showcase: ONLY Home Screen Emotions (14) + Cute Scenes (18) = 32 total!
// (Fun & Tools, Lyrics DJ, and Battery Deck stay inside their own sections.)
enum MainAnimKind : uint8_t {
  ANIM_EMOTION = 0,
  ANIM_SCENE,
  ANIM_ANIMAL
};
uint8_t idleTickCounter = 0;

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
  {ANIM_SCENE,   SCENE_DJ_PARTY,      4800},
  {ANIM_SCENE,   SCENE_VINYL_SPIN,    4600},
  {ANIM_EMOTION, EMO_ANGRY,           3200},
  {ANIM_SCENE,   SCENE_EQ_WAVE,       4600},
  {ANIM_SCENE,   SCENE_LASER_PULSE,    4600},
  {ANIM_SCENE,   SCENE_CASSETTE_SPIN,  4600},
  {ANIM_SCENE,   SCENE_RETRO_SCOPE,    4600},
  {ANIM_SCENE,   SCENE_DANCING_ROBOT,  4600},
  {ANIM_SCENE,   SCENE_NEON_CITY,      4600},
  {ANIM_SCENE,   SCENE_OCEAN_WAVE,     4600},
  {ANIM_SCENE,   SCENE_SHOOTING_STARS, 4600},
  {ANIM_SCENE,   SCENE_RETRO_GAME,     4600},
  {ANIM_SCENE,   SCENE_NIGHT_SLEEP,    4800},
  {ANIM_EMOTION, EMO_SLEEPY,        3600},
  {ANIM_SCENE,   SCENE_MUSIC,       4500},
  {ANIM_EMOTION, EMO_DIZZY,         3400}
};
constexpr uint8_t MAIN_SHOWCASE_LEN = sizeof(MAIN_SHOWCASE) / sizeof(MainShowcaseItem);

MainAnimKind activeMainAnim = ANIM_EMOTION;

// Main Menu (Lyrics + Music + Wi-Fi + Battery + Evo + Pers + Ach + Missions + Animals + Customize + Games + Scenes + Timers + Tools)
static const char* const MAIN_MENU_ITEMS[] = {
  "Lyrics",
  "Music Control",
  "Wi-Fi Manager",
  "Battery Deck",
  "Evolution",
  "Personality",
  "Achievements",
  "Daily Missions",
  "Winter & Animals",
  "Customize",
  "Games 1P/2P",
  "Cute Scenes",
  "Pomodoro",
  "Stopwatch",
  "Desk Clock",
  "Focus Quotes",
  "Fun & Tools",
  "Settings",
  "Boss Battles",
  "Living World",
  "Back to Pet"
};
constexpr uint8_t MAIN_MENU_COUNT = sizeof(MAIN_MENU_ITEMS) / sizeof(MAIN_MENU_ITEMS[0]);

static const char* const MAIN_MENU_SUBS[] = {
  "DJ Morph 8 Songs",
  "BLE Phone Remote",
  "Scan & AP Portal",
  "EQ Power & Charge",
  "Stage, Lvl & XP",
  "4 AI Modes + Mem",
  "14 Milestone Badges",
  "3 Daily XP Quests",
  "Penguin Snow + 7!",
  "Theme, Scarf & Eyes",
  "11 Solo + 8 Versus",
  "28 Animations!",
  "25m Deep Focus",
  "Timer & Laps",
  "Cairo Live NTP",
  "101 Daily Quotes",
  "9 Visual & Tools",
  "Sound & Display",
  "3 Epic Boss Fights",
  "5 Areas & Secrets",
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

// Non-blocking check for late-night hours (22:00..05:59) via synced NTP clock
bool isLateNightHour() {
  struct tm ti;
  if (!getLocalTime(&ti, 0)) return false;
  return (ti.tm_hour >= 22 || ti.tm_hour < 6);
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
    wasCuddling    = false;
    PersonalityMod::PersonalityReaction pr;
    if (personality.consumeHomeReaction(pr)) {
      eyes.setEmotion(pr.emotion);
      moodReturnMs = (pr.holdMs > 0) ? (millis() + custom.scaleReactionHoldMs(pr.holdMs)) : 0;
    } else {
      pr = personality.react(PersonalityMod::PCTX_RETURN_HOME, millis(), isLateNightHour());
      // Honor user's Alternate Form & Identity Studio preferred expression & greeting style cleanly!
      Emotion baseHome = (custom.preferredExpression() != CustomMod::EXPR_CURIOUS)
                           ? (Emotion)custom.preferredEmotionRaw()
                           : pr.emotion;
      Emotion homeEmo = (Emotion)custom.resolveFormHomeEmotion((uint8_t)baseHome, true);
      eyes.setEmotion(homeEmo);
      moodReturnMs = (pr.holdMs > 0) ? (millis() + custom.scaleReactionHoldMs(pr.holdMs)) : 0;
      if (custom.greetingStyle() != CustomMod::GREET_WARM) {
        personality.setCaption(custom.activeGreetingText(), millis(), 2600UL);
      } else if (custom.activeFormCaption()) {
        personality.setCaption(custom.activeFormCaption(), millis(), 2400UL);
      } else if (constellation.activeBuildCaption()) {
        personality.setCaption(constellation.activeBuildCaption(), millis(), 2200UL);
      }
    }
    nextAutoMoodMs = millis() + custom.scaleFormIdleDurationMs(personality.scaleIdleDurationMs(5000));
  } else if (s == STATE_MUSIC) {
    music.enter();
    progression.onFeatureUsed(ProgressionMod::FEAT_MUSIC, millis());
  } else if (s == STATE_WIFI) {
    wifiUI.enter();
    progression.onFeatureUsed(ProgressionMod::FEAT_WIFI, millis());
  } else if (s == STATE_BATTERY) {
    progression.onFeatureUsed(ProgressionMod::FEAT_BATTERY, millis());
  } else if (s == STATE_EVOLUTION) {
    progression.onFeatureUsed(ProgressionMod::FEAT_EVOLUTION, millis());
  } else if (s == STATE_PERSONALITY) {
    personalityUI.enter();
    progression.onFeatureUsed(ProgressionMod::FEAT_PERSONALITY, millis());
  } else if (s == STATE_ACHIEVEMENTS) {
    progressionUI.enterAchievements();
  } else if (s == STATE_MISSIONS) {
    progressionUI.enterMissions();
  } else if (s == STATE_ANIMALS) {
    if (animals.activeScene() == AnimalMod::ANIMAL_PENGUIN_WINTER) {
      progression.onWinterSceneDiscovered(millis());
    }
  } else if (s == STATE_CUSTOMIZE) {
    customUI.enter();
  } else if (s == STATE_SCENES_MENU || s == STATE_SCENE_PLAY) {
    progression.onFeatureUsed(ProgressionMod::FEAT_SCENES, millis());
  } else if (s == STATE_POMODORO) {
    progression.onFeatureUsed(ProgressionMod::FEAT_POMODORO, millis());
  } else if (s == STATE_STOPWATCH) {
    progression.onFeatureUsed(ProgressionMod::FEAT_STOPWATCH, millis());
  } else if (s == STATE_CLOCK) {
    progression.onFeatureUsed(ProgressionMod::FEAT_CLOCK, millis());
  } else if (s == STATE_QUOTES) {
    progression.onFeatureUsed(ProgressionMod::FEAT_QUOTES, millis());
  } else if (s == STATE_LYRICS) {
    progression.onFeatureUsed(ProgressionMod::FEAT_LYRICS, millis());
    // If emergency fallback was active, resume the preserved valid 0..7 playlist track!
    if (!lyrics.shouldActivate()) {
      lyrics.loadSampleTrack(lyrics.currentSampleIndex());
    } else {
      lyrics.restartTrack();
    }
  }
  Serial.printf("[STATE] %d\n", (int)s);
}

// Zero-heap transient connectivity toast (IP on connect / reconnecting / offline)
static char     connToastText[24] = "";
static uint32_t connToastUntilMs  = 0;

void onWifiStateChanged(WifiMod::WifiState newState, const WifiMod::WifiStatusInfo& info) {
  uint32_t now = millis();
  if (newState == WifiMod::WIFI_STATE_CONNECTED && info.ipStr[0]) {
    snprintf(connToastText, sizeof(connToastText), "IP:%s", info.ipStr);
    connToastUntilMs = now + 3500UL;
  } else if (newState == WifiMod::WIFI_STATE_RECONNECTING) {
    snprintf(connToastText, sizeof(connToastText), "WiFi RECONNECT..");
    connToastUntilMs = now + 2600UL;
  } else if (newState == WifiMod::WIFI_STATE_FAILED) {
    snprintf(connToastText, sizeof(connToastText), "WiFi OFFLINE");
    connToastUntilMs = now + 2600UL;
  } else if (newState == WifiMod::WIFI_STATE_AP_PORTAL) {
    snprintf(connToastText, sizeof(connToastText), "AP 192.168.4.1");
    connToastUntilMs = now + 3000UL;
  }
}

void drawConnectivityToastIfActive(Adafruit_SSD1306& target, uint32_t nowMs) {
  if (!connToastText[0] || (int32_t)(connToastUntilMs - nowMs) <= 0) return;
  target.fillRect(0, 54, 128, 10, SSD1306_BLACK);
  target.drawFastHLine(0, 54, 128, SSD1306_WHITE);
  target.setTextSize(1);
  target.setTextColor(SSD1306_WHITE);
  target.setCursor(2, 56);
  target.print(connToastText);
}

// Zero-heap top-right status icons (Wi-Fi state: connected/reconnecting/AP/offline + BLE)
void drawTopRightStatusIcons(Adafruit_SSD1306& target, WifiMod::WifiState wifiState,
                             bool bleConnected, uint32_t nowMs) {
  int16_t rightX = 127;

  // 1. Crisp 7x7 Wi-Fi status icon anchored at top-right (zero heap!)
  const int16_t wx = rightX - 6; // x = 121..127
  target.fillRect(wx - 1, 0, 9, 8, SSD1306_BLACK);
  if (wifiState == WifiMod::WIFI_STATE_CONNECTED) {
    // 3 concentric Wi-Fi wave arcs + dot
    target.drawFastHLine(wx + 1, 1, 5, SSD1306_WHITE);
    target.drawPixel(wx,     2, SSD1306_WHITE);
    target.drawPixel(wx + 6, 2, SSD1306_WHITE);
    target.drawFastHLine(wx + 2, 3, 3, SSD1306_WHITE);
    target.drawPixel(wx + 1, 4, SSD1306_WHITE);
    target.drawPixel(wx + 5, 4, SSD1306_WHITE);
    target.drawPixel(wx + 3, 5, SSD1306_WHITE);
    target.drawPixel(wx + 3, 6, SSD1306_WHITE);
  } else if (wifiState == WifiMod::WIFI_STATE_SCANNING ||
             wifiState == WifiMod::WIFI_STATE_CONNECTING ||
             wifiState == WifiMod::WIFI_STATE_RECONNECTING) {
    // Animated pulsing reconnect wave (clearly distinguishes active reconnect!)
    uint8_t step = (nowMs / 260) % 3;
    target.drawPixel(wx + 3, 6, SSD1306_WHITE);
    if (step >= 1) {
      target.drawFastHLine(wx + 2, 4, 3, SSD1306_WHITE);
    }
    if (step >= 2) {
      target.drawFastHLine(wx + 1, 2, 5, SSD1306_WHITE);
    }
  } else if (wifiState == WifiMod::WIFI_STATE_AP_PORTAL) {
    // Crisp tiny AP dot-ring
    target.drawRect(wx + 1, 1, 5, 6, SSD1306_WHITE);
    target.drawPixel(wx + 3, 3, SSD1306_WHITE);
    target.drawPixel(wx + 3, 5, SSD1306_WHITE);
  } else {
    // Clear compact disconnected / offline 'x' mark (5x5)
    target.drawLine(wx + 1, 2, wx + 5, 6, SSD1306_WHITE);
    target.drawLine(wx + 5, 2, wx + 1, 6, SSD1306_WHITE);
  }
  rightX = wx - 2;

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
void flushAllModules(uint32_t nowMs) {
  evolution.flushIfDirty(nowMs);
  personality.flushIfDirty(nowMs);
  progression.flushIfDirty(nowMs);
  custom.flushIfDirty(nowMs);
  boss.flushIfDirty(nowMs);
  world.flushIfDirty(nowMs);
  arcade.flushIfDirty(nowMs);
  legacy.flushIfDirty(nowMs);
  ghost.flushIfDirty(nowMs);
  timeline.flushIfDirty(nowMs);
  dimensions.flushIfDirty(nowMs);
  contracts.flushIfDirty(nowMs);
  constellation.flushIfDirty(nowMs);
  highlights.flushIfDirty(nowMs);
}

void onBackupNeedConfirm() {
  if (quickSleepMode) setQuickSleep(false);
  sound.play(SFX_SURPRISED);
  enterState(STATE_BACKUP_CONFIRM);
}

void onBackupApplied() {
  sound.play(SFX_WIN);
}

// Phase 21 Safe Configuration Recovery Callback:
// Restores SAFE DEFAULT CONFIGURATION ONLY ("mini_agent" config keys + runtime flags).
// NEVER wipes or touches ANY player progression namespace or Wi-Fi credentials!
bool applySafeDefaultConfigOnly(const RecoveryMod::SafeDefaultConfig& defs) {
  settingAutoMood = defs.autoMood;
  settingDimMode  = defs.dimMode;
  settingLocked   = defs.locked;
  quickSleepMode  = defs.quickSleep;
  activeTempoBpm  = defs.tempoBpm;
  sound.setMuted(defs.muted);
  applyContrast();
  if (nvsInitOk) {
    prefs.putBool("automood", defs.autoMood);
    prefs.putBool("dim",      defs.dimMode);
    prefs.putBool("muted",    defs.muted);
    prefs.putInt("fav_track", defs.favTrackIdx);
  }
  return nvsInitOk;
}

void onBatteryStateChange(BatteryMod::BatteryState newState,
                          BatteryMod::BatteryState prevState,
                          const BatteryMod::BatteryTelemetry& info) {
  (void)prevState;
  (void)info;
  if (newState == BatteryMod::BATT_CRITICAL_SHUTDOWN) {
    // Flush any pending Evolution, Personality, Progression & Customization data before power-off!
    flushAllModules(millis());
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

// Unified Tempo & Quick-Sleep helpers
void applyTempoBpm(uint16_t bpm) {
  activeTempoBpm = constrain(bpm, 70, 190);
  lyrics.setTempoBpm(activeTempoBpm);
  games.setTempoBpm(activeTempoBpm);
  games2P.setTempoBpm(activeTempoBpm);
  tools.setCurrentBpm(activeTempoBpm);
  Serial.printf("[TEMPO] %u BPM\n", activeTempoBpm);
}

void setQuickSleep(bool enable) {
  quickSleepMode = enable;
  if (enable) {
    enterState(STATE_PET);
    activeMainAnim = ANIM_EMOTION;
    eyes.setScene(SCENE_NONE);
    eyes.setEmotion(EMO_SLEEPY);
    oled.dim(true);
    wifiMgr.setPowerMode(WifiMod::WIFI_PWR_LOW_WARNING);
    sound.setMuted(true);
    Serial.println(F("[POWER] Quick Sleep / Low-Power ON"));
  } else {
    wifiMgr.setPowerMode(WifiMod::WIFI_PWR_NORMAL);
    sound.setMuted(prefs.getBool("muted", false));
    applyContrast();
    eyes.setEmotion(EMO_HAPPY);
    moodReturnMs   = millis() + 1800;
    nextAutoMoodMs = millis() + 5500;
    sound.play(SFX_HAPPY);
    Serial.println(F("[POWER] Quick Sleep OFF (Awake)"));
  }
}

void onEvolutionAscended(EvolutionMod::AscensionRank newRank) {
  uint32_t now = millis();
  sound.play(SFX_WIN);
  personality.setCaption(EvolutionMod::ascensionName(newRank), now, 3400UL);
  PersonalityMod::PersonalityReaction er =
    personality.react(PersonalityMod::PCTX_EVOLUTION_UP, now, isLateNightHour());
  personality.queueHomeReaction(er);
  timeline.onAscensionMilestone((uint8_t)newRank, now);
  highlights.onEvolutionEvent(1, (uint16_t)newRank, evolution.level(),
                              (uint8_t)custom.activeForm(), timeline.rawData().nextSeq, now);
}

void onEvolutionPathSwitched(EvolutionMod::EvolutionPath newPath, uint32_t nowMs) {
  timeline.onEvolutionPathChosen((uint8_t)newPath, nowMs);
  if (newPath != EvolutionMod::PATH_NONE) {
    highlights.onEvolutionEvent(2, (uint16_t)newPath, evolution.level(),
                                (uint8_t)custom.activeForm(), timeline.rawData().nextSeq, nowMs);
  }
}

void onEvolutionLevelUp(uint16_t newLevel, EvolutionMod::EvolutionStage newStage, bool stageEvolved) {
  uint32_t now = millis();
  personality.setEvolutionContext((uint8_t)newStage, newLevel);
  sound.play(stageEvolved ? SFX_WIN : SFX_SCORE);
  timeline.onEvolutionMilestone(newLevel, (uint8_t)newStage, stageEvolved, now);
  if (stageEvolved) {
    progression.onEvolutionStageTransition(newStage, now);
    highlights.onEvolutionEvent(0, (uint16_t)newStage, newLevel,
                                (uint8_t)custom.activeForm(), timeline.rawData().nextSeq, now);
    PersonalityMod::PersonalityReaction er = personality.react(PersonalityMod::PCTX_EVOLUTION_UP, now, isLateNightHour());
    personality.queueHomeReaction(er);
  }
}

void onAchievementTierForTimeline(uint8_t achId, uint8_t tierRaw, uint32_t nowMs) {
  if (achId == (uint8_t)ProgressionMod::ACH_WINTER_FRIEND) {
    timeline.onWinterSceneFirstSeen(nowMs);
  }
  timeline.onAchievementTierUnlocked(achId, tierRaw, nowMs);
  if (tierRaw >= 3U) {
    highlights.onRareAchievement(achId, tierRaw, (uint8_t)custom.activeForm(),
                                 timeline.rawData().nextSeq, nowMs);
  }
}

void onWorldSecretForTimeline(uint8_t areaIdx, uint8_t totalSecrets, uint32_t nowMs) {
  timeline.onWorldSecretDiscovered(areaIdx, totalSecrets, nowMs);
}

void onWorldEventForTimeline(uint8_t evtId, uint8_t rarityRaw, uint32_t nowMs) {
  timeline.onWorldEventDiscovered(evtId, rarityRaw, nowMs);
}

void onCupCompleteForTimeline(uint8_t formatId, uint32_t nowMs) {
  timeline.onTournamentCompleted(formatId, nowMs);
  ArcadeMod::ArcadeSnapshot as = arcade.snapshot();
  uint16_t bestSc = (formatId == (uint8_t)ArcadeMod::TOURN_1P_5ROUND) ? (uint16_t)as.bestScore5R : (uint16_t)as.bestScore3R;
  highlights.onTournamentResult(formatId, bestSc, (uint8_t)custom.activeForm(),
                                timeline.rawData().nextSeq, nowMs);
}

void onSecretVaultForTimeline(uint32_t nowMs) {
  timeline.onSecretVaultUnlocked(nowMs);
}

void onBondForTimeline(uint8_t bondLvl, uint32_t nowMs) {
  timeline.onBondLevelReached(bondLvl, nowMs);
  if (bondLvl >= 2U) {
    highlights.onLegacyMilestone(0, bondLvl, legacy.bondPoints(),
                                 (uint8_t)custom.activeForm(), timeline.rawData().nextSeq, nowMs);
  }
}

void onResonanceForTimeline(uint8_t resRank, uint32_t nowMs) {
  timeline.onResonanceRankReached(resRank, nowMs);
  if (resRank >= 1U) {
    highlights.onLegacyMilestone(1, resRank, legacy.bondPoints(),
                                 (uint8_t)custom.activeForm(), timeline.rawData().nextSeq, nowMs);
  }
}

void onStoryForTimeline(uint8_t chIdx, uint32_t nowMs) {
  timeline.onStoryChapterUnlocked(chIdx, nowMs);
  if (chIdx == 4U) {
    highlights.onLegacyMilestone(2, chIdx, legacy.bondPoints(),
                                 (uint8_t)custom.activeForm(), timeline.rawData().nextSeq, nowMs);
  }
}

void onDimensionForHighlight(uint8_t dimId, bool completed, uint32_t nowMs) {
  highlights.onDimensionEvent(dimId, completed, (uint8_t)custom.activeForm(),
                              timeline.rawData().nextSeq, nowMs);
}

void onConstellationForHighlight(bool firstStar, bool polaris, uint8_t totalLit, uint32_t nowMs) {
  highlights.onConstellationMilestone(firstStar, polaris, totalLit,
                                      (uint8_t)custom.activeForm(), timeline.rawData().nextSeq, nowMs);
}

void onProgressionToast(const char* title, const char* sub, uint16_t xp, bool isAchievement) {
  (void)title; (void)sub; (void)xp;
  // Personality affects audio/visual presentation ONLY (never XP or targets)
  PersonalityMod::PersonalityType pt = personality.active();
  if (pt == PersonalityMod::PERS_FOCUSED) {
    sound.play(SFX_SCORE);
  } else if (pt == PersonalityMod::PERS_SLEEPY) {
    sound.play(SFX_HAPPY);
  } else {
    sound.play(isAchievement ? SFX_WIN : SFX_SCORE);
  }
}

// Personality Event Integration Callbacks (zero XP awarded on switching!)
void onPersonalityChanged(PersonalityMod::PersonalityType newType, PersonalityMod::PersonalityType prevType) {
  (void)prevType;
  if (appState == STATE_PET) {
    activeMainAnim = ANIM_EMOTION;
    eyes.setScene(SCENE_NONE);
    eyes.setEmotion(personality.profile().defaultHomeEmotion);
    moodReturnMs   = 0;
    nextAutoMoodMs = millis() + personality.scaleIdleDurationMs(4500);
  }
  Serial.printf("[PERS-CB] Active=%s (%s)\n",
                PersonalityMod::personalityName(newType),
                PersonalityMod::personalityDesc(newType));
}

void onGame1PStart(GameId id, uint8_t activeMod) {
  uint32_t now = millis();
  ghost.beginRun(id, activeMod, now);
  contracts.onGameStarted((uint8_t)id, activeMod, now);
}

void onGame1PResult(bool won, bool newBest, int score) {
  uint32_t now = millis();
  ArcadeMod::GameModifier usedMod = (ArcadeMod::GameModifier)games.activeModifier();
  personality.rememberGame(false, (uint8_t)games.activeGame(), won, now);
  PersonalityMod::PersonalityContext ctx = newBest
    ? PersonalityMod::PCTX_GAME_HIGHSCORE
    : (won ? PersonalityMod::PCTX_GAME_WIN : PersonalityMod::PCTX_GAME_LOSE);
  PersonalityMod::PersonalityReaction r = personality.react(ctx, now, isLateNightHour());
  games.setReactionTag(personality.gameResultTag(won, newBest));
  GhostMod::GhostRunSummary gs = ghost.finishRun(games.activeGame(), score, (uint8_t)usedMod, now);
  games.setGhostTag(gs.supported ? gs.banner : "");
  bool beatGhost = (gs.supported && gs.outcome == GhostMod::GOUT_BEAT_GHOST);
  if (won) timeline.onGameVictory(false, (uint8_t)games.activeGame(), beatGhost, now);
  else if (beatGhost) timeline.recordCatalog(TimelineMod::EVT_FIRST_GHOST_WIN, now, (uint8_t)games.activeGame());
  ContractMod::ContractEvalResult cntRes = contracts.onGameFinished((uint8_t)games.activeGame(), score, won, (uint8_t)usedMod, now);
  if (cntRes.completedCount > 0) {
    uint32_t cid = contracts.snapshot().nextContractId;
    highlights.onContractCompleted(cid, (uint16_t)(score > 0 ? score : 0), cntRes.masterCleared,
                                   (uint8_t)custom.activeForm(), timeline.rawData().nextSeq, now);
  }
  personality.queueHomeReaction(r);
  bool perfReflex = (games.activeGame() == GAME_REACTION && won); // Verified <280ms Reaction win
  bool isModRun   = (usedMod != ArcadeMod::MOD_NONE);
  progression.onGameCompleted(false, (uint8_t)games.activeGame(), won, newBest, perfReflex, now, isModRun);
  if (arcade.isTournamentActive() &&
      (arcade.activeFormat() == ArcadeMod::TOURN_1P_3ROUND || arcade.activeFormat() == ArcadeMod::TOURN_1P_5ROUND)) {
    arcade.onTournament1PRoundFinished(games.activeGame(), score, won, usedMod, now);
    enterState(STATE_CHAMPIONSHIP);
  } else if (isModRun) {
    arcade.recordModifiedStandaloneScore(games.activeGame(), score, won, usedMod, now);
  }
  {
    ArcadeMod::ArcadeSnapshot as = arcade.snapshot();
    WorldMod::WorldSnapshot   ws = world.snapshot();
    progression.onVaultMilestoneUpdated(as.secretUnlocked, as.challengeDone, ws.discoveryCount,
                                        ProgressionMod::popcount32(as.modClearedMask), now);
  }
  Serial.printf("[PERS-REACT] 1P %s (mod=%s) -> %s (%s)\n",
                newBest ? "HIGHSCORE" : (won ? "WIN" : "LOSE"),
                ArcadeMod::modifierName(usedMod),
                emotionName(r.emotion), r.tag);
}

void onGame2PResult(uint8_t winner, int p1Score, int p2Score) {
  uint32_t now = millis();
  bool hasWinner = (winner == 1 || winner == 2);
  personality.rememberGame(true, (uint8_t)games2P.activeGame(), hasWinner, now);
  PersonalityMod::PersonalityContext ctx = hasWinner
    ? PersonalityMod::PCTX_GAME_WIN
    : PersonalityMod::PCTX_GAME_LOSE;
  PersonalityMod::PersonalityReaction r = personality.react(ctx, now, isLateNightHour());
  games2P.setReactionTag(personality.gameResultTag(hasWinner, false));
  personality.queueHomeReaction(r);
  // Verified 3-0 clean sweep in Reflex Duel (Best of 5, first to 3)
  bool perfReflex = (games2P.activeGame() == GAME2P_REFLEX) &&
                    ((winner == 1 && p2Score == 0) || (winner == 2 && p1Score == 0));
  progression.onGameCompleted(true, (uint8_t)games2P.activeGame(), hasWinner, false, perfReflex, now);
  if (hasWinner) timeline.onGameVictory(true, (uint8_t)games2P.activeGame(), false, now);
  if (arcade.isTournamentActive() && arcade.activeFormat() == ArcadeMod::TOURN_2P_3ROUND) {
    arcade.onTournament2PRoundFinished(winner, now);
    enterState(STATE_CHAMPIONSHIP);
  }
  Serial.printf("[PERS-REACT] 2P winner=%u -> %s (%s)\n",
                (unsigned)winner, emotionName(r.emotion), r.tag);
}

void onBossResultForArcade(bool won) {
  uint32_t now = millis();
  if (won && boss.activePhase() == BossMod::BPHASE_VICTORY) {
    BossMod::BossSnapshot bs = boss.snapshot();
    timeline.onBossVictory((uint8_t)boss.activeBoss(), bs.clearedCount, now);
    highlights.onBossVictory((uint8_t)boss.activeBoss(), bs.bestCombo, bs.clearedCount >= 3,
                             (uint8_t)custom.activeForm(), timeline.rawData().nextSeq, now);
  }
  if (arcade.isTournamentActive() && arcade.activeFormat() == ArcadeMod::TOURN_BOSS_RUSH) {
    arcade.onBossRushStageFinished(won, now);
    enterState(STATE_CHAMPIONSHIP);
  }
}

void onPomodoroFocus(bool started, bool finished) {
  uint32_t now = millis();
  if (started) {
    PersonalityMod::PersonalityReaction r =
      personality.react(PersonalityMod::PCTX_FOCUS_START, now, isLateNightHour());
    Serial.printf("[PERS-REACT] Focus START -> %s (%s)\n", emotionName(r.emotion), r.tag);
  } else if (finished) {
    personality.rememberFocus(now);
    PersonalityMod::PersonalityReaction r =
      personality.react(PersonalityMod::PCTX_FOCUS_DONE, now, isLateNightHour());
    personality.queueHomeReaction(r);
    progression.onFocusSessionCompleted(now);
    timeline.onFocusSessionCompleted(now);
    Serial.printf("[PERS-REACT] Focus DONE -> %s (%s)\n", emotionName(r.emotion), r.tag);
  }
}

void onSecretEventTriggered(CustomMod::SecretEventId id) {
  uint32_t now = millis();
  progression.onSecretEventWitnessed(now);
  timeline.onSecretEventWitnessed((uint8_t)id, now);
  sound.play(SFX_SURPRISED);
}

const char* onWebAnimal(uint8_t idx) {
  if (quickSleepMode) setQuickSleep(false);
  pixelShop.dismissDisplay();
  AnimalMod::AnimalSceneId sc = (AnimalMod::AnimalSceneId)(idx % AnimalMod::ANIMAL_SCENE_COUNT);
  animals.setScene(sc);
  activeMainAnim = ANIM_ANIMAL;
  if (sc == AnimalMod::ANIMAL_PENGUIN_WINTER) {
    progression.onWinterSceneDiscovered(millis());
  }
  enterState(STATE_ANIMALS);
  sound.play(SFX_MENU_SELECT);
  return AnimalMod::animalSceneName(sc);
}

const char* onWebBossStart(uint8_t idx) {
  if (quickSleepMode) setQuickSleep(false);
  if (boss.startBossStrict(idx, millis())) {
    enterState(STATE_BOSS);
    return BossMod::bossName((BossMod::BossId)idx);
  }
  return "Locked or invalid";
}

const char* onWebWorldVisit(uint8_t areaIdx) {
  if (quickSleepMode) setQuickSleep(false);
  if (world.visitAreaStrict(areaIdx, millis())) {
    enterState(STATE_WORLD);
    return WorldMod::areaName((WorldMod::WorldAreaId)areaIdx);
  }
  return "Locked or invalid";
}

const char* onWebArcadeStart(uint8_t fmt) {
  if (quickSleepMode) setQuickSleep(false);
  if (arcade.startTournament((ArcadeMod::TournamentFormat)fmt, millis())) {
    enterState(STATE_CHAMPIONSHIP);
    return "Tournament Started";
  }
  return "Invalid format";
}

// Deterministic Device-First Input-Priority & Conflict Arbitration Rules:
//   Rule 1: Active physical press or within 1200ms of physical input -> 409 Conflict!
//   Rule 2: Active gameplay (1P/2P/Boss combat) blocks disruptive remote switches -> 409 Conflict!
//   Rule 3: Safe in-game controls (pause/resume/restart/exit) allowed only when physical input is idle.
const char* checkWebRemoteAllowed(bool allowDuringGame) {
  uint32_t now = millis();
  if (physicalHeldNow || (lastPhysicalInputMs != 0 && (now - lastPhysicalInputMs) < 1200UL)) {
    return "Device busy: physical input active";
  }
  if (appState == STATE_BACKUP_CONFIRM || appState == STATE_PROGRESSION_RESET_CONFIRM) {
    return "Confirmation screen active on device";
  }
  bool inGame = (appState == STATE_GAME_PLAY) ||
                (appState == STATE_GAME_2P_PLAY) ||
                (appState == STATE_BOSS && boss.inCombat());
  if (inGame && !allowDuringGame) {
    return "Game active: pause or exit on device first";
  }
  return nullptr;
}

const char* onWebGameCtrl(const char* action, bool& okOut) {
  okOut = false;
  if (!action) return "Missing action";
  bool isPause   = (strcmp(action, "pause")   == 0);
  bool isResume  = (strcmp(action, "resume")  == 0);
  bool isRestart = (strcmp(action, "restart") == 0);
  bool isExit    = (strcmp(action, "exit")    == 0);
  if (!isPause && !isResume && !isRestart && !isExit) return "Use pause|resume|restart|exit";

  if (appState == STATE_GAME_PLAY) {
    okOut = true;
    if      (isPause)   { games.pause();         return "1P Game Paused"; }
    else if (isResume)  { games.resume();        return "1P Game Resumed"; }
    else if (isRestart) { games.restartActive(); return "1P Game Restarted"; }
    else                { games.requestExit();   return "1P Game Exited"; }
  }
  if (appState == STATE_GAME_2P_PLAY) {
    okOut = true;
    if      (isPause)   { games2P.pause();         return "2P Duel Paused"; }
    else if (isResume)  { games2P.resume();        return "2P Duel Resumed"; }
    else if (isRestart) { games2P.restartActive(); return "2P Duel Restarted"; }
    else                { games2P.requestExit();   return "2P Duel Exited"; }
  }
  if (appState == STATE_BOSS && boss.inCombat()) {
    okOut = true;
    if      (isPause)   { boss.pause();                  return "Boss Battle Paused"; }
    else if (isResume)  { boss.resume();                 return "Boss Battle Resumed"; }
    else if (isRestart) { boss.restartActive(millis());  return "Boss Battle Restarted"; }
    else                { boss.exitToHub();              return "Boss Exited to Hub"; }
  }
  return "No active game to control";
}

bool isWebGamePaused() {
  if (appState == STATE_GAME_PLAY)    return games.isPaused();
  if (appState == STATE_GAME_2P_PLAY) return games2P.isPaused();
  if (appState == STATE_BOSS)         return boss.isPaused();
  return false;
}

// Callbacks for the Built-in Local Web Companion
void onWebMode(const char* mode) {
  if (quickSleepMode) setQuickSleep(false);
  if (strcmp(mode, "lyrics") == 0) {
    if (lyrics.shouldActivate()) {
      evolution.awardEvent(EvolutionMod::XP_EVT_LYRICS_TRACK, millis());
      sound.play(SFX_MENU_OPEN);
      enterState(STATE_LYRICS);
    } else {
      enterState(STATE_PET);
    }
  }
  else if (strcmp(mode, "pet") == 0)     { enterState(STATE_PET); }
  else if (strcmp(mode, "menu") == 0)    { sound.play(SFX_MENU_OPEN); enterState(STATE_MAIN_MENU); }
  else if (strcmp(mode, "clock") == 0)   { enterState(STATE_CLOCK); }
  else if (strcmp(mode, "pomo") == 0)    { sound.play(SFX_MENU_OPEN); enterState(STATE_POMODORO); }
  else if (strcmp(mode, "stopwatch") == 0){ sound.play(SFX_MENU_OPEN); enterState(STATE_STOPWATCH); }
  else if (strcmp(mode, "quotes") == 0)  { sound.play(SFX_MENU_OPEN); enterState(STATE_QUOTES); }
  else if (strcmp(mode, "records") == 0) { sound.play(SFX_MENU_OPEN); enterState(STATE_RECORDS); }
  else if (strcmp(mode, "cup") == 0)     { arcade.enterHub(); sound.play(SFX_MENU_OPEN); enterState(STATE_CHAMPIONSHIP); }
  else if (strcmp(mode, "music") == 0)   { enterState(STATE_MUSIC); }
  else if (strcmp(mode, "battery") == 0) { enterState(STATE_BATTERY); }
  else if (strcmp(mode, "evo") == 0)     { sound.play(SFX_MENU_OPEN); enterState(STATE_EVOLUTION); }
  else if (strcmp(mode, "pers") == 0)    { sound.play(SFX_MENU_OPEN); enterState(STATE_PERSONALITY); }
  else if (strcmp(mode, "ach") == 0)     { sound.play(SFX_MENU_OPEN); enterState(STATE_ACHIEVEMENTS); }
  else if (strcmp(mode, "msn") == 0)     { sound.play(SFX_MENU_OPEN); enterState(STATE_MISSIONS); }
  else if (strcmp(mode, "ani") == 0)     { animals.setScene(AnimalMod::ANIMAL_PENGUIN_WINTER); sound.play(SFX_MENU_OPEN); enterState(STATE_ANIMALS); }
  else if (strcmp(mode, "cust") == 0)    { sound.play(SFX_MENU_OPEN); enterState(STATE_CUSTOMIZE); }
  else if (strcmp(mode, "boss") == 0)    { boss.enterHub(); sound.play(SFX_MENU_OPEN); enterState(STATE_BOSS); }
  else if (strcmp(mode, "world") == 0)   { world.enterMap(); sound.play(SFX_MENU_OPEN); enterState(STATE_WORLD); }
  else if (strcmp(mode, "legacy") == 0 || strcmp(mode, "bond") == 0 ||
           strcmp(mode, "museum") == 0 || strcmp(mode, "story") == 0) {
    // Phase 20 Website-First: Living Legacy renders in WebUI (no heavy OLED screen!)
    legacy.refreshNow(millis());
  }
  else if (strcmp(mode, "secret") == 0)  {
    if (arcade.isSecretRoomUnlocked() || arcade.unlockSecretRoom(millis())) {
      secretRoom.enter(millis());
      sound.play(SFX_WIN);
      enterState(STATE_SECRET_ROOM);
    }
  }
  else if (strcmp(mode, "games") == 0)   { enterState(STATE_GAMES_MODE); }
  else if (strcmp(mode, "diag") == 0)    { diagUI.enter(); sound.play(SFX_MENU_OPEN); enterState(STATE_DIAGNOSTICS); }
  else if (strcmp(mode, "desk") == 0)    { smartDeskUI.enter(); sound.play(SFX_MENU_OPEN); enterState(STATE_SMART_DESK); }
}

bool isGameplayActiveNow() {
  return (appState == STATE_GAME_PLAY || appState == STATE_GAME_2P_PLAY ||
          (appState == STATE_BOSS && boss.inCombat()));
}

void onWebEmo(uint8_t emo);
void onWebScene(uint8_t sc);

bool onSeqScene(uint8_t sc) {
  if (sc < 1 || sc >= SCENE_COUNT) return false;
  onWebScene(sc);
  return (appState == STATE_PET && activeMainAnim == ANIM_SCENE && (uint8_t)eyes.getScene() == sc);
}

bool onSeqEmotion(uint8_t emo) {
  if (emo >= EMO_COUNT) return false;
  onWebEmo(emo);
  return (appState == STATE_PET && activeMainAnim == ANIM_EMOTION && (uint8_t)eyes.getEmotion() == emo);
}

bool onSeqOledDim(bool dim) {
  settingDimMode = dim;
  if (nvsInitOk) prefs.putBool("dim", dim);
  applyContrast();
  return true;
}

bool onSeqAutoMood(bool en) {
  settingAutoMood = en;
  if (nvsInitOk) prefs.putBool("automood", en);
  return true;
}

bool onSeqMelodyPreset(uint8_t idx) {
  return musicStudio.playPreset(idx, isGameplayActiveNow(), sound.isActive(), sound.isMuted(), millis());
}

bool onSeqPixelShow(uint8_t slot) {
  if (checkWebRemoteAllowed(false) != nullptr) return false;
  if (appState != STATE_PET) enterState(STATE_PET);
  return pixelShop.showSlot(slot, true) == StudioMod::PX_OK;
}

void onRunRecoveryCheckFromWeb() {
  int32_t fav = nvsInitOk ? prefs.getInt("fav_track", (int32_t)Lyrics::DEFAULT_PLAYLIST_IDX) : -1;
  recovery.runNonDestructiveChecks(nvsInitOk, fav, activeTempoBpm,
                                   wifiMgr.state() == WifiMod::WIFI_STATE_CONNECTED,
                                   music.isConnected(), millis());
}

bool isAudioBusyForWeb()  { return sound.isActive(); }
bool isAudioMutedForWeb() { return sound.isMuted(); }
void onShowPixelOnPet()   { if (appState != STATE_PET) enterState(STATE_PET); }

bool onWebDeskProfile(int32_t pid) {
  bool ok = smartDesk.applyProfileStrict(pid, millis(), settingDimMode, settingAutoMood);
  if (ok) {
    prefs.putBool("dim", settingDimMode);
    prefs.putBool("automood", settingAutoMood);
    applyContrast();
  }
  return ok;
}

void getWebDeskState(bool& dimOut, bool& autoMoodOut) {
  dimOut      = settingDimMode;
  autoMoodOut = settingAutoMood;
}

void onWebEmo(uint8_t emo) {
  if (quickSleepMode) setQuickSleep(false);
  if (emo < EMO_COUNT) {
    pixelShop.dismissDisplay();
    enterState(STATE_PET);
    activeMainAnim = ANIM_EMOTION;
    eyes.setScene(SCENE_NONE);
    setRobotEmotion((Emotion)emo, true, settingLocked ? 0 : 9000);
    nextAutoMoodMs = millis() + 10000;
  }
}

void onWebScene(uint8_t sc) {
  if (quickSleepMode) setQuickSleep(false);
  if (sc >= 1 && sc < SCENE_COUNT) {
    pixelShop.dismissDisplay();
    enterState(STATE_PET);
    activeMainAnim = ANIM_SCENE;
    eyes.setScene((ActivityScene)sc);
    moodReturnMs   = 0;
    nextAutoMoodMs = millis() + 10000;
    sound.play(SFX_MENU_SELECT);
  }
}

void onWebTool(const char* tool) {
  if (quickSleepMode) setQuickSleep(false);
  tools.setPetStats(petLove, petFun, petCuddles);
  ToolId tid = TOOL_JUKEBOX;
  if      (strcmp(tool, "starfield") == 0) tid = TOOL_STARFIELD;
  else if (strcmp(tool, "matrix")    == 0) tid = TOOL_MATRIX;
  else if (strcmp(tool, "breathe")   == 0) tid = TOOL_BREATHE;
  else if (strcmp(tool, "pixelart")  == 0) tid = TOOL_PIXEL_ART;
  else if (strcmp(tool, "taptempo")  == 0) tid = TOOL_TAP_TEMPO;
  tools.start(tid);
  evolution.awardEvent(EvolutionMod::XP_EVT_TOOL_USE, millis());
  progression.onToolUsed((uint8_t)tid, millis());
  enterState(STATE_TOOL_PLAY);
  sound.play(SFX_MENU_SELECT);
}

const char* onWebGame(bool is2P, uint8_t id) {
  if (quickSleepMode) setQuickSleep(false);
  PersonalityMod::PersonalityReaction gr =
    personality.react(PersonalityMod::PCTX_GAME_ENTER, millis(), isLateNightHour());
  sound.play((gr.sfx != SFX_NONE) ? gr.sfx : SFX_MENU_SELECT);
  petFun = min<uint8_t>(100, petFun + 8);
  evolution.awardEvent(EvolutionMod::XP_EVT_GAME_PLAYED, millis());
  if (is2P) {
    Game2PId g = (Game2PId)(id % GAME2P_COUNT);
    progression.onGameStarted(true, (uint8_t)g, millis());
    games2P.setReactionTag("");
    games2P.start(g);
    enterState(STATE_GAME_2P_PLAY);
    return game2PTitle(g);
  } else {
    GameId g = (GameId)(id % GAME_COUNT);
    progression.onGameStarted(false, (uint8_t)g, millis());
    games.setReactionTag("");
    games.start(g);
    enterState(STATE_GAME_PLAY);
    return gameTitle(g);
  }
}

void applyMainShowcaseItem(uint8_t idx, uint32_t nowMs);

const char* onWebShowcase(const char* action) {
  if (quickSleepMode) setQuickSleep(false);
  if (strcmp(action, "toggle") == 0) {
    settingAutoMood = !settingAutoMood;
    prefs.putBool("automood", settingAutoMood);
    sound.play(SFX_MENU_TICK);
    return settingAutoMood ? "Auto-Cycle: ON" : "Auto-Cycle: OFF";
  }
  if (strcmp(action, "lock") == 0) {
    settingLocked = !settingLocked;
    sound.play(SFX_MENU_TICK);
    return settingLocked ? "Screen Locked" : "Screen Unlocked";
  }
  if (appState != STATE_PET) enterState(STATE_PET);
  showcaseIdx = (showcaseIdx + 1) % MAIN_SHOWCASE_LEN;
  applyMainShowcaseItem(showcaseIdx, millis());
  sound.play(SFX_MENU_TICK);
  return "Next Showcase Animation";
}

void onWebTempo(uint16_t bpm) {
  applyTempoBpm(bpm);
  sound.play(SFX_MENU_TICK);
}

const char* onWebFav(uint8_t idx) {
  switch (idx) {
    case 0: // Chill DJ
      if (quickSleepMode) setQuickSleep(false);
      applyTempoBpm(90);
      onWebScene(SCENE_VINYL_SPIN);
      return "Favorite: Chill DJ (90 BPM)";
    case 1: { // Club Party (validates any persisted favorite track index strictly within 0..7)
      if (quickSleepMode) setQuickSleep(false);
      int32_t savedFavIdx = prefs.getInt("fav_track", (int32_t)Lyrics::DEFAULT_PLAYLIST_IDX);
      uint8_t safeIdx     = Lyrics::sanitizePersistedIndex(savedFavIdx, Lyrics::DEFAULT_PLAYLIST_IDX);
      if (!Lyrics::isValidPlaylistIndex(savedFavIdx)) {
        prefs.putInt("fav_track", (int32_t)safeIdx);
        Serial.printf("[FAV] Sanitized legacy track idx %ld -> %u\n", (long)savedFavIdx, (unsigned)safeIdx);
      }
      lyrics.loadSampleTrack(safeIdx);
      applyTempoBpm(140);
      evolution.awardEvent(EvolutionMod::XP_EVT_LYRICS_TRACK, millis());
      enterState(STATE_LYRICS);
      sound.play(SFX_HAPPY);
      return "Favorite: Club Party (140 BPM)";
    }
    case 2: // Focus Desk
      if (quickSleepMode) setQuickSleep(false);
      enterState(STATE_CLOCK);
      sound.play(SFX_MENU_SELECT);
      return "Favorite: Focus Desk Clock";
    default: // Cozy Sleep
      setQuickSleep(true);
      return "Favorite: Cozy Sleep";
  }
}

const char* onWebSleep(const char* mode) {
  if (strcmp(mode, "on") == 0)       setQuickSleep(true);
  else if (strcmp(mode, "off") == 0) setQuickSleep(false);
  else                               setQuickSleep(!quickSleepMode);
  return quickSleepMode ? "Quick Sleep ON" : "Awake (Normal Power)";
}

bool     isWebBleConnected() { return music.isConnected(); }
bool     isWebAutoCycle()    { return settingAutoMood; }
bool     isWebLocked()       { return settingLocked; }
bool     isWebQuickSleep()   { return quickSleepMode; }
uint16_t getWebTempoBpm()    { return activeTempoBpm; }
uint8_t  getWebEmo()         { return (uint8_t)eyes.getEmotion(); }
uint8_t  getWebScene()       { return (uint8_t)eyes.getScene(); }
uint8_t  getWebAnimal()      { return (uint8_t)animals.activeScene(); }
uint8_t  getWebMainKind()    {
  if (appState == STATE_ANIMALS) return 2;
  if (appState == STATE_PET) {
    if (activeMainAnim == ANIM_ANIMAL) return 2;
    if (activeMainAnim == ANIM_SCENE)  return 1;
  }
  return 0;
}
int      getWebHighScore(uint8_t id) { return games.highScore((GameId)id); }

const char* getWebGameMode() {
  if (appState == STATE_GAME_PLAY)    return "1P";
  if (appState == STATE_GAME_2P_PLAY) return "2P";
  if (appState == STATE_BOSS && boss.inCombat()) return "BOSS";
  return "NONE";
}

const char* getWebPingPongMode() {
  if (appState == STATE_GAME_PLAY    && games.activeGame()   == GAME_PONG)   return "1P";
  if (appState == STATE_GAME_2P_PLAY && games2P.activeGame() == GAME2P_PONG) return "2P";
  return "OFF";
}

const char* getWebActiveAnimName() {
  switch (appState) {
    case STATE_LYRICS:       return "Lyrics DJ";
    case STATE_BATTERY:      return "Battery Deck";
    case STATE_EVOLUTION:    return "Evolution";
    case STATE_PERSONALITY:  return "Personality";
    case STATE_ACHIEVEMENTS: return "Achievements";
    case STATE_MISSIONS:     return "Daily Missions";
    case STATE_ANIMALS:      return AnimalMod::animalSceneName(animals.activeScene());
    case STATE_CUSTOMIZE:    return "Customize";
    case STATE_BOSS:         return boss.inCombat() ? BossMod::bossName(boss.activeBoss()) : "Boss Arena";
    case STATE_WORLD:        return (world.activeView() == WorldMod::WVIEW_AREA) ? WorldMod::areaName(world.currentArea()) : "Living World";
    case STATE_CHAMPIONSHIP: return "Arcade Cup";
    case STATE_SECRET_ROOM:  return "Secret Vault";
    case STATE_MUSIC:        return "Music Remote";
    case STATE_CLOCK:        return "Desk Clock";
    case STATE_WIFI:         return "Wi-Fi Setup";
    case STATE_TOOL_PLAY:    return "Fun & Tools";
    case STATE_GAMES_MODE:   return "Arcade Center";
    case STATE_RECORDS:      return "Records & Stats";
    case STATE_GAME_PLAY:    return gameTitle(games.activeGame());
    case STATE_GAME_2P_PLAY: return game2PTitle(games2P.activeGame());
    case STATE_PET:
      if (activeMainAnim == ANIM_ANIMAL) return AnimalMod::animalSceneName(animals.activeScene());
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
    case 4: { // Evolution: Stage-adaptive animated bot icon!
      EvolutionMod::EvolutionUI::drawMainMenuIcon(oled, cx, cy, evolution.stage(), nowMs);
      break;
    }
    case 5: { // Personality: Adaptive icon for active personality!
      PersonalityMod::PersonalityUI::drawMainMenuIcon(oled, cx, cy, personality.active(), nowMs);
      break;
    }
    case 6: { // Achievements: Medal badge icon!
      ProgressionMod::ProgressionUI::drawAchievementsIcon(oled, cx, cy, progression.unlockedCount(), nowMs);
      break;
    }
    case 7: { // Daily Missions: 3-slot checklist icon!
      ProgressionMod::ProgressionUI::drawMissionsIcon(oled, cx, cy, progression.missionsCompletedCount(), nowMs);
      break;
    }
    case 8: { // Winter & Animals: Waving Pixel Penguin!
      CustomMod::CustomizationUI::drawAnimalsIcon(oled, cx, cy, nowMs);
      break;
    }
    case 9: { // Customize: Winter Beanie & Sparkles!
      CustomMod::CustomizationUI::drawCustomizeIcon(oled, cx, cy, nowMs);
      break;
    }
    case 10: { // Games: Animated bouncing gamepad!
      int16_t by = (int16_t)(sinf(t * 6.0f) * 2.5f);
      oled.drawRoundRect(cx - 12, cy - 7 + by, 24, 14, 5, SSD1306_WHITE);
      oled.fillRect(cx - 9, cy - 1 + by, 5, 2, SSD1306_WHITE);
      oled.fillRect(cx - 7, cy - 3 + by, 2, 6, SSD1306_WHITE);
      bool b = ((nowMs / 180) % 2 == 0);
      if (b) oled.fillCircle(cx + 5, cy + 1 + by, 2, SSD1306_WHITE);
      else   oled.fillCircle(cx + 8, cy - 2 + by, 2, SSD1306_WHITE);
      break;
    }
    case 11: { // Cute Scenes: Beating heart!
      int16_t s = ((nowMs / 320) % 2 == 0) ? 7 : 5;
      oled.fillCircle(cx - s/2, cy - 2, s/2 + 1, SSD1306_WHITE);
      oled.fillCircle(cx + s/2, cy - 2, s/2 + 1, SSD1306_WHITE);
      oled.fillTriangle(cx - s - 1, cy - 1, cx + s + 1, cy - 1, cx, cy + s + 2, SSD1306_WHITE);
      break;
    }
    case 12: { // Pomodoro: Animated ticking tomato clock!
      oled.drawCircle(cx, cy + 2, 10, SSD1306_WHITE);
      oled.drawLine(cx, cy - 8, cx - 3, cy - 11, SSD1306_WHITE);
      oled.drawLine(cx, cy - 8, cx + 3, cy - 11, SSD1306_WHITE);
      float a = t * 2.5f;
      oled.drawLine(cx, cy + 2, cx + (int16_t)(cosf(a)*6), cy + 2 + (int16_t)(sinf(a)*6), SSD1306_WHITE);
      break;
    }
    case 13: { // Stopwatch: Fast sweeping hand!
      oled.drawCircle(cx, cy + 2, 10, SSD1306_WHITE);
      oled.fillRect(cx - 3, cy - 11, 7, 2, SSD1306_WHITE);
      float a = t * 6.5f;
      oled.drawLine(cx, cy + 2, cx + (int16_t)(cosf(a)*7), cy + 2 + (int16_t)(sinf(a)*7), SSD1306_WHITE);
      break;
    }
    case 14: { // Desk Clock: Classic animated clock face!
      oled.drawCircle(cx, cy, 11, SSD1306_WHITE);
      oled.drawLine(cx, cy, cx, cy - 7, SSD1306_WHITE);
      float a = t * 1.5f;
      oled.drawLine(cx, cy, cx + (int16_t)(cosf(a)*5), cy + (int16_t)(sinf(a)*5), SSD1306_WHITE);
      break;
    }
    case 15: { // Focus Quotes: Sparkling 4-point star!
      int16_t r = 7 + (int16_t)(fabsf(sinf(t * 5.0f)) * 4.0f);
      oled.drawFastHLine(cx - r, cy, r * 2 + 1, SSD1306_WHITE);
      oled.drawFastVLine(cx, cy - r, r * 2 + 1, SSD1306_WHITE);
      oled.fillCircle(cx, cy, 3, SSD1306_WHITE);
      break;
    }
    case 16: { // Fun & Tools: Orbiting magic atoms!
      oled.fillCircle(cx, cy, 3, SSD1306_WHITE);
      oled.drawCircle(cx, cy, 10, SSD1306_WHITE);
      float a = t * 3.8f;
      oled.fillCircle(cx + (int16_t)(cosf(a)*10), cy + (int16_t)(sinf(a)*10), 2, SSD1306_WHITE);
      oled.fillCircle(cx - (int16_t)(cosf(a)*10), cy - (int16_t)(sinf(a)*10), 2, SSD1306_WHITE);
      break;
    }
    case 17: { // Settings: Rotating pixel gear!
      oled.drawCircle(cx, cy, 7, SSD1306_WHITE);
      oled.drawCircle(cx, cy, 3, SSD1306_WHITE);
      float a0 = t * 1.8f;
      for (int i = 0; i < 6; i++) {
        float a = a0 + i * 1.047f;
        oled.fillCircle(cx + (int16_t)(cosf(a)*9), cy + (int16_t)(sinf(a)*9), 2, SSD1306_WHITE);
      }
      break;
    }
    case 18: { // Boss Battles: Horned Pixel Boss & Victory Stars!
      BossMod::BossModule::drawMainMenuIcon(oled, cx, cy, boss.snapshot().clearedCount, nowMs);
      break;
    }
    case 19: { // Living World: Animated Globe + Discovery Star!
      WorldMod::WorldModule::drawMainMenuIcon(oled, cx, cy, world.snapshot().discoveryCount, nowMs);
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
  drawTopRightStatusIcons(oled, wifiMgr.state(), music.isConnected(), nowMs);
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

  // Clean footer: alternates compact nav hint with live local IP / connectivity status (zero heap!)
  oled.fillRect(0, 55, 128, 9, SSD1306_BLACK);
  oled.setCursor(2, 56);
  if (((nowMs / 3200) % 2) == 0) {
    oled.print(F("TAP:Next  HOLD:Open"));
  } else {
    WifiMod::WifiState ws = wifiMgr.state();
    if (ws == WifiMod::WIFI_STATE_CONNECTED && wifiMgr.cachedIp()[0]) {
      oled.printf("IP:%s", wifiMgr.cachedIp());
    } else if (ws == WifiMod::WIFI_STATE_RECONNECTING || ws == WifiMod::WIFI_STATE_CONNECTING || ws == WifiMod::WIFI_STATE_SCANNING) {
      oled.print(F("WiFi:RECONNECTING.."));
    } else if (ws == WifiMod::WIFI_STATE_AP_PORTAL) {
      oled.print(F("AP:192.168.4.1"));
    } else {
      oled.print(F("WiFi:OFFLINE"));
    }
  }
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

const char* gamesModeLabel(uint8_t idx) {
  switch (idx) {
    case 0: return "1P Solo Arcade (11)";
    case 1: return "2P Versus Duel (8)";
    case 2: return "Championship & Mods";
    case 3: return "Boss Arena (3 Boss)";
    case 4: return "Records & Stats";
    case 5: return "Challenge Contracts";
    default: return "< Back";
  }
}

// Physical Zero-Heap OLED Records & Statistics Screen (3 Pages; 100% Offline!)
void drawRecordsScreen(const TouchEvents& ev, uint32_t nowMs) {
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(1);
  oled.setCursor(2, 1);  oled.print(F("RECORDS & STATS"));
  oled.setCursor(104, 1); oled.printf("%u/3", (unsigned)(recordsPage + 1));
  oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

  if (recordsPage == 0) {
    EvolutionMod::EvolutionSnapshot es = evolution.snapshot();
    ProgressionMod::ProgressionSnapshot pg = progression.snapshot();
    const ProgressionMod::ProgressionBlob& raw = progression.rawData();
    BossMod::BossSnapshot bs = boss.snapshot();
    oled.setCursor(2, 13); oled.printf("%s L%u (%luXP)", EvolutionMod::stageName(es.stage), (unsigned)es.level, (unsigned long)es.totalXp);
    oled.setCursor(2, 23); oled.printf("Games:%u  Wins:%u", (unsigned)raw.gamesCompleted, (unsigned)raw.gamesWon);
    oled.setCursor(2, 33); oled.printf("Boss:%u/3 W:%u x%u", (unsigned)bs.clearedCount, (unsigned)bs.totalWins, (unsigned)bs.bestCombo);
    oled.setCursor(2, 43); oled.printf("Ach:%u/%u Foc:%u", (unsigned)pg.unlockedCount, (unsigned)ProgressionMod::ACH_COUNT, (unsigned)raw.focusCompleted);
  } else if (recordsPage == 1) {
    oled.setCursor(2, 13); oled.printf("Flappy:%-4d Dino:%d", games.highScore(GAME_FLAPPY), games.highScore(GAME_DINO));
    oled.setCursor(2, 23); oled.printf("Pong  :%-4d Snak:%d", games.highScore(GAME_PONG), games.highScore(GAME_SNAKE));
    oled.setCursor(2, 33); oled.printf("Break :%-4d Spac:%d", games.highScore(GAME_BREAKOUT), games.highScore(GAME_SPACE));
    oled.setCursor(2, 43); oled.printf("Cuddles: %lu", (unsigned long)petCuddles);
  } else {
    int rx = games.highScore(GAME_REACTION);
    oled.setCursor(2, 13); oled.printf("Meteor:%-4d DJ  :%d", games.highScore(GAME_METEOR), games.highScore(GAME_DJ_BEAT));
    oled.setCursor(2, 23); oled.printf("Tennis:%-4d Mem :%d", games.highScore(GAME_TENNIS_1P), games.highScore(GAME_MEMORY));
    oled.setCursor(2, 33);
    if (rx < 9999) oled.printf("Reflex Best: %d ms", rx);
    else           oled.print(F("Reflex Best: --"));
    oled.setCursor(2, 43); oled.printf("Title: %s", BossMod::rankTitleForMask(boss.snapshot().defeatedMask));
  }

  oled.drawFastHLine(0, 53, 128, SSD1306_WHITE);
  oled.setCursor(2, 55); oled.print(F("G4:Page  G5:Back"));
  drawAppExitBar(oled, ev);
  oled.display();
  (void)nowMs;
}
const char* gamesMenuLabel(uint8_t idx)   { return (idx < GAME_COUNT)   ? gameTitle((GameId)idx)     : "< Back"; }
const char* games2PMenuLabel(uint8_t idx) { return (idx < GAME2P_COUNT) ? game2PTitle((Game2PId)idx) : "< Back"; }
const char* scenesMenuLabel(uint8_t idx)  { return (idx < SCENE_COUNT - 1) ? sceneName((ActivityScene)(idx + 1)) : "< Back"; }
const char* toolsMenuLabel(uint8_t idx)  { return (idx < TOOL_COUNT) ? toolTitle((ToolId)idx) : "< Back"; }

const char* settingsMenuLabel(uint8_t idx) {
  switch (idx) {
    case 0: return sound.isMuted() ? "Sound: OFF" : "Sound: ON";
    case 1: return settingAutoMood ? "AutoMood: ON" : "AutoMood: OFF";
    case 2: return settingDimMode  ? "Dim Screen: ON" : "Dim Screen: OFF";
    case 3:
      return (life.mode() == LifeMod::LIFE_OFF)
        ? "Auto Life: PAUSED"
        : ((life.mode() == LifeMod::LIFE_CALM) ? "Auto Life: CALM" : "Auto Life: LIVELY");
    case 4: return "Smart Desk Mode";
    case 5: return "Hardware Diag";
    case 6: return "Reset High Scores";
    case 7: return "Reset Progress";
    default: return "< Back";
  }
}

// Phase 24: Read-only 16-point Fresh Progression Validator + Preserved Config Check
__attribute__((noinline)) ProgressionResetMod::FreshResetAudit auditFreshProgressionState(bool verbose) {
  ProgressionResetMod::FreshResetAudit a{};
  EvolutionMod::EvolutionSnapshot es = evolution.snapshot();
  LegacyMod::LegacySnapshot       ls = legacy.snapshot();
  WorldMod::WorldSnapshot         ws = world.snapshot();
  BossMod::BossSnapshot           bs = boss.snapshot();
  ArcadeMod::ArcadeSnapshot       as = arcade.snapshot();
  GhostMod::GhostSnapshot         gs = ghost.snapshot();
  TimelineMod::TimelineSnapshot   ts = timeline.snapshot();
  DimensionMod::DimensionSnapshot ds = dimensions.snapshot();
  ContractMod::ContractSnapshot   cs = contracts.snapshot();
  ConstellationMod::ConstellationSnapshot ks = constellation.snapshot();
  HighlightMod::HighlightSummary  hs = highlights.summary();
  CustomMod::FormSnapshot         fs = custom.formSnapshot();

  bool hsClean = (petCuddles == 0);
  for (uint8_t i = 0; i < ProgressionResetMod::GAME_HS_COUNT; i++) {
    int expected = (i == ProgressionResetMod::GAME_REACTION_IDX) ? ProgressionResetMod::REACTION_DEFAULT_MS : 0;
    if (games.highScore((GameId)i) != expected) hsClean = false;
  }

  bool checks[16] = {
    // 0: Evolution (Baby Bot, Lvl 1, XP 0, no ascension/path/milestones)
    (es.stage == EvolutionMod::EVO_BABY && es.level == 1 && es.totalXp == 0 &&
     es.ascension == EvolutionMod::ASC_NONE && es.path == EvolutionMod::PATH_NONE &&
     es.ascMilestones == 0),
    // 1: Personality (default Playful, zeroed habit memory)
    (personality.active() == PersonalityMod::PERS_PLAYFUL &&
     personality.memory().rareCount == 0 && personality.memory().returnCount == 0 &&
     personality.memory().lastGameId == 0xFF && personality.memory().lastBossId == 0xFF),
    // 2: Achievements & Daily Missions (0/14 ach, 0/56 tiers, 0/3 msn done)
    (progression.unlockedCount() == 0 && progression.totalTiersUnlocked() == 0 &&
     progression.missionsCompletedCount() == 0 && progression.rawData().gamesCompleted == 0),
    // 3: Bond & Resonance (Lv1 / 0 pts, 0 resonance, 0 synergies)
    (ls.bondLevel == LegacyMod::BOND_NEW && ls.bondPoints == 0 &&
     ls.resonanceRank == LegacyMod::RES_NONE && ls.resSources == 0 && ls.synergyCount == 0),
    // 4: Legacy Story & Museum (0/5 stories, 0/18 exhibits)
    (ls.storiesUnlocked == 0 && ls.exhibitsUnlocked == 0),
    // 5: Living World (Cozy Meadow, 0 visited, 0 secrets, 0 events discovered)
    (ws.currentArea == WorldMod::AREA_COZY_MEADOW && ws.visitedMask == 0 &&
     ws.discoveryCount == 0 && ws.totalVisits == 0 && ws.totalInteractions == 0 &&
     ws.eventDiscMask == 0),
    // 6: Secret Dimensions (all 4 locked, 0 discovered, 0 completed)
    (ds.discoveredCount == 0 && ds.completedCount == 0 && ds.eligibleMask == 0 && ds.totalPoints == 0),
    // 7: Memory Timeline & Postcards (0 memories, 0 postcards)
    (ts.memoryCount == 0 && ts.permanentCount == 0 && ts.postcardCount == 0 && ts.postcardMask == 0),
    // 8: Boss Battles (0/3 cleared, 0 wins, 0 attempts)
    (bs.clearedCount == 0 && bs.totalWins == 0 && bs.totalAttempts == 0 && !bs.endingUnlocked),
    // 9: Arcade Championships, Modifiers & Secret Vault (all zero/locked)
    (as.cupsCompleted == 0 && as.bestScore3R == 0 && as.bestScore5R == 0 &&
     !as.secretUnlocked && as.selectedMod == ArcadeMod::MOD_NONE),
    // 10: High Scores & Cuddles ("mini_agent" selective progression keys)
    hsClean,
    // 11: Ghost Rival (0 ghosts, 0 wins/runs)
    (gs.recordsSet == 0 && gs.totalGhostWins == 0 && gs.totalGhostRuns == 0),
    // 12: Arcade Challenge Contracts (0 done, 0 master, fresh active board)
    (cs.totalCompleted == 0 && cs.masterCleared == 0 && cs.activeCount == ContractMod::CONTRACT_SLOTS),
    // 13: Constellation (0 stars unlocked, 0 branches, starting root node only)
    (ks.unlockedCount == 0 && ks.unlockedMask == 0 && ks.choiceAction == 0 &&
     ks.choiceSpirit == 0 && !ks.polarisActive),
    // 14: Customization & Alternate Forms (default appearance, Classic Form only)
    (custom.theme() == CustomMod::THEME_CLASSIC && custom.accessory() == CustomMod::ACC_NONE &&
     custom.eyeStyle() == CustomMod::EYE_CLASSIC && fs.activeForm == CustomMod::FORM_STANDARD &&
     fs.unlockedMask == 0x01U && !fs.rareAccVariant && fs.switchCount == 0),
    // 15: Highlight Replay (0 highlights)
    (hs.count == 0 && hs.readyCount == 0 && hs.pinnedCount == 0)
  };

  for (uint8_t i = 0; i < 16; i++) {
    if (checks[i]) {
      a.passedMask |= (uint16_t)(1U << i);
      a.passedCount++;
    }
  }

  // Verify preserved device/config/creative studio systems remain intact
  bool wifiSavedOk = (wifiMgr.savedCount() > 0);
  bool fsOk        = studioFsOk;
  a.preservedOk    = nvsInitOk && wifiSavedOk && fsOk;
  a.allOk          = (a.passedCount == 16) && a.preservedOk;

  if (verbose) {
    Serial.printf("[RESET-AUDIT] fresh=%u/16 (mask=0x%04X) preserved=%s (nvs=%d wifiSaved=%u fs=%d px=%u mus=%u mail=%u cal=%u seq=%u) ALL=%s\n",
                  (unsigned)a.passedCount, (unsigned)a.passedMask,
                  a.preservedOk ? "OK" : "WARN",
                  nvsInitOk ? 1 : 0, (unsigned)wifiMgr.savedCount(), fsOk ? 1 : 0,
                  (unsigned)pixelShop.usedSlotCount(), (unsigned)musicStudio.customCount(),
                  (unsigned)mailCal.mailCount(), (unsigned)mailCal.calCount(),
                  (unsigned)deskSeq.usedCount(),
                  a.allOk ? "PASS" : "CHECK");
  }
  return a;
}

// Phase 24: Confirmed, Interruption-Safe, Repeatable Fresh Progression Reset
// Resets ONLY player-earned progression; NEVER touches Wi-Fi, BLE, device settings,
// diagnostics, recovery, backup snapshots, or LittleFS creative studio files!
__attribute__((noinline)) bool executeFreshProgressionReset(uint32_t nowMs) {
  Serial.println(F("[RESET-PROG] Executing confirmed Fresh Progression Reset..."));

  // 1. Write schema-valid virgin progression records to all 16 progression NVS targets
  uint8_t written = ProgressionResetMod::writeFreshProgressionToNvs(prefs, nvsInitOk);

  // 2. Reload all in-memory progression state cleanly in exact dependency order
  petCuddles = 0;
  games.resetHighScores();

  evolution.begin();
  personality.begin();
  personality.setEvolutionContext((uint8_t)evolution.stage(), evolution.level());
  eyes.setEmotion(personality.profile().defaultHomeEmotion);

  progression.begin(&evolution, &personality);
  boss.begin(&sound, &evolution, &personality, &progression);
  world.begin(&sound, &evolution, &personality, &progression, &boss);
  arcade.begin(&sound, &evolution, &personality, &progression, &boss, &world);
  ghost.begin(&personality);

  // Zero cached signals before reloading customization & forms so unlock locks apply cleanly
  custom.setIdentitySignals(0, 0, 0, 0, 0);
  custom.setFormSignals(false, 0, 0, 0, 0, 0, 0);
  custom.begin(&evolution, &personality);

  timeline.begin();
  highlights.begin();

  legacy.begin(&evolution, &personality, &progression, &boss, &world, &arcade);
  legacy.setGhost(&ghost);

  {
    DimensionMod::DimensionModule::Refs dimRefs;
    dimRefs.evo      = &evolution;
    dimRefs.legacy   = &legacy;
    dimRefs.world    = &world;
    dimRefs.prog     = &progression;
    dimRefs.boss     = &boss;
    dimRefs.arcade   = &arcade;
    dimRefs.timeline = &timeline;
    dimRefs.sfx      = &sound;
    dimensions.begin(dimRefs);
  }
  contracts.begin(&evolution, &timeline, &sound);
  {
    ConstellationMod::ConstellationModule::Refs cRefs;
    cRefs.evo       = &evolution;
    cRefs.legacy    = &legacy;
    cRefs.prog      = &progression;
    cRefs.boss      = &boss;
    cRefs.arcade    = &arcade;
    cRefs.world     = &world;
    cRefs.dims      = &dimensions;
    cRefs.custom    = &custom;
    cRefs.timeline  = &timeline;
    cRefs.contracts = &contracts;
    cRefs.sfx       = &sound;
    constellation.begin(cRefs);
  }

  // Persist freshly seeded daily missions & fresh 3-slot contract board immediately (reboot-safe!)
  flushAllModules(nowMs);

  // 3. Validate every progression subsystem + preserved config/Wi-Fi/LittleFS
  ProgressionResetMod::FreshResetAudit audit = auditFreshProgressionState(true);
  bool ok = (written == ProgressionResetMod::RESET_TARGET_COUNT) && audit.allOk;

  activeMainAnim = ANIM_EMOTION;
  eyes.setScene(SCENE_NONE);
  eyes.setEmotion(EMO_HAPPY);
  personality.setCaption("Fresh Start!", nowMs, 3000UL);
  sound.play(ok ? SFX_WIN : SFX_SAD);

  Serial.printf("[RESET-PROG] %s written=%u/%u fresh=%u/16 preserved=%s\n",
                ok ? "CONFIRMED" : "INCOMPLETE",
                (unsigned)written, (unsigned)ProgressionResetMod::RESET_TARGET_COUNT,
                (unsigned)audit.passedCount, audit.preservedOk ? "OK" : "WARN");
  return ok;
}

__attribute__((noinline)) void handleResetProgSerialCmd(const String& cmd) {
  String arg = (cmd.length() > 10) ? cmd.substring(10) : "verify";
  arg.trim();
  uint32_t now = millis();
  if (arg == "stage") {
    uint32_t tok = progResetConfirm.stage(now, esp_random());
    Serial.printf("[RESET-PROG] STAGED token=%lu (30s TTL) - run 'resetprog confirm %lu' to reset player progression\n",
                  (unsigned long)tok, (unsigned long)tok);
  } else if (arg == "cancel") {
    progResetConfirm.cancel();
    if (appState == STATE_PROGRESSION_RESET_CONFIRM) enterState(STATE_SETTINGS_MENU, 7);
    Serial.println(F("[RESET-PROG] CANCELLED"));
  } else if (arg.startsWith("confirm ")) {
    String tokStr = arg.substring(8); tokStr.trim();
    uint32_t tok = (uint32_t)tokStr.toInt();
    if (!progResetConfirm.validateAndConsume(tok, now)) {
      Serial.println(F("[RESET-PROG] REJECTED: invalid or expired confirmation token"));
    } else {
      executeFreshProgressionReset(now);
    }
  } else {
    auditFreshProgressionState(true);
  }
}

LifeMod::LifeContext buildLifeContext(uint32_t nowMs) {
  LifeMod::LifeContext c;
  BatteryMod::BatteryState bs = battery.state();
  EvolutionMod::EvolutionSnapshot es = evolution.snapshot();
  LegacyMod::LegacySnapshot ls = legacy.snapshot();
  WorldMod::WorldSnapshot ws = world.snapshot();
  ArcadeMod::ArcadeSnapshot as = arcade.snapshot();
  BossMod::BossSnapshot bossS = boss.snapshot();

  c.inPetHome       = (appState == STATE_PET);
  c.userInputActive = physicalHeldNow || (lastPhysicalInputMs != 0 && (uint32_t)(nowMs - lastPhysicalInputMs) < 1500UL);
  c.inGameOrBoss    = (appState == STATE_GAME_PLAY) || (appState == STATE_GAME_2P_PLAY) ||
                      (appState == STATE_BOSS && boss.inCombat()) ||
                      (appState == STATE_BACKUP_CONFIRM) ||
                      (appState == STATE_PROGRESSION_RESET_CONFIRM);
  c.screenLocked    = settingLocked;
  c.quickSleep      = quickSleepMode;
  c.secretActive    = custom.isSecretActive();
  c.lowBattery      = (bs == BatteryMod::BATT_LOW_WARNING);
  c.criticalBattery = (bs == BatteryMod::BATT_CRITICAL_SHUTDOWN);
  c.wifiOnline      = wifiMgr.isOnline();
  c.bleOnline       = music.isConnected();
  c.lateNight       = isLateNightHour();

  c.personality      = (uint8_t)personality.active();
  c.evoStage         = (uint8_t)es.stage;
  c.ascRank          = (uint8_t)es.ascension;
  c.evoPath          = (uint8_t)es.path;
  c.bondLevel        = (uint8_t)ls.bondLevel;
  c.resonanceRank    = (uint8_t)ls.resonanceRank;
  c.synergyMask      = ls.synergyMask;

  c.worldArea        = (uint8_t)ws.currentArea;
  c.storyMask        = legacy.rawData().storyMask;
  c.worldSecrets     = ws.discoveryCount;
  c.exhibitsUnlocked = ls.exhibitsUnlocked;
  c.tiersUnlocked    = progression.totalTiersUnlocked();
  c.cupsCompleted    = as.cupsCompleted;
  c.bossesCleared    = bossS.clearedCount;
  c.ghostWins        = ghost.snapshot().totalGhostWins;
  c.returnCount      = personality.memory().returnCount;
  c.idleDurationMs   = (lastPhysicalInputMs == 0) ? nowMs : (uint32_t)(nowMs - lastPhysicalInputMs);
  return c;
}

void scanI2CAndInitOLED() {
  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
  Wire.setClock(400000);
  uint8_t foundAddr = OLED_ADDR_PRIMARY;
  bool foundAck = false;
  for (uint8_t addr : {OLED_ADDR_PRIMARY, OLED_ADDR_SECONDARY}) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) { foundAddr = addr; foundAck = true; break; }
  }
  oledI2cAddr = foundAddr;
  oledInitOk  = oled.begin(SSD1306_SWITCHCAPVCC, foundAddr) && foundAck;
  if (!oledInitOk) Serial.println(F("[ERR] SSD1306 init failed!"));
  else { applyContrast(); oled.clearDisplay(); oled.display(); }
}

// ============================================================================
// Serial CLI
// ============================================================================
void printStatus() {
  WifiMod::WifiStatusInfo wi = wifiMgr.getInfo();
  EvolutionMod::EvolutionSnapshot evo = evolution.snapshot();
  PersonalityMod::PersonalitySnapshot ps = personality.snapshot();
  ProgressionMod::ProgressionSnapshot pg = progression.snapshot();
  CustomMod::CustomizationSnapshot cs = custom.snapshot();
  BossMod::BossSnapshot bs = boss.snapshot();
  WorldMod::WorldSnapshot ws = world.snapshot();
  ArcadeMod::ArcadeSnapshot as = arcade.snapshot();
  Serial.println(F("=== SYSTEM STATUS v2.0.0 ==="));
  Serial.printf("  Heap  : free=%lu maxBlk=%lu minFree=%lu\n",
                (unsigned long)ESP.getFreeHeap(), (unsigned long)ESP.getMaxAllocHeap(),
                (unsigned long)ESP.getMinFreeHeap());
  Serial.printf("  Pins  : SDA=%u SCL=%u TOUCH=%u BUZ=%u BTN=%u(lvl=%d) ADC=%d\n",
                PIN_OLED_SDA, PIN_OLED_SCL, PIN_TOUCH, PIN_BUZZER, PIN_NAV_BTN,
                digitalRead(PIN_NAV_BTN), PIN_BATT_ADC);
  Serial.printf("  WiFi  : %s SSID='%s' IP=%s RSSI=%d dBm (bars=%u, reconn=%u, lastErr=%u)\n",
                WifiMod::stateName(wi.state), wi.activeSsid, wi.ipStr,
                wi.rssi, wi.signalBars, (unsigned)wi.reconnectCount, wi.lastDisconnectReason);
  Serial.print(F("  Saved : "));
  for (uint8_t i = 0; i < wifiMgr.savedCount(); i++) {
    Serial.printf("[%u]%s ", i + 1, wifiMgr.savedSlot(i)->ssid);
  }
  Serial.println();
  Serial.printf("  WebUI : http://%s/ (or http://miniagent.local/) | mDNS=%s(rec=%u) | /wifi\n",
                wi.ipStr, webUI.isMdnsRunning() ? "UP" : "PAUSED", (unsigned)webUI.mdnsRecoveryCount());
  Serial.printf("  Place : %s | Cuddles=%lu\n", deskClock.getPlace().c_str(), (unsigned long)petCuddles);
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
  Serial.printf("  Evo   : %s Lvl=%u XP=%lu (%lu/%lu %u%%) dirty=%d writes=%lu\n",
                EvolutionMod::stageName(evo.stage), (unsigned)evo.level,
                (unsigned long)evo.totalXp, (unsigned long)evo.xpIntoLevel,
                (unsigned long)evo.xpForNextLevel, (unsigned)evo.progressPct,
                evo.dirty ? 1 : 0, (unsigned long)evo.nvsWriteCount);
  Serial.printf("  Pers  : %s | Trait=%s LastG=%s LastB=%s Rare=%u Ret=%u dirty=%d writes=%lu\n",
                PersonalityMod::personalityName(ps.active),
                PersonalityMod::patternName(ps.pattern),
                PersonalityMod::PersonalityModule::shortGameLabel(ps.lastGameId, (personality.memory().lastGameFlags & 1U) != 0),
                PersonalityMod::PersonalityModule::shortBossLabel(ps.lastBossId),
                (unsigned)ps.rareCount, (unsigned)ps.returnCount,
                ps.dirty ? 1 : 0, (unsigned long)ps.nvsWriteCount);
  Serial.printf("  Prog  : Ach=%u/%u Msn=%u/3 day=%lu dirty=%d writes=%lu\n",
                (unsigned)pg.unlockedCount, (unsigned)ProgressionMod::ACH_COUNT, (unsigned)pg.missionsDone,
                (unsigned long)pg.missionDayKey, pg.dirty ? 1 : 0, (unsigned long)pg.nvsWriteCount);
  Serial.printf("  Cust  : Thm=%s Acc=%s Eye=%s Ani=%d Sec=%d Cat=%s Frq=%s dirty=%d writes=%lu\n",
                CustomMod::themeName(cs.theme), CustomMod::accessoryName(cs.accessory),
                CustomMod::eyeStyleName(cs.eyeStyle), cs.animalsEnabled ? 1 : 0,
                cs.secretEventsEnabled ? 1 : 0, CustomMod::idleCategoryName(cs.idleCategory),
                CustomMod::animFreqName(cs.animFreq), cs.dirty ? 1 : 0, (unsigned long)cs.nvsWriteCount);
  Serial.printf("  Boss  : %s cleared=%u/3 wins=%u att=%u combo=x%u ending=%d dirty=%d writes=%lu\n",
                BossMod::rankTitleForMask(bs.defeatedMask), (unsigned)bs.clearedCount,
                (unsigned)bs.totalWins, (unsigned)bs.totalAttempts, (unsigned)bs.bestCombo,
                bs.endingUnlocked ? 1 : 0, bs.dirty ? 1 : 0, (unsigned long)bs.nvsWriteCount);
  Serial.printf("  World : '%s' unl=%u/5 vis=%u/5 sec=%u/5 visits=%u inter=%u dirty=%d writes=%lu\n",
                WorldMod::areaName(ws.currentArea), (unsigned)ws.unlockedCount,
                (unsigned)WorldMod::countAreaBits(ws.visitedMask), (unsigned)ws.discoveryCount,
                (unsigned)ws.totalVisits, (unsigned)ws.totalInteractions,
                ws.dirty ? 1 : 0, (unsigned long)ws.nvsWriteCount);
  Serial.printf("  Arcade: Rank='%s' 3R=%u 5R=%u cups=%u mod=%s secret=%d(m=%u) chal=%d dirty=%d writes=%lu\n",
                ArcadeMod::tournamentRankTitle(max(as.bestScore3R, as.bestScore5R)),
                (unsigned)as.bestScore3R, (unsigned)as.bestScore5R, (unsigned)as.cupsCompleted,
                ArcadeMod::modifierName(as.selectedMod), as.secretUnlocked ? 1 : 0,
                (unsigned)as.secretDiscoverMask, as.challengeDone ? 1 : 0,
                as.dirty ? 1 : 0, (unsigned long)as.nvsWriteCount);
  Serial.printf("  Lyrics: [%u/%u] '%s' (cues=%u, active=%s, fb=%d, style=%s) | State=%d\n",
                (unsigned)lyrics.currentSampleIndex(), (unsigned)lyrics.playlistCount(),
                lyrics.metadata().title, lyrics.cueCount(),
                lyrics.shouldActivate() ? "YES" : "NO",
                lyrics.isEmergencyFallback() ? 1 : 0,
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

// Phase 22 Creative Studio Serial CLI helpers — strictly `__attribute__((noinline))`
// with bounded 128-byte streaming chunks so `processSerialLine()` NEVER bloats `loopTask` stack!
__attribute__((noinline)) void runStudioPxTest(uint32_t now) {
  uint8_t ch[StudioMod::PX_CHUNK_BYTES];
  uint32_t crc = 2166136261UL;
  for (uint8_t c = 0; c < StudioMod::PX_CHUNKS_PER_FRAME; c++) {
    for (uint16_t i = 0; i < StudioMod::PX_CHUNK_BYTES; i++) {
      uint16_t off = (uint16_t)(c * StudioMod::PX_CHUNK_BYTES + i);
      ch[i] = ((off / 16U) & 1U) ? 0xAA : 0x55;
    }
    crc = StudioMod::fnv1aUpdate(crc, ch, sizeof(ch));
  }
  StudioMod::PixelTransferMeta m{};
  m.slot = 0; m.profileId = 0; m.width = 128; m.height = 64; m.totalBytes = 1024; m.expectedCrc = crc;
  strncpy(m.name, "CheckerTest", StudioMod::PX_NAME_MAX - 1);
  uint32_t xid = 0;
  auto eStart = pixelShop.startTransfer(m, now, &xid);
  bool chunksOk = (eStart == StudioMod::PX_OK);
  for (uint8_t c = 0; c < StudioMod::PX_CHUNKS_PER_FRAME && chunksOk; c++) {
    for (uint16_t i = 0; i < StudioMod::PX_CHUNK_BYTES; i++) {
      uint16_t off = (uint16_t)(c * StudioMod::PX_CHUNK_BYTES + i);
      ch[i] = ((off / 16U) & 1U) ? 0xAA : 0x55;
    }
    chunksOk = (pixelShop.writeChunk(xid, c, ch, StudioMod::PX_CHUNK_BYTES, now) == StudioMod::PX_OK);
  }
  auto eDone = chunksOk ? pixelShop.completeTransfer(xid, now) : StudioMod::PX_ERR_CHUNK_ORDER;
  auto eShow = pixelShop.showSlot(0, true);
  bool disp  = pixelShop.isDisplaying();
  pixelShop.dismissDisplay();
  char buf[512];
  int len = pixelShop.formatStatusJson(buf, sizeof(buf));
  Serial.printf("[ST-PX] start=%s chunks=%d done=%s show=%s disp=%d jsonLen=%d trunc=%s\n%s\n",
                StudioMod::pixelErrorName(eStart), chunksOk ? 1 : 0,
                StudioMod::pixelErrorName(eDone), StudioMod::pixelErrorName(eShow),
                disp ? 1 : 0, len, (len < 0 || (size_t)len >= sizeof(buf)) ? "YES" : "NO", buf);
}

__attribute__((noinline)) void runStudioSelftest() {
  // Non-destructive on-chip test of ALL 7 Phase 22 pure C++17 engines (compact stack!)
  StudioMod::PixelTransferSession ps{}; uint32_t xseq = 0;
  StudioMod::PixelTransferMeta badSz{ 0, 0, 128, 64, 2048, 0, "Big" };
  bool pxBad = (StudioMod::beginTransferState(ps, badSz, xseq, 100UL) == StudioMod::PX_ERR_OVERSIZED);
  uint8_t ch[StudioMod::PX_CHUNK_BYTES]; memset(ch, 0x3C, sizeof(ch));
  uint32_t goodCrc = 2166136261UL;
  for (uint8_t i = 0; i < 8; i++) goodCrc = StudioMod::fnv1aUpdate(goodCrc, ch, sizeof(ch));
  StudioMod::PixelTransferMeta okM{ 0, 0, 128, 64, 1024, goodCrc, "Ok" };
  bool pxOk = (StudioMod::beginTransferState(ps, okM, xseq, 100UL) == StudioMod::PX_OK) &&
              (StudioMod::acceptTransferChunkState(ps, xseq, 2, ch, 128, 110UL) == StudioMod::PX_ERR_CHUNK_ORDER) &&
              (StudioMod::finalizeTransferState(ps, xseq, 120UL) == StudioMod::PX_ERR_INCOMPLETE);
  StudioMod::beginTransferState(ps, okM, xseq, 200UL);
  for (uint8_t i = 0; i < 8; i++) StudioMod::acceptTransferChunkState(ps, xseq, i, ch, 128, 210UL + i);
  bool pxDone = (StudioMod::finalizeTransferState(ps, xseq, 250UL) == StudioMod::PX_OK);

  StudioMod::MelodyTrack mBad{}; mBad.tempoBpm = 120; mBad.noteCount = 1; mBad.notes[0] = { 50, 2, 0 };
  StudioMod::MelodyTrack mOk{};  mOk.tempoBpm = 120;  mOk.noteCount = 1;  mOk.notes[0] = { 440, 2, 0 };
  bool musOk = (!StudioMod::validateMelodyTrack(mBad)) && StudioMod::validateMelodyTrack(mOk);

  bool mailOk = StudioMod::validateTextStrict("Hi", StudioMod::MAIL_TEXT_MAX) &&
                !StudioMod::validateTextStrict("", StudioMod::MAIL_TEXT_MAX) &&
                !StudioMod::validateTextStrict("Bad\"Quote", StudioMod::MAIL_TEXT_MAX);
  bool calOk  = StudioMod::isValidCalendarDate(2028, 2, 29) &&
                !StudioMod::isValidCalendarDate(2026, 2, 29) &&
                !StudioMod::isValidCalendarDate(2026, 4, 31);

  StudioMod::KnowledgeHistory kh{};
  uint8_t k1 = StudioMod::pickRandomKnowledgeCard(kh, 2, 7);
  uint8_t k2 = StudioMod::pickRandomKnowledgeCard(kh, 2, 7);
  bool knowOk = (k1 != 0xFF && k2 != 0xFF && k1 != k2 && !StudioMod::isValidKnowledgeCard(99));

  StudioMod::PairingState pst{};
  StudioMod::generatePairingTokenInState(pst, 0x12345678UL, 0x9ABCDEF0UL, 1000UL);
  bool pairOk = StudioMod::isPairingTokenValidNow(pst, 2000UL) &&
                !StudioMod::isPairingTokenValidNow(pst, 1000UL + StudioMod::PAIR_TOKEN_TTL_MS + 1UL);

  StudioMod::DeskSequence sq{}; sq.stepCount = 2;
  sq.steps[0] = { StudioMod::SEQ_ACT_SCENE, 2 };
  sq.steps[1] = { StudioMod::SEQ_ACT_PIXEL_SHOW, 0 };
  bool seqOk = (StudioMod::validateDeskSequence(sq) == StudioMod::SEQ_ERR_CONFLICTING);

  bool allOk = pxBad && pxOk && pxDone && musOk && mailOk && calOk && knowOk && pairOk && seqOk;
  Serial.printf("[STUDIO-SELFTEST] px=%d mus=%d mail=%d cal=%d know=%d pair=%d seq=%d -> %s\n",
                (pxBad && pxOk && pxDone), musOk, mailOk, calOk, knowOk, pairOk, seqOk,
                allOk ? "ALL_PASS" : "FAIL");
}

struct ActiveCalReminder {
  bool     active  = false;
  uint32_t eventId = 0;
  uint32_t startMs = 0;
  uint8_t  hour    = 255;
  uint8_t  minute  = 0;
  char     title[StudioMod::CAL_TITLE_MAX] = {};
};
ActiveCalReminder activeCalRem;

static void drawCalReminderCard(Adafruit_SSD1306& d, uint32_t nowMs) {
  const ActiveCalReminder& r = activeCalRem;
  d.fillRect(4, 11, 120, 44, SSD1306_BLACK);
  d.drawRect(4, 11, 120, 44, SSD1306_WHITE);
  d.fillRect(5, 12, 118, 10, SSD1306_WHITE);
  d.setTextSize(1);
  d.setTextColor(SSD1306_BLACK);
  d.setCursor(8, 13);
  if (r.hour <= 23) {
    d.printf("REMINDER %02u:%02u", (unsigned)r.hour, (unsigned)r.minute);
  } else {
    d.print(F("CALENDAR REMINDER"));
  }
  d.setTextColor(SSD1306_WHITE);
  d.setCursor(8, 26);
  char line[20];
  strncpy(line, r.title, 19); line[19] = '\0';
  d.print(line);
  if (((nowMs / 400UL) & 1U) == 0U) {
    d.setCursor(8, 42);
    d.print(F("TAP / BTN: DISMISS"));
  }
}

static void triggerCalReminderAlert(const StudioMod::CalendarEvent& ev, uint32_t nowMs) {
  activeCalRem.active  = true;
  activeCalRem.eventId = ev.id;
  activeCalRem.startMs = nowMs;
  activeCalRem.hour    = ev.hour;
  activeCalRem.minute  = ev.minute;
  memset(activeCalRem.title, 0, sizeof(activeCalRem.title));
  strncpy(activeCalRem.title, ev.title, StudioMod::CAL_TITLE_MAX - 1);
  if (!sound.isMuted() && !sound.isActive()) {
    sound.play(SFX_HAPPY);
  }
  Serial.printf("[CAL-REM] Physical alert fired: id=%lu '%s' (%02u:%02u) muted=%d\n",
                (unsigned long)ev.id, activeCalRem.title,
                (unsigned)ev.hour, (unsigned)ev.minute, sound.isMuted() ? 1 : 0);
}

__attribute__((noinline)) void handleStudioSerialCmd(const String& cmd) {
  String arg = (cmd.length() > 7) ? cmd.substring(7) : "status";
  arg.trim(); arg.toLowerCase();
  uint32_t now = millis();
  if (arg == "pxtest") {
    runStudioPxTest(now);
  } else if (arg == "selftest") {
    runStudioSelftest();
  } else if (arg == "mtest") {
    StudioMod::MelodyTrack tr{};
    strncpy(tr.name, "DeskTune", sizeof(tr.name) - 1);
    tr.tempoBpm = 140; tr.noteCount = 4;
    tr.notes[0] = {523, 2, 1}; tr.notes[1] = {659, 2, 1};
    tr.notes[2] = {784, 2, 1}; tr.notes[3] = {1047, 4, 0};
    bool saved   = musicStudio.saveCustom(0, tr);
    bool blkGame = !musicStudio.playCustom(0, true, false, false, now);
    bool blkSfx  = !musicStudio.playCustom(0, false, true, false, now);
    bool played  = musicStudio.playCustom(0, false, false, sound.isMuted(), now);
    bool wasPlay = musicStudio.isPlaying();
    musicStudio.stop(true);
    bool stopped = !musicStudio.isPlaying();
    char buf[512];
    int len = musicStudio.formatStatusJson(buf, sizeof(buf));
    Serial.printf("[ST-MUS] save=%d blkGame=%d blkSfx=%d play=%d/%d stop=%d jsonLen=%d trunc=%s\n%s\n",
                  saved, blkGame, blkSfx, played, wasPlay, stopped,
                  len, (len < 0 || (size_t)len >= sizeof(buf)) ? "YES" : "NO", buf);
  } else if (arg == "mailtest") {
    uint32_t id1 = 0, id2 = 0;
    bool add1 = mailCal.addMessage("Phone", "Hello DeskBuddy!", 0, now, &id1);
    bool dup  = !mailCal.addMessage("Phone", "Hello DeskBuddy!", 0, now + 1000UL, nullptr);
    bool bad  = !mailCal.addMessage("Phone", "", 0, now, nullptr);
    bool ack  = (id1 > 0) ? mailCal.markRead(id1, true) : false;
    bool add2 = mailCal.addMessage("Web", "Temp Note", 0, now + 2000UL, &id2);
    bool del2 = (id2 > 0) ? mailCal.deleteMessage(id2) : false;
    char buf[768];
    int len = mailCal.formatMailboxJson(buf, sizeof(buf), 0, 4);
    Serial.printf("[ST-MAIL] add=%d(id=%lu) dupBlk=%d badRej=%d ack=%d del=%d jsonLen=%d trunc=%s\n%s\n",
                  add1, (unsigned long)id1, dup, bad, ack, del2,
                  len, (len < 0 || (size_t)len >= sizeof(buf)) ? "YES" : "NO", buf);
  } else if (arg == "caltest") {
    uint32_t cid = 0;
    bool badD = !mailCal.addEvent(2026, 2, 30, "Impossible", "", true, nullptr);
    bool okE  = mailCal.addEvent(2026, 12, 30, "Phase 22 Ship", "Studio backend ready", true, &cid);
    bool comp = (cid > 0) ? mailCal.setCompleted(cid, true) : false;
    char buf[768];
    int len = mailCal.formatCalendarJson(buf, sizeof(buf), 0, 4);
    Serial.printf("[ST-CAL] badDateRej=%d add=%d(id=%lu) comp=%d clkOk=%d jsonLen=%d trunc=%s\n%s\n",
                  badD, okE, (unsigned long)cid, comp, mailCal.isClockReliable() ? 1 : 0,
                  len, (len < 0 || (size_t)len >= sizeof(buf)) ? "YES" : "NO", buf);
  } else if (arg == "knowtest") {
    uint8_t c1 = knowPair.nextRandomCard(0);
    uint8_t c2 = knowPair.nextRandomCard(0);
    char buf1[320], bufBad[128];
    int l1 = knowPair.formatCardJson(buf1, sizeof(buf1), (int32_t)c1);
    int lb = knowPair.formatCardJson(bufBad, sizeof(bufBad), 99);
    Serial.printf("[ST-KNOW] c1=%u c2=%u diff=%d l1=%d trunc=%s bad=%s\n%s\n",
                  (unsigned)c1, (unsigned)c2, (c1 != c2) ? 1 : 0, l1,
                  (l1 < 0 || (size_t)l1 >= sizeof(buf1)) ? "YES" : "NO", bufBad, buf1);
    (void)lb;
  } else if (arg == "pairtest") {
    knowPair.generateToken(now);
    char buf[320];
    int len = knowPair.formatPairingJson(buf, sizeof(buf), wifiMgr.getInfo().ipStr, now);
    bool noCred = (strstr(buf, "WIFI:") == nullptr) && (strstr(buf, "pass") == nullptr) &&
                  (strstr(buf, "/pair?t=") != nullptr);
    char tokCopy[StudioMod::PAIR_TOKEN_LEN + 1];
    strncpy(tokCopy, knowPair.pairingState().token, StudioMod::PAIR_TOKEN_LEN);
    tokCopy[StudioMod::PAIR_TOKEN_LEN] = '\0';
    bool badRej = !knowPair.pairWithToken("BADTOKEN", "Test", now, nullptr);
    uint32_t sid = 0;
    bool okPair = knowPair.pairWithToken(tokCopy, "Phone", now, &sid);
    bool repRej = !knowPair.pairWithToken(tokCopy, "Replay", now, nullptr);
    knowPair.revoke(false);
    Serial.printf("[ST-PAIR] credSafe=%d badRej=%d paired=%d(sid=%lu) replayRej=%d jsonLen=%d trunc=%s\n%s\n",
                  noCred, badRej, okPair, (unsigned long)sid, repRej,
                  len, (len < 0 || (size_t)len >= sizeof(buf)) ? "YES" : "NO", buf);
  } else if (arg == "calremtest") {
    uint32_t cid = 0;
    bool added = mailCal.addEvent(2025, 1, 1, "DeskBuddy Bell", "Phase 25 Test", true, &cid, 0, 0);
    mailCal.service(now + 6000UL);
    StudioMod::CalendarEvent remEv{};
    bool fired1 = mailCal.pollNextPhysicalReminder(remEv);
    if (fired1) triggerCalReminderAlert(remEv, now);
    bool fired2 = mailCal.pollNextPhysicalReminder(remEv);
    if (cid > 0) mailCal.deleteEvent(cid);
    Serial.printf("[ST-CALREM] add=%d(id=%lu) clkOk=%d fired1=%d dupBlocked=%d active=%d\n",
                  added, (unsigned long)cid, mailCal.isClockReliable() ? 1 : 0,
                  fired1 ? 1 : 0, (!fired2) ? 1 : 0, activeCalRem.active ? 1 : 0);
  } else if (arg == "mailrwtest") {
    uint32_t mid = 0;
    bool add = mailCal.addMessage("QA", "Phase25 Unread Test", 0, now, &mid);
    uint8_t u0 = mailCal.unreadCount();
    bool r1  = (mid > 0) && mailCal.setReadState(mid, true, true);
    uint8_t u1 = mailCal.unreadCount();
    bool r2  = (mid > 0) && mailCal.setReadState(mid, false, false);
    uint8_t u2 = mailCal.unreadCount();
    bool del = (mid > 0) && mailCal.deleteMessage(mid);
    Serial.printf("[ST-MAILRW] add=%d(id=%lu) u0=%u read=%d(u1=%u) unread=%d(u2=%u) del=%d\n",
                  add, (unsigned long)mid, (unsigned)u0, r1, (unsigned)u1, r2, (unsigned)u2, del);
  } else if (arg.startsWith("seqrun ")) {
    uint8_t sl = (uint8_t)arg.substring(7).toInt();
    const char* why = nullptr;
    auto st = deskSeq.executeSlot(sl, &why);
    const auto& rep = deskSeq.lastReport();
    Serial.printf("[ST-SEQRUN] slot=%u st=%s done=%u/%u failStep=%u why=%s\n",
                  (unsigned)sl, StudioMod::seqExecStatusName(st),
                  (unsigned)rep.stepsDone, (unsigned)rep.stepsTotal, (unsigned)rep.failedStep,
                  (why && why[0]) ? why : "none");
  } else if (arg == "seqtest") {
    StudioMod::DeskSequence good{};
    strncpy(good.name, "FocusStart", StudioMod::SEQ_NAME_MAX - 1);
    good.stepCount = 2;
    good.steps[0] = { StudioMod::SEQ_ACT_DESK_PROFILE, 0 };
    good.steps[1] = { StudioMod::SEQ_ACT_OLED_DIM, 0 };
    auto stSave = deskSeq.saveSequence(0, good);
    StudioMod::DeskSequence conf{};
    conf.stepCount = 2;
    conf.steps[0] = { StudioMod::SEQ_ACT_OLED_DIM, 0 };
    conf.steps[1] = { StudioMod::SEQ_ACT_OLED_DIM, 1 };
    bool confRej = (deskSeq.saveSequence(1, conf) == StudioMod::SEQ_ERR_CONFLICTING);
    deskSeq.setReentrancyGuardForTest(true);
    bool cycRej = (deskSeq.executeSlot(0) == StudioMod::SEQ_ERR_CIRCULAR);
    deskSeq.setReentrancyGuardForTest(false);
    uint32_t savedPhys = lastPhysicalInputMs;
    lastPhysicalInputMs = now;
    const char* why409 = nullptr;
    bool c409 = (deskSeq.executeSlot(0, &why409) == StudioMod::SEQ_ERR_CONFLICT_409);
    lastPhysicalInputMs = savedPhys;
    char buf[512];
    int len = deskSeq.formatStatusJson(buf, sizeof(buf));
    Serial.printf("[ST-SEQ] save=%s confRej=%d cycRej=%d http409=%d jsonLen=%d trunc=%s\n%s\n",
                  StudioMod::seqExecStatusName(stSave), confRej, cycRej, c409,
                  len, (len < 0 || (size_t)len >= sizeof(buf)) ? "YES" : "NO", buf);
  } else {
    size_t tot = studioFsOk ? LittleFS.totalBytes() : 0;
    size_t usr = studioFsOk ? LittleFS.usedBytes()  : 0;
    Serial.printf("[STUDIO] LittleFS=%s used=%u/%u B | px=%u/4 mus=%u/4 mail=%u/8(unr=%u) cal=%u/10 seq=%u/4 pairSess=%u/4\n",
                  studioFsOk ? "OK" : "FAIL", (unsigned)usr, (unsigned)tot,
                  (unsigned)pixelShop.usedSlotCount(), (unsigned)musicStudio.customCount(),
                  (unsigned)mailCal.mailCount(), (unsigned)mailCal.unreadCount(),
                  (unsigned)mailCal.calCount(), (unsigned)deskSeq.usedCount(), (unsigned)knowPair.activeSessionCount());
    char pBuf[512];
    pixelShop.formatStatusJson(pBuf, sizeof(pBuf));
    Serial.printf("[ST-PX-JSON] %s\n", pBuf);
  }
}

void processSerialLine(const String& cmd) {
  if (cmd == "btn")      { navBtn.injectShortPress(); return; }
  if (cmd == "btnhold")  { navBtn.injectHold800();    return; }
  if (cmd == "hold800")  { touch.injectHold800();     return; }
  if (cmd == "sleep")    { setQuickSleep(!quickSleepMode); return; }
  if (cmd == "lock")     { settingLocked = !settingLocked; Serial.printf("[LOCK] %d\n", settingLocked ? 1 : 0); return; }
  if (cmd.startsWith("tempo ")) { applyTempoBpm((uint16_t)cmd.substring(6).toInt()); return; }
  if (cmd.startsWith("fav "))   { Serial.println(onWebFav((uint8_t)cmd.substring(4).toInt())); return; }
  if (cmd.startsWith("game1p ")) { Serial.println(onWebGame(false, (uint8_t)cmd.substring(7).toInt())); return; }
  if (cmd.startsWith("game2p ")) { Serial.println(onWebGame(true,  (uint8_t)cmd.substring(7).toInt())); return; }
  if (cmd.startsWith("tool "))   { onWebTool(cmd.substring(5).c_str()); return; }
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
    if (lyrics.pushLiveLine("Live", cmd.substring(6).c_str())) {
      if (appState != STATE_LYRICS) enterState(STATE_LYRICS);
    } else if (appState == STATE_LYRICS) {
      enterState(STATE_PET);
    }
    return;
  }
  if (cmd.startsWith("sample ")) {
    String arg = cmd.substring(7);
    arg.trim();
    bool okDigits = (arg.length() > 0);
    for (size_t i = 0; i < arg.length(); i++) {
      if (arg[i] < '0' || arg[i] > '9') { okDigits = false; break; }
    }
    int32_t idx = okDigits ? arg.toInt() : -1;
    if (!okDigits || !Lyrics::isValidPlaylistIndex(idx)) {
      Serial.printf("[LYRICS] Rejected invalid sample '%s' (valid: 0..%u) | kept idx=%u state=%d\n",
                    arg.c_str(), (unsigned)(Lyrics::SAMPLE_PLAYLIST_COUNT - 1),
                    (unsigned)lyrics.currentSampleIndex(), (int)appState);
      return;
    }
    if (lyrics.loadSampleTrackStrict(idx)) {
      applyTempoBpm(lyrics.tempoBpm());
      evolution.awardEvent(EvolutionMod::XP_EVT_LYRICS_TRACK, millis());
      if (appState != STATE_LYRICS) enterState(STATE_LYRICS);
    }
    return;
  }
  if (cmd.startsWith("lrc ")) {
    String sub = cmd.substring(4);
    sub.trim(); sub.toLowerCase();
    if (sub == "next") {
      lyrics.nextSampleTrack();
      applyTempoBpm(lyrics.tempoBpm());
      if (appState != STATE_LYRICS) enterState(STATE_LYRICS);
      Serial.printf("[LRC-CLI] next -> idx=%u '%s' state=%d\n",
                    (unsigned)lyrics.currentSampleIndex(), lyrics.metadata().title, (int)appState);
    } else if (sub == "prev") {
      lyrics.prevSampleTrack();
      applyTempoBpm(lyrics.tempoBpm());
      if (appState != STATE_LYRICS) enterState(STATE_LYRICS);
      Serial.printf("[LRC-CLI] prev -> idx=%u '%s' state=%d\n",
                    (unsigned)lyrics.currentSampleIndex(), lyrics.metadata().title, (int)appState);
    } else if (sub == "rand") {
      lyrics.randomSampleTrack();
      applyTempoBpm(lyrics.tempoBpm());
      if (appState != STATE_LYRICS) enterState(STATE_LYRICS);
      Serial.printf("[LRC-CLI] rand -> idx=%u '%s' state=%d\n",
                    (unsigned)lyrics.currentSampleIndex(), lyrics.metadata().title, (int)appState);
    } else if (sub == "testnull") {
      bool ok = lyrics.loadTrackLrc("NullTest", "Diag", nullptr, 0);
      if (!ok && appState == STATE_LYRICS) enterState(STATE_PET);
      Serial.printf("[LRC-CLI] testnull -> ok=%d fb=%d keptIdx=%u count=%u state=%d\n",
                    ok ? 1 : 0, lyrics.isEmergencyFallback() ? 1 : 0,
                    (unsigned)lyrics.currentSampleIndex(), (unsigned)lyrics.playlistCount(), (int)appState);
    } else if (sub == "testempty") {
      bool ok = lyrics.loadTrackLrc("EmptyTest", "Diag", "", 0);
      if (!ok && appState == STATE_LYRICS) enterState(STATE_PET);
      Serial.printf("[LRC-CLI] testempty -> ok=%d fb=%d keptIdx=%u count=%u state=%d\n",
                    ok ? 1 : 0, lyrics.isEmergencyFallback() ? 1 : 0,
                    (unsigned)lyrics.currentSampleIndex(), (unsigned)lyrics.playlistCount(), (int)appState);
    } else {
      Serial.println(F("[LRC-CLI] Use: lrc next|prev|rand|testnull|testempty"));
    }
    return;
  }
  if (cmd == "evo" || cmd.startsWith("evo ")) {
    String arg = (cmd.length() > 4) ? cmd.substring(4) : "status";
    arg.trim(); arg.toLowerCase();
    if (arg == "ui") {
      enterState(STATE_EVOLUTION);
    } else if (arg == "json") {
      char buf[WebCompanion::EVO_JSON_BUF_SIZE];
      int len = webUI.formatEvolutionJson(buf, sizeof(buf));
      bool trunc = (len < 0) || ((size_t)len >= sizeof(buf));
      Serial.printf("[EVO-JSON] buf=%u len=%d truncated=%s\n%s\n",
                    (unsigned)sizeof(buf), len, trunc ? "YES" : "NO", buf);
    } else if (arg.startsWith("path ")) {
      String pv = arg.substring(5); pv.trim();
      int32_t pid = -1;
      if      (pv == "0" || pv == "none" || pv == "unbound") pid = 0;
      else if (pv == "1" || pv == "guardian")                pid = 1;
      else if (pv == "2" || pv == "explorer")                pid = 2;
      else if (pv == "3" || pv == "champion")                pid = 3;
      else if (pv == "4" || pv == "dreamer")                 pid = 4;
      bool ok = evolution.setPathStrict(pid, millis(), false);
      if (ok) legacy.refreshNow(millis());
      Serial.printf("[EVO-CLI] path(%s) -> %s (active=%s switches=%u)\n",
                    pv.c_str(), ok ? "OK" : "REJECTED/CD",
                    EvolutionMod::pathName(evolution.path()),
                    (unsigned)evolution.snapshot().pathSwitches);
    } else if (arg == "save") {
      bool wrote = evolution.flushIfDirty(millis());
      EvolutionMod::EvolutionSnapshot s = evolution.snapshot();
      Serial.printf("[EVO-CLI] save -> %s (dirty=%d writes=%lu)\n",
                    wrote ? "WROTE" : "SKIPPED (clean)", s.dirty ? 1 : 0, (unsigned long)s.nvsWriteCount);
    } else if (arg.startsWith("xp ")) {
      long amt = arg.substring(3).toInt();
      if (amt > 0) { evolution.awardXp((uint32_t)amt, "SerialTest", millis()); legacy.refreshNow(millis()); }
      else Serial.println(F("[EVO-CLI] Invalid XP amount"));
    } else if (arg.startsWith("evt ")) {
      String ek = arg.substring(4); ek.trim();
      if      (ek == "tap")    evolution.awardEvent(EvolutionMod::XP_EVT_PET_TAP, millis());
      else if (ek == "cuddle") evolution.awardEvent(EvolutionMod::XP_EVT_CUDDLE, millis());
      else if (ek == "game")   evolution.awardEvent(EvolutionMod::XP_EVT_GAME_PLAYED, millis());
      else if (ek == "lyrics") evolution.awardEvent(EvolutionMod::XP_EVT_LYRICS_TRACK, millis());
      else if (ek == "tool")   evolution.awardEvent(EvolutionMod::XP_EVT_TOOL_USE, millis());
      else Serial.println(F("[EVO-CLI] Use: evo evt tap|cuddle|game|lyrics|tool"));
    } else {
      legacy.refreshNow(millis());
      EvolutionMod::EvolutionSnapshot s = evolution.snapshot();
      Serial.printf("[EVO-CLI] stage=%s asc=%s(%u/10) path=%s lvl=%u totalXp=%lu into=%lu/%lu (%u%%) dirty=%d writes=%lu\n",
                    EvolutionMod::stageName(s.stage), EvolutionMod::ascensionName(s.ascension),
                    (unsigned)s.ascMilestones, EvolutionMod::pathName(s.path),
                    (unsigned)s.level, (unsigned long)s.totalXp,
                    (unsigned long)s.xpIntoLevel, (unsigned long)s.xpForNextLevel,
                    (unsigned)s.progressPct, s.dirty ? 1 : 0, (unsigned long)s.nvsWriteCount);
    }
    return;
  }
  if (cmd == "pers" || cmd.startsWith("pers ")) {
    String arg = (cmd.length() > 5) ? cmd.substring(5) : "status";
    arg.trim(); arg.toLowerCase();
    if (arg == "ui") {
      enterState(STATE_PERSONALITY);
    } else if (arg == "save") {
      bool wrote = personality.flushIfDirty(millis());
      PersonalityMod::PersonalitySnapshot ps = personality.snapshot();
      Serial.printf("[PERS-CLI] save -> %s (active=%s dirty=%d writes=%lu)\n",
                    wrote ? "WROTE" : "SKIPPED (clean)",
                    PersonalityMod::personalityName(ps.active),
                    ps.dirty ? 1 : 0, (unsigned long)ps.nvsWriteCount);
    } else if (arg.startsWith("set ")) {
      String v = arg.substring(4); v.trim();
      int32_t idx = -1;
      if      (v == "0" || v == "playful")     idx = (int32_t)PersonalityMod::PERS_PLAYFUL;
      else if (v == "1" || v == "focused")     idx = (int32_t)PersonalityMod::PERS_FOCUSED;
      else if (v == "2" || v == "sleepy")      idx = (int32_t)PersonalityMod::PERS_SLEEPY;
      else if (v == "3" || v == "competitive") idx = (int32_t)PersonalityMod::PERS_COMPETITIVE;
      if (!personality.setPersonalityStrict(idx, millis())) {
        Serial.printf("[PERS-CLI] Rejected invalid '%s' (valid: 0..3 or playful|focused|sleepy|competitive)\n", v.c_str());
      }
    } else if (arg == "ai") {
      PersonalityMod::PersonalitySnapshot ps = personality.snapshot();
      const PersonalityMod::PersonalityMemoryBlob& m = personality.memory();
      Serial.printf("[PERS-AI] %s trait=%s lastG=%s(w=%d) lastB=%s streak=%u rare=%u ret=%u dirty=%d writes=%lu\n",
                    PersonalityMod::personalityName(ps.active),
                    PersonalityMod::patternName(ps.pattern),
                    PersonalityMod::PersonalityModule::shortGameLabel(m.lastGameId, (m.lastGameFlags & 1U) != 0),
                    (m.lastGameFlags & 2U) ? 1 : 0,
                    PersonalityMod::PersonalityModule::shortBossLabel(m.lastBossId),
                    (unsigned)m.winStreak, (unsigned)m.rareCount, (unsigned)m.returnCount,
                    ps.dirty ? 1 : 0, (unsigned long)ps.nvsWriteCount);
    } else if (arg == "return") {
      PersonalityMod::PersonalityReaction r = personality.testTriggerReturn(3600UL, millis());
      Serial.printf("[PERS-AI] return -> emo=%s rarity=%s line='%s'\n",
                    emotionName(r.emotion), PersonalityMod::rarityName(r.rarity), r.line);
    } else if (arg == "rare") {
      PersonalityMod::PersonalityReaction r = personality.testTriggerRare(millis());
      personality.setCaption(r.line, millis(), 3000UL);
      Serial.printf("[PERS-AI] rare -> emo=%s rarity=%s line='%s'\n",
                    emotionName(r.emotion), PersonalityMod::rarityName(r.rarity), r.line);
    } else if (arg.startsWith("react ")) {
      String rk = arg.substring(6); rk.trim();
      PersonalityMod::PersonalityContext ctx = PersonalityMod::PCTX_IDLE_TICK;
      if      (rk == "win")         ctx = PersonalityMod::PCTX_GAME_WIN;
      else if (rk == "lose")        ctx = PersonalityMod::PCTX_GAME_LOSE;
      else if (rk == "highscore")   ctx = PersonalityMod::PCTX_GAME_HIGHSCORE;
      else if (rk == "enter")       ctx = PersonalityMod::PCTX_GAME_ENTER;
      else if (rk == "focus_start") ctx = PersonalityMod::PCTX_FOCUS_START;
      else if (rk == "focus_done")  ctx = PersonalityMod::PCTX_FOCUS_DONE;
      else if (rk == "home")        ctx = PersonalityMod::PCTX_RETURN_HOME;
      else if (rk == "tap")         ctx = PersonalityMod::PCTX_USER_TAP;
      PersonalityMod::PersonalityReaction r = personality.react(ctx, millis(), isLateNightHour());
      Serial.printf("[PERS-CLI] react(%s) [%s] -> emo=%s scene=%s preferScene=%d hold=%u tag='%s'\n",
                    rk.c_str(), PersonalityMod::personalityName(personality.active()),
                    emotionName(r.emotion), sceneName(r.scene),
                    r.preferScene ? 1 : 0, (unsigned)r.holdMs, r.tag);
    } else {
      PersonalityMod::PersonalitySnapshot ps = personality.snapshot();
      PersonalityMod::PersonalityProfile pf  = personality.profile();
      Serial.printf("[PERS-CLI] active=%s (%s) cadence=%u%% subtle=%d dirty=%d writes=%lu\n",
                    PersonalityMod::personalityName(ps.active),
                    PersonalityMod::personalityDesc(ps.active),
                    (unsigned)pf.idleCadenceScalePct, pf.subtleFeedback ? 1 : 0,
                    ps.dirty ? 1 : 0, (unsigned long)ps.nvsWriteCount);
    }
    return;
  }
  if (cmd == "prog" || cmd.startsWith("prog ")) {
    String arg = (cmd.length() > 5) ? cmd.substring(5) : "status";
    arg.trim(); arg.toLowerCase();
    if (arg == "ach") {
      enterState(STATE_ACHIEVEMENTS);
    } else if (arg == "msn") {
      enterState(STATE_MISSIONS);
    } else if (arg == "save") {
      bool wrote = progression.flushIfDirty(millis());
      ProgressionMod::ProgressionSnapshot pg = progression.snapshot();
      Serial.printf("[PROG-CLI] save -> %s (ach=%u/%u msn=%u/3 dirty=%d writes=%lu)\n",
                    wrote ? "WROTE" : "SKIPPED (clean)",
                    (unsigned)pg.unlockedCount, (unsigned)ProgressionMod::ACH_COUNT,
                    (unsigned)pg.missionsDone,
                    pg.dirty ? 1 : 0, (unsigned long)pg.nvsWriteCount);
    } else if (arg == "json") {
      char buf[WebCompanion::PROGRESSION_JSON_BUF_SIZE];
      int len = webUI.formatProgressionJson(buf, sizeof(buf));
      bool trunc = (len < 0) || ((size_t)len >= sizeof(buf));
      Serial.printf("[PROG-JSON] buf=%u len=%d truncated=%s\n%s\n",
                    (unsigned)sizeof(buf), len, trunc ? "YES" : "NO", buf);
    } else if (arg.startsWith("sim ")) {
      String sk = arg.substring(4); sk.trim();
      uint32_t now = millis();
      if      (sk == "win")       progression.onGameCompleted(false, 0, true, false, false, now, false);
      else if (sk == "modwin")    progression.onGameCompleted(false, 0, true, false, false, now, true);
      else if (sk == "highscore") progression.onGameCompleted(false, 1, true, true, false, now, false);
      else if (sk == "lose")      progression.onGameCompleted(false, 2, false, false, false, now, false);
      else if (sk == "reflex")    progression.onGameCompleted(false, (uint8_t)GAME_REACTION, true, false, true, now, false);
      else if (sk == "focus")     progression.onFocusSessionCompleted(now);
      else if (sk == "tap")       progression.onPetInteraction(now);
      else if (sk == "winter")    progression.onWinterSceneDiscovered(now, true);
      else if (sk == "secret")    progression.onSecretEventWitnessed(now);
      else if (sk == "boss")      progression.onBossDefeated(0, false, now);
      else if (sk == "cup")       progression.onTournamentCompleted(now);
      else if (sk == "evo")       progression.onEvolutionStageTransition(EvolutionMod::EVO_BUDDY, now);
      else if (sk == "badtime")   progression.testApplyCalendarDay(19700101UL, false, now);
      else if (sk.startsWith("tool "))  progression.onToolUsed((uint8_t)sk.substring(5).toInt(), now);
      else if (sk.startsWith("feat "))  progression.onFeatureUsed((ProgressionMod::FeatureCat)sk.substring(5).toInt(), now);
      else if (sk.startsWith("day "))   progression.testApplyCalendarDay((uint32_t)sk.substring(4).toInt(), true, now);
      else if (sk.startsWith("night ")) {
        uint32_t dk = (uint32_t)sk.substring(6).toInt();
        progression.testNightOwlAt(dk, 23, true, now);
      } else {
        Serial.println(F("[PROG-CLI] sim: win|modwin|highscore|lose|reflex|focus|tap|winter|secret|boss|cup|evo|badtime|tool <id>|feat <id>|day <YYYYMMDD>|night <YYYYMMDD>"));
      }
    } else if (arg == "tiers") {
      ProgressionMod::ProgressionSnapshot pg = progression.snapshot();
      Serial.printf("[PROG-TIERS] tiers=%u/%u plat=%u/%u mastery=%u%%\n",
                    (unsigned)pg.tiersUnlocked, (unsigned)ProgressionMod::TOTAL_MASTERY_TIERS,
                    (unsigned)pg.platinumCount, (unsigned)ProgressionMod::ACH_COUNT,
                    (unsigned)pg.masteryPct);
      for (uint8_t i = 0; i < ProgressionMod::ACH_COUNT; i++) {
        const ProgressionMod::AchievementDef& d = ProgressionMod::ACHIEVEMENT_DEFS[i];
        ProgressionMod::AchievementProgressView pv = progression.progressView((ProgressionMod::AchievementId)i);
        Serial.printf("  #%02u %-14s tier=%-8s cur=%3u/%-3u pct=%3u%% th=[%u,%u,%u,%u]\n",
                      (unsigned)i, d.name, ProgressionMod::tierName(pv.tier),
                      (unsigned)pv.current, (unsigned)pv.nextTarget, (unsigned)pv.overallPct,
                      (unsigned)d.thresholds[0], (unsigned)d.thresholds[1],
                      (unsigned)d.thresholds[2], (unsigned)d.thresholds[3]);
      }
    } else {
      ProgressionMod::ProgressionSnapshot pg = progression.snapshot();
      const ProgressionMod::ProgressionBlob& raw = progression.rawData();
      Serial.printf("[PROG-CLI] ach=%u/%u tiers=%u/%u plat=%u mastery=%u%% msn=%u/3 day=%lu games=%u wins=%u focus=%u night=%u feat=%u exp=%u dirty=%d writes=%lu\n",
                    (unsigned)pg.unlockedCount, (unsigned)ProgressionMod::ACH_COUNT,
                    (unsigned)pg.tiersUnlocked, (unsigned)ProgressionMod::TOTAL_MASTERY_TIERS,
                    (unsigned)pg.platinumCount, (unsigned)pg.masteryPct,
                    (unsigned)pg.missionsDone,
                    (unsigned long)pg.missionDayKey,
                    (unsigned)raw.gamesCompleted, (unsigned)raw.gamesWon,
                    (unsigned)raw.focusCompleted, (unsigned)raw.nightOwlDays,
                    (unsigned)ProgressionMod::popcount32(raw.featuresMask),
                    (unsigned)ProgressionMod::popcount32(raw.explorerMask),
                    pg.dirty ? 1 : 0, (unsigned long)pg.nvsWriteCount);
    }
    return;
  }
  if (cmd == "cust" || cmd.startsWith("cust ")) {
    String arg = (cmd.length() > 5) ? cmd.substring(5) : "status";
    arg.trim(); arg.toLowerCase();
    uint32_t now = millis();
    if (arg == "ui") {
      enterState(STATE_CUSTOMIZE);
    } else if (arg == "save") {
      bool wrote = custom.flushIfDirty(now);
      CustomMod::CustomizationSnapshot cs = custom.snapshot();
      Serial.printf("[CUST-CLI] save -> %s (dirty=%d writes=%lu)\n",
                    wrote ? "WROTE" : "SKIPPED (clean)", cs.dirty ? 1 : 0, (unsigned long)cs.nvsWriteCount);
    } else if (arg == "json") {
      char buf[WebCompanion::CUSTOM_JSON_BUF_SIZE];
      int len = webUI.formatCustomJson(buf, sizeof(buf));
      bool trunc = (len < 0) || ((size_t)len >= sizeof(buf));
      Serial.printf("[CUST-JSON] buf=%u len=%d truncated=%s\n%s\n",
                    (unsigned)sizeof(buf), len, trunc ? "YES" : "NO", buf);
    } else if (arg.startsWith("thm ")) {
      bool ok = custom.setThemeStrict(arg.substring(4).toInt(), now);
      Serial.printf("[CUST-CLI] thm -> %s (%s)\n", ok ? "OK" : "REJECTED/LOCKED", CustomMod::themeName(custom.theme()));
    } else if (arg.startsWith("acc ")) {
      bool ok = custom.setAccessoryStrict(arg.substring(4).toInt(), now);
      Serial.printf("[CUST-CLI] acc -> %s (%s)\n", ok ? "OK" : "REJECTED/LOCKED", CustomMod::accessoryName(custom.accessory()));
    } else if (arg.startsWith("eye ")) {
      bool ok = custom.setEyeStyleStrict(arg.substring(4).toInt(), now);
      Serial.printf("[CUST-CLI] eye -> %s (%s)\n", ok ? "OK" : "REJECTED/LOCKED", CustomMod::eyeStyleName(custom.eyeStyle()));
    } else if (arg.startsWith("ani ")) {
      custom.setAnimalsEnabled(arg.substring(4).toInt() != 0, now);
      Serial.printf("[CUST-CLI] ani -> %d\n", custom.animalsEnabled() ? 1 : 0);
    } else if (arg.startsWith("sec ")) {
      custom.setSecretEventsEnabled(arg.substring(4).toInt() != 0, now);
      Serial.printf("[CUST-CLI] sec -> %d\n", custom.secretEventsEnabled() ? 1 : 0);
    } else if (arg.startsWith("cat ")) {
      bool ok = custom.setIdleCategoryStrict(arg.substring(4).toInt(), now);
      Serial.printf("[CUST-CLI] cat -> %s (%s)\n", ok ? "OK" : "REJECTED", CustomMod::idleCategoryName(custom.idleCategory()));
    } else if (arg.startsWith("frq ")) {
      bool ok = custom.setAnimFreqStrict(arg.substring(4).toInt(), now);
      Serial.printf("[CUST-CLI] frq -> %s (%s)\n", ok ? "OK" : "REJECTED", CustomMod::animFreqName(custom.animFreq()));
    } else if (arg.startsWith("pre ")) {
      bool ok = custom.applyPresetStrict(arg.substring(4).toInt(), now);
      Serial.printf("[CUST-CLI] pre -> %s (%s)\n", ok ? "OK" : "REJECTED/LOCKED", CustomMod::identityPresetName(custom.presetId()));
    } else if (arg.startsWith("expr ")) {
      bool ok = custom.setExpressionStrict(arg.substring(5).toInt(), now);
      Serial.printf("[CUST-CLI] expr -> %s (%s)\n", ok ? "OK" : "REJECTED/LOCKED", CustomMod::expressionName(custom.preferredExpression()));
    } else if (arg.startsWith("grt ")) {
      bool ok = custom.setGreetingStrict(arg.substring(4).toInt(), now);
      Serial.printf("[CUST-CLI] grt -> %s (%s)\n", ok ? "OK" : "REJECTED/LOCKED", CustomMod::greetingStyleName(custom.greetingStyle()));
    } else if (arg.startsWith("int ")) {
      bool ok = custom.setIntensityStrict(arg.substring(4).toInt(), now);
      Serial.printf("[CUST-CLI] int -> %s (%s)\n", ok ? "OK" : "REJECTED", CustomMod::reactionIntensityName(custom.reactionIntensity()));
    } else if (arg.startsWith("fx ")) {
      bool ok = custom.setAmbientStrict(arg.substring(3).toInt(), now);
      Serial.printf("[CUST-CLI] fx -> %s (%s)\n", ok ? "OK" : "REJECTED/LOCKED", CustomMod::ambientEffectName(custom.ambientEffect()));
    } else if (arg.startsWith("fav ")) {
      bool ok = custom.setFavoriteIdleStrict(arg.substring(4).toInt(), now);
      Serial.printf("[CUST-CLI] fav -> %s (%s)\n", ok ? "OK" : "REJECTED", CustomMod::favoriteIdleName(custom.favoriteIdle()));
    } else {
      CustomMod::CustomizationSnapshot cs = custom.snapshot();
      Serial.printf("[CUST-CLI] pre=%s expr=%s thm=%s acc=%s eye=%s fx=%s grt=%s int=%s fav=%s ani=%d sec=%d cat=%s frq=%s dirty=%d writes=%lu\n",
                    CustomMod::identityPresetName(cs.presetId), CustomMod::expressionName(cs.preferredExpr),
                    CustomMod::themeName(cs.theme), CustomMod::accessoryName(cs.accessory),
                    CustomMod::eyeStyleName(cs.eyeStyle), CustomMod::ambientEffectName(cs.ambientEffect),
                    CustomMod::greetingStyleName(cs.greetingStyle), CustomMod::reactionIntensityName(cs.reactionIntensity),
                    CustomMod::favoriteIdleName(cs.favoriteIdle), cs.animalsEnabled ? 1 : 0,
                    cs.secretEventsEnabled ? 1 : 0, CustomMod::idleCategoryName(cs.idleCategory),
                    CustomMod::animFreqName(cs.animFreq), cs.dirty ? 1 : 0, (unsigned long)cs.nvsWriteCount);
    }
    return;
  }
  if (cmd == "animal" || cmd.startsWith("animal ")) {
    String arg = (cmd.length() > 7) ? cmd.substring(7) : "0";
    arg.trim();
    int32_t idx = arg.toInt();
    if (!AnimalMod::isValidAnimalScene(idx)) {
      Serial.printf("[ANIMAL-CLI] Rejected invalid index '%s' (valid: 0..7)\n", arg.c_str());
      return;
    }
    Serial.printf("[ANIMAL-CLI] Playing #%ld '%s'\n", (long)idx, onWebAnimal((uint8_t)idx));
    return;
  }
  if (cmd.startsWith("secret ")) {
    String arg = cmd.substring(7); arg.trim(); arg.toLowerCase();
    bool safe = (appState == STATE_PET && !quickSleepMode && !wasCuddling);
    if (arg == "dismiss") {
      custom.dismissSecret(millis());
      return;
    }
    bool force = arg.startsWith("force ");
    int id = force ? arg.substring(6).toInt() : arg.toInt();
    bool ok = custom.triggerSecretTest((CustomMod::SecretEventId)id, millis(), safe, force);
    Serial.printf("[SECRET-CLI] trigger(%d, force=%d, safe=%d) -> %s (active=%s cdMs=%lu)\n",
                  id, force ? 1 : 0, safe ? 1 : 0, ok ? "STARTED" : "BLOCKED",
                  CustomMod::secretEventName(custom.activeSecret()),
                  (unsigned long)custom.secretCooldownRemainingMs(millis()));
    return;
  }
  if (cmd == "ghost" || cmd.startsWith("ghost ")) {
    String arg = (cmd.length() > 6) ? cmd.substring(6) : "status";
    arg.trim(); arg.toLowerCase();
    uint32_t now = millis();
    if (arg == "save") {
      bool wrote = ghost.flushIfDirty(now);
      GhostMod::GhostSnapshot gs = ghost.snapshot();
      Serial.printf("[GHOST-CLI] save -> %s (set=%u/%u wins=%u runs=%u streak=%u dirty=%d writes=%lu)\n",
                    wrote ? "WROTE" : "SKIPPED (clean)", (unsigned)gs.recordsSet,
                    (unsigned)GhostMod::GHOST_SLOT_COUNT, (unsigned)gs.totalGhostWins,
                    (unsigned)gs.totalGhostRuns, (unsigned)gs.bestStreak,
                    gs.dirty ? 1 : 0, (unsigned long)gs.nvsWriteCount);
    } else if (arg == "json") {
      char buf[WebCompanion::GHOST_JSON_BUF_SIZE];
      int len = webUI.formatGhostJson(buf, sizeof(buf));
      bool trunc = (len < 0) || ((size_t)len >= sizeof(buf));
      Serial.printf("[GHOST-JSON] buf=%u len=%d truncated=%s\n%s\n",
                    (unsigned)sizeof(buf), len, trunc ? "YES" : "NO", buf);
    } else if (arg == "compat") {
      Serial.printf("[GHOST-COMPAT] Flappy=%d Dino=%d Pong=%d Snake=%d React=%d Tennis=%d Mem=%d\n",
                    GhostMod::isGhostSupportedGame(GAME_FLAPPY) ? 1 : 0,
                    GhostMod::isGhostSupportedGame(GAME_DINO) ? 1 : 0,
                    GhostMod::isGhostSupportedGame(GAME_PONG) ? 1 : 0,
                    GhostMod::isGhostSupportedGame(GAME_SNAKE) ? 1 : 0,
                    GhostMod::isGhostSupportedGame(GAME_REACTION) ? 1 : 0,
                    GhostMod::isGhostSupportedGame(GAME_TENNIS_1P) ? 1 : 0,
                    GhostMod::isGhostSupportedGame(GAME_MEMORY) ? 1 : 0);
    } else if (arg.startsWith("sim ")) {
      // Format: ghost sim <gameId> <score> [mod]
      int sp1 = arg.indexOf(' ', 4);
      int sp2 = (sp1 > 0) ? arg.indexOf(' ', sp1 + 1) : -1;
      int gid = (sp1 > 0) ? arg.substring(4, sp1).toInt() : 0;
      int sc  = (sp1 > 0) ? ((sp2 > 0) ? arg.substring(sp1 + 1, sp2).toInt() : arg.substring(sp1 + 1).toInt()) : 0;
      int mod = (sp2 > 0) ? arg.substring(sp2 + 1).toInt() : 0;
      ghost.beginRun((GameId)gid, (uint8_t)mod, now);
      GhostMod::GhostRunSummary res = ghost.finishRun((GameId)gid, sc, (uint8_t)mod, now + 8000UL);
      Serial.printf("[GHOST-SIM] g=%d sc=%d mod=%d -> sup=%d out=%s delta=%+d banner='%s'\n",
                    gid, sc, mod, res.supported ? 1 : 0, GhostMod::outcomeName(res.outcome),
                    res.delta, res.banner);
    } else {
      GhostMod::GhostSnapshot gs = ghost.snapshot();
      Serial.printf("[GHOST-CLI] set=%u/%u wins=%u runs=%u streak=%u lastOut=%s delta=%+d dirty=%d writes=%lu\n",
                    (unsigned)gs.recordsSet, (unsigned)GhostMod::GHOST_SLOT_COUNT,
                    (unsigned)gs.totalGhostWins, (unsigned)gs.totalGhostRuns,
                    (unsigned)gs.bestStreak, GhostMod::outcomeName((GhostMod::GhostOutcome)gs.lastOutcome),
                    (int)gs.lastDelta, gs.dirty ? 1 : 0, (unsigned long)gs.nvsWriteCount);
    }
    return;
  }
  if (cmd == "legacy" || cmd.startsWith("legacy ")) {
    String arg = (cmd.length() > 7) ? cmd.substring(7) : "status";
    arg.trim(); arg.toLowerCase();
    uint32_t now = millis();
    if (arg == "ui" || arg == "museum") {
      Serial.println(F("[WEB-FIRST] Living Legacy OLED UI removed in Phase 20 — use WebUI/API"));
    } else if (arg == "save") {
      bool wrote = legacy.flushIfDirty(now);
      LegacyMod::LegacySnapshot ls = legacy.snapshot();
      Serial.printf("[LEG-CLI] save -> %s (bond=%s(%u) exh=%u/%u story=%u/%u dirty=%d writes=%lu)\n",
                    wrote ? "WROTE" : "SKIPPED (clean)", LegacyMod::bondLevelName(ls.bondLevel),
                    (unsigned)ls.bondPoints, (unsigned)ls.exhibitsUnlocked, (unsigned)LegacyMod::EXH_COUNT,
                    (unsigned)ls.storiesUnlocked, (unsigned)LegacyMod::STORY_CHAPTER_COUNT,
                    ls.dirty ? 1 : 0, (unsigned long)ls.nvsWriteCount);
    } else if (arg == "json") {
      char buf[WebCompanion::LEGACY_JSON_BUF_SIZE];
      int len = webUI.formatLegacyJson(buf, sizeof(buf));
      bool trunc = (len < 0) || ((size_t)len >= sizeof(buf));
      Serial.printf("[LEG-JSON] buf=%u len=%d truncated=%s\n%s\n",
                    (unsigned)sizeof(buf), len, trunc ? "YES" : "NO", buf);
    } else if (arg == "interact") {
      bool ok = legacy.recordQualityInteraction(now, false);
      Serial.printf("[LEG-CLI] interact -> %s (pts=%u qInt=%u)\n",
                    ok ? "COUNTED" : "COOLDOWN_GUARD",
                    (unsigned)legacy.bondPoints(), (unsigned)legacy.rawData().qualityInteractions);
    } else {
      legacy.refreshNow(now);
      LegacyMod::LegacySnapshot ls = legacy.snapshot();
      Serial.printf("[LEG-CLI] bond='%s'(%u/%u %u%%) res='%s'(%u/16) syn=%u/4 exh=%u/%u story=%u/%u qInt=%u dirty=%d writes=%lu\n",
                    LegacyMod::bondLevelName(ls.bondLevel), (unsigned)ls.bondPoints,
                    (unsigned)ls.nextBondPoints, (unsigned)ls.bondPct,
                    LegacyMod::resonanceName(ls.resonanceRank), (unsigned)ls.resSources,
                    (unsigned)ls.synergyCount,
                    (unsigned)ls.exhibitsUnlocked, (unsigned)LegacyMod::EXH_COUNT,
                    (unsigned)ls.storiesUnlocked, (unsigned)LegacyMod::STORY_CHAPTER_COUNT,
                    (unsigned)legacy.rawData().qualityInteractions,
                    ls.dirty ? 1 : 0, (unsigned long)ls.nvsWriteCount);
    }
    return;
  }
  if (cmd == "cup" || cmd.startsWith("cup ")) {
    String arg = (cmd.length() > 4) ? cmd.substring(4) : "status";
    arg.trim(); arg.toLowerCase();
    uint32_t now = millis();
    if (arg == "ui") {
      arcade.enterHub(); enterState(STATE_CHAMPIONSHIP);
    } else if (arg == "save") {
      bool wrote = arcade.flushIfDirty(now);
      ArcadeMod::ArcadeSnapshot as = arcade.snapshot();
      Serial.printf("[CUP-CLI] save -> %s (3R=%u 5R=%u cups=%u sec=%d dirty=%d writes=%lu)\n",
                    wrote ? "WROTE" : "SKIPPED (clean)", (unsigned)as.bestScore3R,
                    (unsigned)as.bestScore5R, (unsigned)as.cupsCompleted,
                    as.secretUnlocked ? 1 : 0, as.dirty ? 1 : 0, (unsigned long)as.nvsWriteCount);
    } else if (arg == "json") {
      char buf[WebCompanion::ARCADE_JSON_BUF_SIZE];
      int len = webUI.formatArcadeJson(buf, sizeof(buf));
      bool trunc = (len < 0) || ((size_t)len >= sizeof(buf));
      Serial.printf("[ARC-JSON] buf=%u len=%d truncated=%s\n%s\n",
                    (unsigned)sizeof(buf), len, trunc ? "YES" : "NO", buf);
    } else if (arg.startsWith("mod ")) {
      int32_t m = arg.substring(4).toInt();
      bool ok = arcade.setModifierStrict(m, now);
      Serial.printf("[CUP-CLI] mod(%ld) -> %s (%s)\n", (long)m, ok ? "OK" : "REJECTED",
                    ArcadeMod::modifierName(arcade.selectedModifier()));
    } else if (arg.startsWith("start ")) {
      int32_t f = arg.substring(6).toInt();
      bool ok = (f >= 1 && f <= 4) && arcade.startTournament((ArcadeMod::TournamentFormat)f, now);
      if (ok) enterState(STATE_CHAMPIONSHIP);
      Serial.printf("[CUP-CLI] start(%ld) -> %s\n", (long)f, ok ? "STARTED" : "REJECTED");
    } else if (arg.startsWith("sim ")) {
      int raw = arg.substring(4).toInt();
      if (arcade.isTournamentActive()) {
        if (arcade.activeFormat() == ArcadeMod::TOURN_1P_3ROUND || arcade.activeFormat() == ArcadeMod::TOURN_1P_5ROUND) {
          GameId g = arcade.currentRoundGame1P();
          ArcadeMod::GameModifier em = arcade.effectiveModifierForRound(g);
          arcade.onTournament1PRoundFinished(g, raw, raw >= 10, em, now);
        } else if (arcade.activeFormat() == ArcadeMod::TOURN_2P_3ROUND) {
          arcade.onTournament2PRoundFinished((raw >= 1) ? 1 : 2, now);
        } else {
          arcade.onBossRushStageFinished(raw >= 1, now);
        }
      } else {
        Serial.println(F("[CUP-CLI] No active tournament to simulate"));
      }
    } else if (arg == "secret") {
      bool ok = arcade.unlockSecretRoom(now);
      if (ok) { secretRoom.enter(now); enterState(STATE_SECRET_ROOM); }
      Serial.printf("[CUP-CLI] secret -> %s (discMask=%u)\n", ok ? "OPENED" : "LOCKED",
                    (unsigned)arcade.snapshot().secretDiscoverMask);
    } else if (arg == "claim") {
      bool ok = arcade.claimHiddenModChallenge(now);
      Serial.printf("[CUP-CLI] challenge claim -> %s\n", ok ? "CLAIMED +75XP" : "SKIPPED/LOCKED");
    } else if (arg == "compat") {
      Serial.printf("[CUP-COMPAT] Flappy+Rev=%d Pong+Rev=%d React+Spd=%d Pong+OneLife=%d\n",
                    ArcadeMod::isModifierCompatibleWithGame(GAME_FLAPPY, ArcadeMod::MOD_REVERSE) ? 1 : 0,
                    ArcadeMod::isModifierCompatibleWithGame(GAME_PONG, ArcadeMod::MOD_REVERSE) ? 1 : 0,
                    ArcadeMod::isModifierCompatibleWithGame(GAME_REACTION, ArcadeMod::MOD_SPEED) ? 1 : 0,
                    ArcadeMod::isModifierCompatibleWithGame(GAME_PONG, ArcadeMod::MOD_ONE_LIFE) ? 1 : 0);
    } else {
      ArcadeMod::ArcadeSnapshot as = arcade.snapshot();
      Serial.printf("[CUP-CLI] rank=%s 3R=%u 5R=%u brSec=%u cups=%u mod=%s sec=%d(m=%u) chal=%d\n",
                    ArcadeMod::tournamentRankTitle(max(as.bestScore3R, as.bestScore5R)),
                    (unsigned)as.bestScore3R, (unsigned)as.bestScore5R, (unsigned)as.bestBossRushSec,
                    (unsigned)as.cupsCompleted, ArcadeMod::modifierName(as.selectedMod),
                    as.secretUnlocked ? 1 : 0, (unsigned)as.secretDiscoverMask, as.challengeDone ? 1 : 0);
    }
    return;
  }
  if (cmd == "world" || cmd.startsWith("world ")) {
    String arg = (cmd.length() > 6) ? cmd.substring(6) : "status";
    arg.trim(); arg.toLowerCase();
    uint32_t now = millis();
    if (arg == "map") {
      world.enterMap();
      enterState(STATE_WORLD);
    } else if (arg == "evt" || arg.startsWith("evt ")) {
      String sub = (arg.length() > 4) ? arg.substring(4) : "json";
      sub.trim();
      if (sub == "expire") {
        world.expireActiveEvent(now);
        Serial.printf("[WORLD-EVT-CLI] expired -> active=%d\n", (int)world.activeEventId());
      } else if (sub == "roll" || sub.startsWith("roll ")) {
        int32_t fid = (sub.length() > 5) ? sub.substring(5).toInt() : -1;
        bool ok = world.rollNewWorldEvent(now, fid);
        uint8_t aid = world.activeEventId();
        Serial.printf("[WORLD-EVT-CLI] roll(%ld) -> %s active=%d '%s'\n",
                      (long)fid, ok ? "OK" : "INELIGIBLE",
                      (aid < WorldMod::WEVT_COUNT) ? (int)aid : -1,
                      (aid < WorldMod::WEVT_COUNT) ? WorldMod::WORLD_EVENTS[aid].name : "None");
      } else {
        char buf[WebCompanion::WORLD_EVT_JSON_BUF_SIZE];
        int len = webUI.formatWorldEventsJson(buf, sizeof(buf));
        bool trunc = (len < 0) || ((size_t)len >= sizeof(buf));
        Serial.printf("[WORLD-EVT-JSON] buf=%u len=%d truncated=%s\n%s\n",
                      (unsigned)sizeof(buf), len, trunc ? "YES" : "NO", buf);
      }
    } else if (arg == "interact") {
      bool disc = world.interactCurrentArea(now);
      Serial.printf("[WORLD-CLI] interact area='%s' discovered=%d secrets=%u/5\n",
                    WorldMod::areaName(world.currentArea()), disc ? 1 : 0,
                    (unsigned)world.snapshot().discoveryCount);
    } else if (arg == "save") {
      bool wrote = world.flushIfDirty(now);
      WorldMod::WorldSnapshot ws = world.snapshot();
      Serial.printf("[WORLD-CLI] save -> %s (area='%s' sec=%u/5 dirty=%d writes=%lu)\n",
                    wrote ? "WROTE" : "SKIPPED (clean)", WorldMod::areaName(ws.currentArea),
                    (unsigned)ws.discoveryCount, ws.dirty ? 1 : 0, (unsigned long)ws.nvsWriteCount);
    } else if (arg == "json") {
      char buf[WebCompanion::WORLD_JSON_BUF_SIZE];
      int len = webUI.formatWorldJson(buf, sizeof(buf));
      bool trunc = (len < 0) || ((size_t)len >= sizeof(buf));
      Serial.printf("[WORLD-JSON] buf=%u len=%d truncated=%s\n%s\n",
                    (unsigned)sizeof(buf), len, trunc ? "YES" : "NO", buf);
    } else if (arg.startsWith("visit ")) {
      int32_t id = arg.substring(6).toInt();
      bool ok = world.visitAreaStrict(id, now);
      if (ok) enterState(STATE_WORLD);
      Serial.printf("[WORLD-CLI] visit(%ld) -> %s\n", (long)id, ok ? "VISITING" : "REJECTED/LOCKED");
    } else {
      WorldMod::WorldSnapshot ws = world.snapshot();
      Serial.printf("[WORLD-CLI] area='%s' unl=%u/5 vis=%u/5 sec=%u/5 visits=%u inter=%u dirty=%d writes=%lu\n",
                    WorldMod::areaName(ws.currentArea), (unsigned)ws.unlockedCount,
                    (unsigned)WorldMod::countAreaBits(ws.visitedMask), (unsigned)ws.discoveryCount,
                    (unsigned)ws.totalVisits, (unsigned)ws.totalInteractions,
                    ws.dirty ? 1 : 0, (unsigned long)ws.nvsWriteCount);
    }
    return;
  }
  if (cmd == "boss" || cmd.startsWith("boss ")) {
    String arg = (cmd.length() > 5) ? cmd.substring(5) : "status";
    arg.trim(); arg.toLowerCase();
    uint32_t now = millis();
    if (arg == "ui") {
      boss.enterHub();
      enterState(STATE_BOSS);
    } else if (arg == "save") {
      bool wrote = boss.flushIfDirty(now);
      BossMod::BossSnapshot bs = boss.snapshot();
      Serial.printf("[BOSS-CLI] save -> %s (cleared=%u/3 wins=%u dirty=%d writes=%lu)\n",
                    wrote ? "WROTE" : "SKIPPED (clean)", (unsigned)bs.clearedCount,
                    (unsigned)bs.totalWins, bs.dirty ? 1 : 0, (unsigned long)bs.nvsWriteCount);
    } else if (arg == "json") {
      char buf[WebCompanion::BOSS_JSON_BUF_SIZE];
      int len = webUI.formatBossJson(buf, sizeof(buf));
      bool trunc = (len < 0) || ((size_t)len >= sizeof(buf));
      Serial.printf("[BOSS-JSON] buf=%u len=%d truncated=%s\n%s\n",
                    (unsigned)sizeof(buf), len, trunc ? "YES" : "NO", buf);
    } else if (arg.startsWith("start ")) {
      int32_t id = arg.substring(6).toInt();
      bool ok = boss.startBossStrict(id, now);
      if (ok) enterState(STATE_BOSS);
      Serial.printf("[BOSS-CLI] start(%ld) -> %s\n", (long)id, ok ? "STARTED" : "REJECTED/LOCKED");
    } else if (arg.startsWith("win ")) {
      int32_t id = arg.substring(4).toInt();
      bool ok = boss.debugForceVictory(id, now);
      if (ok) enterState(STATE_BOSS);
      Serial.printf("[BOSS-CLI] win(%ld) -> %s\n", (long)id, ok ? "OK" : "REJECTED/LOCKED");
    } else if (arg == "lose") {
      boss.debugForceDefeat(now);
      enterState(STATE_BOSS);
    } else {
      BossMod::BossSnapshot bs = boss.snapshot();
      Serial.printf("[BOSS-CLI] title=%s cleared=%u/3 defMask=%u unlMask=%u wins=%u att=%u combo=x%u dirty=%d writes=%lu\n",
                    BossMod::rankTitleForMask(bs.defeatedMask), (unsigned)bs.clearedCount,
                    (unsigned)bs.defeatedMask, (unsigned)bs.unlockedMask,
                    (unsigned)bs.totalWins, (unsigned)bs.totalAttempts,
                    (unsigned)bs.bestCombo, bs.dirty ? 1 : 0, (unsigned long)bs.nvsWriteCount);
    }
    return;
  }
  if (cmd == "net" || cmd.startsWith("net ")) {
    String arg = (cmd.length() > 4) ? cmd.substring(4) : "status";
    arg.trim(); arg.toLowerCase();
    if (arg == "disc") {
      wifiMgr.forceDisconnectForTest();
    } else if (arg == "off") {
      wifiMgr.setOfflineMode(true);
    } else if (arg == "on") {
      wifiMgr.setOfflineMode(false);
    } else if (arg == "recon") {
      wifiMgr.startPriorityScanAndConnect();
    } else if (arg == "ap") {
      if (wifiMgr.isPortalOpen()) wifiMgr.stopPortal();
      else                        wifiMgr.startPortal(true);
    } else if (arg == "provfail") {
      uint8_t beforeCnt = wifiMgr.savedCount();
      const char* before0 = (beforeCnt > 0 && wifiMgr.savedSlot(0)) ? wifiMgr.savedSlot(0)->ssid : "";
      bool started = wifiMgr.startProvisioningConnect("__ProvFailTest__", "wrongpass12345");
      Serial.printf("[WIFI-PROV-TEST] started=%d savedBefore=%u slot0='%s'\n",
                    started ? 1 : 0, (unsigned)beforeCnt, before0);
    } else if (arg == "ble") {
      Serial.printf("[NET-BLE] %s ('%s')\n", music.isConnected() ? "CONNECTED" : "ADVERTISING", BLE_DEVICE_NAME);
    } else {
      WifiMod::WifiStatusInfo wi = wifiMgr.getInfo();
      Serial.printf("[NET] WiFi=%s SSID='%s' IP=%s RSSI=%d reconn=%u err=%u | mDNS=%s(rec=%u) | BLE=%s | heap=%lu maxBlk=%lu minFree=%lu\n",
                    WifiMod::stateName(wi.state), wi.activeSsid, wi.ipStr, (int)wi.rssi,
                    (unsigned)wi.reconnectCount, (unsigned)wi.lastDisconnectReason,
                    webUI.isMdnsRunning() ? "UP" : "PAUSED", (unsigned)webUI.mdnsRecoveryCount(),
                    music.isConnected() ? "CONNECTED" : "ADVERTISING",
                    (unsigned long)ESP.getFreeHeap(), (unsigned long)ESP.getMaxAllocHeap(),
                    (unsigned long)ESP.getMinFreeHeap());
    }
    return;
  }
  if (cmd.startsWith("gctrl ")) {
    String a = cmd.substring(6); a.trim(); a.toLowerCase();
    bool ok = false;
    const char* msg = onWebGameCtrl(a.c_str(), ok);
    Serial.printf("[GCTRL] %s -> %s (%s)\n", a.c_str(), ok ? "OK" : "REJECTED", msg);
    return;
  }
  if (cmd == "conflict") {
    const char* rDisrupt = checkWebRemoteAllowed(false);
    const char* rInGame  = checkWebRemoteAllowed(true);
    Serial.printf("[CONFLICT] disrupt=%s | inGameCtrl=%s | paused=%d | state=%d\n",
                  rDisrupt ? rDisrupt : "ALLOW(200)",
                  rInGame  ? rInGame  : "ALLOW(200)",
                  isWebGamePaused() ? 1 : 0, (int)appState);
    return;
  }
  if (cmd == "life" || cmd.startsWith("life ")) {
    String arg = (cmd.length() > 5) ? cmd.substring(5) : "status";
    arg.trim(); arg.toLowerCase();
    uint32_t now = millis();
    if (arg == "json") {
      char buf[WebCompanion::LIFE_JSON_BUF_SIZE];
      int len = webUI.formatLifeJson(buf, sizeof(buf));
      bool trunc = (len < 0) || ((size_t)len >= sizeof(buf));
      Serial.printf("[LIFE-JSON] buf=%u len=%d truncated=%s\n%s\n",
                    (unsigned)sizeof(buf), len, trunc ? "YES" : "NO", buf);
    } else if (arg.startsWith("mode ")) {
      String mv = arg.substring(5); mv.trim();
      int32_t m = -1;
      if      (mv == "0" || mv == "off" || mv == "paused") m = 0;
      else if (mv == "1" || mv == "calm")                  m = 1;
      else if (mv == "2" || mv == "lively")                m = 2;
      bool ok = life.setModeStrict(m, now);
      Serial.printf("[LIFE-CLI] mode(%s) -> %s (active=%s)\n",
                    mv.c_str(), ok ? "OK" : "REJECTED", LifeMod::lifeModeName(life.mode()));
    } else if (arg.startsWith("quiet ")) {
      bool q = (arg.substring(6).toInt() != 0);
      life.setQuietAudio(q);
      Serial.printf("[LIFE-CLI] quiet -> %d\n", life.quietAudio() ? 1 : 0);
    } else if (arg == "nudge" || arg.startsWith("nudge ")) {
      int32_t fk = (arg.length() > 6) ? arg.substring(6).toInt() : -1;
      bool ok = life.triggerSafeNudge(buildLifeContext(now), now, fk);
      Serial.printf("[LIFE-CLI] nudge(%ld) -> %s state=%s evt=%s detail='%s'\n",
                    (long)fk, ok ? "STARTED" : "BLOCKED_BY_GUARD",
                    LifeMod::lifeStateName(life.state()),
                    life.isActiveAct() ? LifeMod::autoEventName(life.activeKind()) : "None",
                    life.activeDetail());
    } else {
      LifeMod::LifeContext lc = buildLifeContext(now);
      Serial.printf("[LIFE-CLI] mode=%s quiet=%d state=%s active=%d evt=%s total=%u seen=0x%x lowB=%d inGame=%d\n",
                    LifeMod::lifeModeName(life.mode()), life.quietAudio() ? 1 : 0,
                    LifeMod::lifeStateName(life.state()), life.isActiveAct() ? 1 : 0,
                    life.isActiveAct() ? LifeMod::autoEventName(life.activeKind()) : "None",
                    (unsigned)life.totalActs(), (unsigned)life.seenMask(),
                    lc.lowBattery ? 1 : 0, lc.inGameOrBoss ? 1 : 0);
    }
    return;
  }
  if (cmd == "desk" || cmd.startsWith("desk ")) {
    String arg = (cmd.length() > 5) ? cmd.substring(5) : "status";
    arg.trim(); arg.toLowerCase();
    uint32_t now = millis();
    if (arg == "ui") {
      smartDeskUI.enter();
      enterState(STATE_SMART_DESK);
    } else if (arg.startsWith("profile ")) {
      String pv = arg.substring(8); pv.trim();
      int32_t id = -1;
      if      (pv == "0" || pv == "work")   id = 0;
      else if (pv == "1" || pv == "study")  id = 1;
      else if (pv == "2" || pv == "gaming") id = 2;
      else if (pv == "3" || pv == "relax")  id = 3;
      bool ok = smartDesk.applyProfileStrict(id, now, settingDimMode, settingAutoMood);
      if (ok) {
        prefs.putBool("dim", settingDimMode);
        prefs.putBool("automood", settingAutoMood);
        applyContrast();
      }
      Serial.printf("[DESK-CLI] profile(%s) -> %s (active=%s dim=%d auto=%d)\n",
                    pv.c_str(), ok ? "OK" : "REJECTED",
                    SmartDeskMod::deskProfileName(smartDesk.activeProfile()),
                    settingDimMode ? 1 : 0, settingAutoMood ? 1 : 0);
    } else if (arg.startsWith("media ")) {
      String mv = arg.substring(6); mv.trim();
      SmartDeskMod::DeskMediaAction act = SmartDeskMod::DMEDIA_COUNT;
      if      (mv == "play" || mv == "pause") act = SmartDeskMod::DMEDIA_PLAY_PAUSE;
      else if (mv == "next")                  act = SmartDeskMod::DMEDIA_NEXT;
      else if (mv == "prev")                  act = SmartDeskMod::DMEDIA_PREV;
      else if (mv == "volup")                 act = SmartDeskMod::DMEDIA_VOL_UP;
      else if (mv == "voldown")               act = SmartDeskMod::DMEDIA_VOL_DOWN;
      else if (mv == "mute")                  act = SmartDeskMod::DMEDIA_MUTE;
      if (act >= SmartDeskMod::DMEDIA_COUNT) {
        Serial.println(F("[DESK-CLI] media: use play|next|prev|volup|voldown|mute"));
      } else {
        bool sent = smartDesk.sendMediaAction(act, now);
        Serial.printf("[DESK-CLI] media(%s) -> %s (ble=%s sentTotal=%u)\n",
                      SmartDeskMod::deskMediaLabel(act), sent ? "SENT" : "NOT_CONNECTED",
                      smartDesk.isBleConnected() ? "CONNECTED" : "ADV",
                      (unsigned)smartDesk.bleSentCount());
      }
    } else if (arg == "json") {
      char buf[WebCompanion::DESK_JSON_BUF_SIZE];
      int len = webUI.formatDeskJson(buf, sizeof(buf));
      bool trunc = (len < 0) || ((size_t)len >= sizeof(buf));
      Serial.printf("[DESK-JSON] buf=%u len=%d truncated=%s\n%s\n",
                    (unsigned)sizeof(buf), len, trunc ? "YES" : "NO", buf);
    } else if (arg == "save") {
      bool w = smartDesk.flushIfDirty(now);
      Serial.printf("[DESK-CLI] save -> %s (profile=%s dirty=%d writes=%lu)\n",
                    w ? "WROTE" : "SKIPPED (clean)",
                    SmartDeskMod::deskProfileName(smartDesk.activeProfile()),
                    smartDesk.isDirty() ? 1 : 0, (unsigned long)smartDesk.writeCount());
    } else {
      const SmartDeskMod::DeskProfileConfig& pc = smartDesk.activeConfig();
      const char* guard = checkWebRemoteAllowed(false);
      Serial.printf("[DESK-CLI] profile=%s dim=%d auto=%d life=%s quiet=%d | ble=%s(sent=%u) wifi=%s(%ddBm) | remoteGuard=%s | dirty=%d writes=%lu\n",
                    pc.name, settingDimMode ? 1 : 0, settingAutoMood ? 1 : 0,
                    LifeMod::lifeModeName(life.mode()), life.quietAudio() ? 1 : 0,
                    smartDesk.isBleConnected() ? "CONNECTED" : "ADV",
                    (unsigned)smartDesk.bleSentCount(),
                    smartDesk.isWifiOnline() ? "CONNECTED" : "OFFLINE",
                    (int)smartDesk.wifiRssi(),
                    guard ? guard : "ALLOWED",
                    smartDesk.isDirty() ? 1 : 0, (unsigned long)smartDesk.writeCount());
    }
    return;
  }
  if (cmd == "diag" || cmd.startsWith("diag ")) {
    String arg = (cmd.length() > 5) ? cmd.substring(5) : "status";
    arg.trim(); arg.toLowerCase();
    uint32_t now = millis();
    bool inGame = (appState == STATE_GAME_PLAY) || (appState == STATE_GAME_2P_PLAY) ||
                  (appState == STATE_BOSS && boss.inCombat());
    if (arg == "ui") {
      diagUI.enter();
      enterState(STATE_DIAGNOSTICS);
    } else if (arg == "run") {
      diag.runSafeSelfTestSuite(now, inGame);
    } else if (arg == "oled") {
      DiagMod::SelfTestState r = diag.runOledTest(now);
      const DiagMod::DiagSnapshot& s = diag.snapshot();
      Serial.printf("[DIAG-CLI] oled -> %s (init=%d addr=0x%02X ack=%d)\n",
                    DiagMod::selfTestName(r), s.oledInitOk ? 1 : 0,
                    (unsigned)s.oledAddr, s.oledI2cAck ? 1 : 0);
    } else if (arg == "buzzer") {
      DiagMod::SelfTestState r = diag.runBuzzerTest(inGame);
      Serial.printf("[DIAG-CLI] buzzer -> %s (muted=%d inGame=%d)\n",
                    DiagMod::selfTestName(r), sound.isMuted() ? 1 : 0, inGame ? 1 : 0);
    } else if (arg == "batt") {
      DiagMod::SelfTestState r = diag.runBatteryTest();
      const DiagMod::DiagSnapshot& s = diag.snapshot();
      Serial.printf("[DIAG-CLI] batt -> %s (valid=%d mock=%d raw=%.2fV filt=%.2fV state=%s)\n",
                    DiagMod::selfTestName(r), s.battSensorValid ? 1 : 0, s.battMockActive ? 1 : 0,
                    s.battRawV, s.battFiltV,
                    BatteryMod::stateName((BatteryMod::BatteryState)s.battState));
    } else if (arg == "nvs") {
      DiagMod::SelfTestState r = diag.runNvsSelfTest(now);
      Serial.printf("[DIAG-CLI] nvs -> %s (init=%d probe=%d)\n",
                    DiagMod::selfTestName(r), diag.snapshot().nvsInitOk ? 1 : 0,
                    diag.snapshot().nvsProbeOk ? 1 : 0);
    } else if (arg == "json") {
      char buf[WebCompanion::DIAG_JSON_BUF_SIZE];
      int len = webUI.formatDiagJson(buf, sizeof(buf));
      bool trunc = (len < 0) || ((size_t)len >= sizeof(buf));
      Serial.printf("[DIAG-JSON] buf=%u len=%d truncated=%s\n%s\n",
                    (unsigned)sizeof(buf), len, trunc ? "YES" : "NO", buf);
    } else if (arg == "save") {
      bool w = diag.flushIfDirty(now);
      Serial.printf("[DIAG-CLI] save -> %s (dirty=%d writes=%lu)\n",
                    w ? "WROTE" : "SKIPPED (clean)", diag.snapshot().nvsDirty ? 1 : 0,
                    (unsigned long)diag.snapshot().nvsWrites);
    } else if (arg == "errors") {
      const DiagMod::DiagErrorLog& log = diag.errorLog();
      Serial.printf("[DIAG-ERR] active=%u/%u totalSeen=%lu\n",
                    (unsigned)log.count, (unsigned)DiagMod::DIAG_ERR_CAP,
                    (unsigned long)log.totalSeen);
      for (uint8_t i = 0; i < log.count; i++) {
        const DiagMod::DiagErrorEntry* e = log.recent(i);
        if (e) Serial.printf("  #%u code=%u(%s) sev=%s x%u @%lus note='%s'\n",
                             (unsigned)i, (unsigned)e->code,
                             DiagMod::diagEventName((DiagMod::DiagEventCode)e->code),
                             DiagMod::healthStatusName((DiagMod::HealthStatus)e->severity),
                             (unsigned)e->count, (unsigned long)e->uptimeSec, e->note);
      }
    } else if (arg == "simerr") {
      diag.recordEvent(DiagMod::DEVT_WIFI_DISCONN, DiagMod::HEALTH_ATTENTION, now / 1000UL, "Sim WiFi Drop");
      diag.recordEvent(DiagMod::DEVT_WIFI_DISCONN, DiagMod::HEALTH_ATTENTION, now / 1000UL, "Sim WiFi Drop");
      diag.recordEvent(DiagMod::DEVT_RECOVERED, DiagMod::HEALTH_HEALTHY, now / 1000UL, "Sim Recovered");
      Serial.printf("[DIAG-CLI] simerr logged -> active=%u totalSeen=%lu\n",
                    (unsigned)diag.errorLog().count, (unsigned long)diag.errorLog().totalSeen);
    } else if (arg == "clear") {
      diag.clearErrorHistory();
      Serial.println(F("[DIAG-CLI] Error history cleared"));
    } else {
      const DiagMod::DiagSnapshot& s = diag.snapshot();
      Serial.printf("[DIAG-CLI] overall=%s mem=%s conn=%s batt=%s | heap=%lu min=%lu maxBlk=%lu | app=%luK freeApp=%luK | up=%lus boot=#%lu rst=%s abn=%u | oled=%s(0x%02X) touch=%s(%u) btn=%s(%u) buz=%s battT=%s nvs=%s | errs=%u writes=%lu\n",
                    DiagMod::healthStatusName(s.overall),
                    DiagMod::healthStatusName(s.memHealth),
                    DiagMod::healthStatusName(s.connHealth),
                    DiagMod::healthStatusName(s.battHealth),
                    (unsigned long)s.freeHeap, (unsigned long)s.minFreeHeap,
                    (unsigned long)s.maxAllocBlock,
                    (unsigned long)(s.sketchBytes / 1024UL),
                    (unsigned long)(s.freeSketchBytes / 1024UL),
                    (unsigned long)s.uptimeSec, (unsigned long)s.bootCount,
                    DiagMod::resetReasonName(s.resetReason), (unsigned)s.abnormalResets,
                    DiagMod::selfTestName(s.testOled), (unsigned)s.oledAddr,
                    DiagMod::selfTestName(s.testTouch), (unsigned)s.touchHits,
                    DiagMod::selfTestName(s.testBtn), (unsigned)s.btnHits,
                    DiagMod::selfTestName(s.testBuzzer),
                    DiagMod::selfTestName(s.testBatt),
                    DiagMod::selfTestName(s.testNvs),
                    (unsigned)diag.errorLog().count, (unsigned long)s.nvsWrites);
    }
    return;
  }
  if (cmd == "contract" || cmd.startsWith("contract ")) {
    String arg = (cmd.length() > 9) ? cmd.substring(9) : "status";
    arg.trim(); arg.toLowerCase();
    uint32_t now = millis();
    if (arg == "ui") {
      contractUI.enter();
      enterState(STATE_CONTRACTS);
      Serial.println(F("[CNT-CLI] Opened Arcade Challenge Contracts OLED UI"));
    } else if (arg == "json") {
      char buf[768];
      int len = contracts.formatContractsJson(buf, sizeof(buf));
      bool trunc = (len < 0) || ((size_t)len >= sizeof(buf));
      Serial.printf("[CNT-JSON] buf=%u len=%d truncated=%s\n%s\n",
                    (unsigned)sizeof(buf), len, trunc ? "YES" : "NO", buf);
    } else if (arg == "refresh") {
      bool ok = contracts.refreshBoard(now, true);
      Serial.printf("[CNT-CLI] refresh -> %s\n", ok ? "OK" : "SKIPPED");
    } else if (arg.startsWith("sim ")) {
      // Safe verified live-session simulator for slot 0..2: starts a real session & completes after valid duration
      int slotIdx = arg.substring(4, 5).toInt();
      if (slotIdx < 0 || slotIdx >= ContractMod::CONTRACT_SLOTS) slotIdx = 0;
      const ContractMod::ChallengeContract& c = contracts.slot((uint8_t)slotIdx);
      uint32_t fakeStart = (now > 5000UL) ? (now - 5000UL) : 0UL;
      contracts.onGameStarted(c.gameId, c.requiredMod, fakeStart);
      int score = (c.gameId == ContractMod::CG_REACTION) ? (int)c.targetVal : ((int)c.targetVal + 1);
      bool won  = true;
      ContractMod::ContractEvalResult r = contracts.onGameFinished(c.gameId, score, won, c.requiredMod, now);
      Serial.printf("[CNT-CLI] sim slot=%d valid=%d comp=%u xp=%u mst=%d\n",
                    slotIdx, r.sessionValid ? 1 : 0, (unsigned)r.completedCount,
                    (unsigned)r.xpAwarded, r.masterCleared ? 1 : 0);
    } else if (arg == "save") {
      bool w = contracts.flushIfDirty(now);
      ContractMod::ContractSnapshot cs = contracts.snapshot();
      Serial.printf("[CNT-CLI] save -> %s (dirty=%d writes=%lu)\n",
                    w ? "WROTE" : "SKIPPED (clean)", cs.dirty ? 1 : 0, (unsigned long)cs.nvsWriteCount);
    } else if (arg == "selftest") {
      // Non-destructive on-chip test of generator variety, validator impossibility rejection,
      // difficulty monotonicity, anti-farming, invalid sessions, modifiers & V0->V1 migration!
      ContractMod::ContractBlob b{};
      ContractMod::generateContractBoardInBlob(b, 20261230UL, 42UL);
      bool genOk = true;
      for (uint8_t i = 0; i < ContractMod::CONTRACT_SLOTS; i++) {
        if (!ContractMod::validateContract(b.slots[i])) genOk = false;
      }
      bool distinctG = (b.slots[0].gameId != b.slots[1].gameId) &&
                       (b.slots[1].gameId != b.slots[2].gameId) &&
                       (b.slots[0].gameId != b.slots[2].gameId);

      // Impossible contracts MUST fail validateContract()
      ContractMod::ChallengeContract bad1{1, ContractMod::CG_FLAPPY, ContractMod::OBJ_MOD_SCORE, 1, ContractMod::CMOD_REVERSE, 8, 0, 50, 0, 0, 0, 0, 0};
      ContractMod::ChallengeContract bad2{2, ContractMod::CG_REACTION, ContractMod::OBJ_SCORE_TARGET, 1, ContractMod::CMOD_NONE, 250, 0, 50, 0, 0, 0, 0, 0};
      ContractMod::ChallengeContract bad3{3, ContractMod::CG_SNAKE, ContractMod::OBJ_WIN_MATCH, 0, ContractMod::CMOD_NONE, 5, 0, 30, 0, 0, 0, 0, 0};
      ContractMod::ChallengeContract bad4{4, ContractMod::CG_BREAKOUT, ContractMod::OBJ_SCORE_TARGET, 2, ContractMod::CMOD_NONE, 99, 0, 75, 0, 0, 0, 0, 0};
      ContractMod::ChallengeContract bad5{5, ContractMod::CG_REACTION, ContractMod::OBJ_REACTION_UNDER, 2, ContractMod::CMOD_NONE, 40, 0, 75, 0, 0, 0, 0, 0};
      bool impRej = !ContractMod::validateContract(bad1) && !ContractMod::validateContract(bad2) &&
                    !ContractMod::validateContract(bad3) && !ContractMod::validateContract(bad4) &&
                    !ContractMod::validateContract(bad5);

      // Difficulty differentiation across all 11 games
      bool diffOk = true;
      for (uint8_t g = 0; g < ContractMod::CONTRACT_GAME_CNT; g++) {
        uint16_t s = ContractMod::calibratedTargetFor(g, ContractMod::CDIFF_STANDARD);
        uint16_t v = ContractMod::calibratedTargetFor(g, ContractMod::CDIFF_VETERAN);
        uint16_t m = ContractMod::calibratedTargetFor(g, ContractMod::CDIFF_MASTER);
        if (g == ContractMod::CG_REACTION) { if (!(s > v && v > m)) diffOk = false; }
        else                               { if (!(s < v && v < m)) diffOk = false; }
      }

      // Invalid session, restart farming & duplicate reward protection
      ContractMod::ActiveGameSession ss{};
      auto rUnstarted = ContractMod::onSessionFinishInBlob(b, ss, b.slots[0].gameId, 999, true, b.slots[0].requiredMod, 5000UL);
      ContractMod::onSessionStartInBlob(b, ss, b.slots[0].gameId, b.slots[0].requiredMod, 5000UL);
      auto rTooFast = ContractMod::onSessionFinishInBlob(b, ss, b.slots[0].gameId, 999, true, b.slots[0].requiredMod, 5050UL);
      bool invSessOk = (!rUnstarted.sessionValid) && (!rTooFast.sessionValid) && (rTooFast.xpAwarded == 0);

      // Restart-farming attempt cap test on a 2-attempt limited contract
      ContractMod::ContractBlob bLim{};
      bLim.slots[0] = { 77, ContractMod::CG_FLAPPY, ContractMod::OBJ_LIMITED_TRY, ContractMod::CDIFF_MASTER,
                        ContractMod::CMOD_NONE, 14, 0, 75, 2, 0, ContractMod::CSTATE_ACTIVE, 0, 0 };
      ContractMod::ActiveGameSession s2{};
      ContractMod::onSessionStartInBlob(bLim, s2, ContractMod::CG_FLAPPY, 0, 1000UL);
      ContractMod::onSessionFinishInBlob(bLim, s2, ContractMod::CG_FLAPPY, 3, false, 0, 4000UL);
      ContractMod::onSessionStartInBlob(bLim, s2, ContractMod::CG_FLAPPY, 0, 5000UL);
      ContractMod::onSessionFinishInBlob(bLim, s2, ContractMod::CG_FLAPPY, 4, false, 0, 8000UL);
      bool farmStop = (bLim.slots[0].state == ContractMod::CSTATE_EXPIRED);

      // Duplicate completion & reward uniqueness test
      ContractMod::ActiveGameSession s3{};
      uint8_t tg = b.slots[0].gameId, tm = b.slots[0].requiredMod;
      int goodSc = (tg == ContractMod::CG_REACTION) ? (int)b.slots[0].targetVal : ((int)b.slots[0].targetVal + 1);
      ContractMod::onSessionStartInBlob(b, s3, tg, tm, 10000UL);
      auto rPass1 = ContractMod::onSessionFinishInBlob(b, s3, tg, goodSc, true, tm, 15000UL);
      ContractMod::onSessionStartInBlob(b, s3, tg, tm, 16000UL);
      auto rPass2 = ContractMod::onSessionFinishInBlob(b, s3, tg, goodSc, true, tm, 20000UL);
      bool dupGuard = rPass1.sessionValid && (rPass1.completedCount == 1) && (rPass1.xpAwarded == 30) &&
                      (rPass2.completedCount == 0) && (rPass2.xpAwarded == 0);

      // V0->V1 migration & corruption recovery
      ContractMod::ContractBlobV0 v0{};
      v0.magic = ContractMod::CONTRACT_MAGIC_V0; v0.version = 0; v0.nextContractId = 10; v0.totalCompleted = 3;
      v0.slots[0] = b.slots[0]; v0.slots[1] = b.slots[1]; v0.slots[2] = b.slots[2];
      v0.checksum = ContractMod::computeContractV0Checksum(v0);
      ContractMod::ContractBlob v1{};
      bool migOk = ContractMod::migrateContractV0ToV1(v0, v1) && ContractMod::validateAndRecoverContractBlob(v1) &&
                   v1.totalCompleted == 3;
      ContractMod::ContractBlob badB = v1; badB.slots[0].requiredMod = ContractMod::CMOD_BOSS_RUSH;
      bool corOk = (!ContractMod::validateAndRecoverContractBlob(badB)) && (badB.totalCompleted == 0);

      bool allOk = genOk && distinctG && impRej && diffOk && invSessOk && farmStop && dupGuard && migOk && corOk;
      Serial.printf("[CNT-SELFTEST] gen=%d dist=%d imp=%d diff=%d invS=%d farm=%d dup=%d mig=%d cor=%d -> %s\n",
                    genOk, distinctG, impRej, diffOk, invSessOk, farmStop, dupGuard, migOk, corOk,
                    allOk ? "ALL_PASS" : "FAIL");
    } else {
      ContractMod::ContractSnapshot cs = contracts.snapshot();
      Serial.printf("[CNT-CLI] done=%lu mst=%u act=%u/3 nextId=%lu dirty=%d writes=%lu | s0=#%lu(%s:%s) s1=#%lu(%s:%s) s2=#%lu(%s:%s)\n",
                    (unsigned long)cs.totalCompleted, (unsigned)cs.masterCleared,
                    (unsigned)cs.activeCount, (unsigned long)cs.nextContractId,
                    cs.dirty ? 1 : 0, (unsigned long)cs.nvsWriteCount,
                    (unsigned long)contracts.slot(0).contractId, ContractMod::contractGameName(contracts.slot(0).gameId),
                    ContractMod::stateName((ContractMod::ContractState)contracts.slot(0).state),
                    (unsigned long)contracts.slot(1).contractId, ContractMod::contractGameName(contracts.slot(1).gameId),
                    ContractMod::stateName((ContractMod::ContractState)contracts.slot(1).state),
                    (unsigned long)contracts.slot(2).contractId, ContractMod::contractGameName(contracts.slot(2).gameId),
                    ContractMod::stateName((ContractMod::ContractState)contracts.slot(2).state));
    }
    return;
  }
  if (cmd == "form" || cmd.startsWith("form ")) {
    String arg = (cmd.length() > 5) ? cmd.substring(5) : "status";
    arg.trim(); arg.toLowerCase();
    uint32_t now = millis();
    if (arg == "json") {
      char buf[768];
      int len = custom.formatFormsJson(buf, sizeof(buf));
      bool trunc = (len < 0) || ((size_t)len >= sizeof(buf));
      Serial.printf("[FORM-JSON] buf=%u len=%d truncated=%s\n%s\n",
                    (unsigned)sizeof(buf), len, trunc ? "YES" : "NO", buf);
    } else if (arg.startsWith("set ")) {
      int fid = arg.substring(4).toInt();
      bool ok = custom.setFormStrict(fid, now);
      CustomMod::FormSnapshot fs = custom.formSnapshot();
      Serial.printf("[FORM-CLI] set %d -> %s (active=%s prev=%s effAcc=%s)\n",
                    fid, ok ? "OK" : "LOCKED_OR_INVALID",
                    CustomMod::formName(fs.activeForm), CustomMod::formName(fs.prevForm),
                    CustomMod::accessoryName(custom.effectiveAccessory()));
    } else if (arg == "revert") {
      bool ok = custom.revertForm(now);
      CustomMod::FormSnapshot fs = custom.formSnapshot();
      Serial.printf("[FORM-CLI] revert -> %s (active=%s prev=%s)\n",
                    ok ? "OK" : "ERR", CustomMod::formName(fs.activeForm), CustomMod::formName(fs.prevForm));
    } else if (arg.startsWith("var ")) {
      int v = arg.substring(4).toInt();
      custom.setRareAccessoryVariant(v != 0, now);
      Serial.printf("[FORM-CLI] rareVar -> %d\n", custom.rareAccessoryVariant() ? 1 : 0);
    } else if (arg.startsWith("acc ")) {
      int aid = arg.substring(4).toInt();
      bool ok = custom.setAccessoryStrict(aid, now);
      Serial.printf("[FORM-CLI] acc %d -> %s (saved=%s eff=%s)\n",
                    aid, ok ? "OK" : "LOCKED_OR_INVALID",
                    CustomMod::accessoryName(custom.accessory()),
                    CustomMod::accessoryName(custom.effectiveAccessory()));
    } else if (arg == "save") {
      bool w = custom.flushIfDirty(now);
      CustomMod::FormSnapshot fs = custom.formSnapshot();
      Serial.printf("[FORM-CLI] save -> %s (dirty=%d writes=%lu)\n",
                    w ? "WROTE" : "SKIPPED (clean)", fs.dirty ? 1 : 0, (unsigned long)fs.nvsWriteCount);
    } else if (arg == "selftest") {
      // Non-destructive on-chip test of ALL 6 form unlocks, switching, revert, fallback,
      // accessory compatibility, OLED bounds, V0->V1 migration & corruption recovery!
      CustomMod::FormUnlockContext empty{};
      bool tBase = CustomMod::meetsFormUnlock(CustomMod::FORM_STANDARD, empty) &&
                   (CustomMod::computeUnlockedFormMask(0, empty) == 0x01U);

      CustomMod::FormUnlockContext cG = empty; cG.bondLevel = 2; cG.focusAchTier = 1;
      bool tG = CustomMod::meetsFormUnlock(CustomMod::FORM_GUARDIAN, cG) &&
                !CustomMod::meetsFormUnlock(CustomMod::FORM_EXPLORER, cG);
      CustomMod::FormUnlockContext cE = empty; cE.worldSecrets = 3; cE.dimsDiscovered = 1;
      bool tE = CustomMod::meetsFormUnlock(CustomMod::FORM_EXPLORER, cE);
      CustomMod::FormUnlockContext cC = empty; cC.bossesCleared = 1; cC.cupsCompleted = 1; cC.bossAchTier = 2;
      bool tC = CustomMod::meetsFormUnlock(CustomMod::FORM_CHAMPION, cC);
      CustomMod::FormUnlockContext cD = empty; cD.resonanceRank = 1; cD.storyCh5Done = true;
      bool tD = CustomMod::meetsFormUnlock(CustomMod::FORM_DREAMER, cD);
      CustomMod::FormUnlockContext cP = empty; cP.dimsDiscovered = 1; cP.ascRank = 2; cP.resonanceRank = 2; cP.platinumCount = 0;
      bool tPInc = !CustomMod::meetsFormUnlock(CustomMod::FORM_PHANTOM, cP);
      cP.platinumCount = 1;
      bool tP = tPInc && CustomMod::meetsFormUnlock(CustomMod::FORM_PHANTOM, cP);

      // Switching, revert, fallback & accessory compatibility + OLED bounds
      CustomMod::FormBlob fb{}; fb.checksum = CustomMod::computeFormChecksum(fb);
      bool sw1 = CustomMod::switchFormInBlob(fb, CustomMod::FORM_GUARDIAN, cG, 20261230UL) && fb.activeForm == CustomMod::FORM_GUARDIAN;
      bool swBad = !CustomMod::switchFormInBlob(fb, 99, cG, 20261230UL);
      bool rev = CustomMod::revertFormInBlob(fb, cG, 20261230UL) && fb.activeForm == CustomMod::FORM_STANDARD;
      bool fbOk = (CustomMod::resolveFormEmotion(CustomMod::FORM_DREAMER, false, false, 0) == 7) &&
                  (CustomMod::resolveFormEmotion(CustomMod::FORM_STANDARD, false, true, 5) == 5);
      bool compOk = (!CustomMod::isAccessoryCompatibleWithForm(CustomMod::ACC_BUTTERFLY_WINGS, CustomMod::FORM_CHAMPION)) &&
                    (CustomMod::resolveEffectiveAccessory(CustomMod::ACC_BUTTERFLY_WINGS, CustomMod::FORM_CHAMPION) == CustomMod::ACC_NONE) &&
                    (CustomMod::resolveEffectiveAccessory(CustomMod::ACC_BUTTERFLY_WINGS, CustomMod::FORM_STANDARD) == CustomMod::ACC_BUTTERFLY_WINGS);
      bool bndOk = true;
      for (uint8_t i = 0; i < CustomMod::FORM_COUNT; i++) if (!CustomMod::isRectInsideOled(CustomMod::ALTERNATE_FORM_DEFS[i].bounds)) bndOk = false;
      for (uint8_t i = 0; i < CustomMod::ACC_COUNT; i++) if (!CustomMod::isRectInsideOled(CustomMod::accessoryOledBounds((CustomMod::AccessoryId)i))) bndOk = false;

      CustomMod::FormBlobV0 v0{ CustomMod::FORM_MAGIC_V0, 0, CustomMod::FORM_EXPLORER, 0x05, 0, 0 };
      v0.checksum = CustomMod::computeFormV0Checksum(v0);
      CustomMod::FormBlob v1{};
      bool migOk = CustomMod::migrateFormV0ToV1(v0, v1) && CustomMod::validateAndRecoverFormBlob(v1) &&
                   v1.activeForm == CustomMod::FORM_EXPLORER;
      CustomMod::FormBlob bad = v1; bad.activeForm = 5; // locked bit
      bool corOk = (!CustomMod::validateAndRecoverFormBlob(bad)) && (bad.activeForm == CustomMod::FORM_STANDARD);

      bool allOk = tBase && tG && tE && tC && tD && tP && sw1 && swBad && rev && fbOk && compOk && bndOk && migOk && corOk;
      Serial.printf("[FORM-SELFTEST] base=%d G=%d E=%d C=%d D=%d P=%d sw=%d fb=%d cmp=%d bnd=%d mig=%d cor=%d -> %s\n",
                    tBase, tG, tE, tC, tD, tP, (sw1 && swBad && rev), fbOk, compOk, bndOk, migOk, corOk,
                    allOk ? "ALL_PASS" : "FAIL");
    } else {
      CustomMod::FormSnapshot fs = custom.formSnapshot();
      Serial.printf("[FORM-CLI] active=%s(%u) prev=%s(%u) unl=%u/%u(0x%02X) rareVar=%d sw=%u | acc=%s(%u) eff=%s(%u) dirty=%d writes=%lu\n",
                    CustomMod::formName(fs.activeForm), (unsigned)fs.activeForm,
                    CustomMod::formName(fs.prevForm), (unsigned)fs.prevForm,
                    (unsigned)fs.unlockedCount, (unsigned)CustomMod::FORM_COUNT, (unsigned)fs.unlockedMask,
                    fs.rareAccVariant ? 1 : 0, (unsigned)fs.switchCount,
                    CustomMod::accessoryName(custom.accessory()), (unsigned)custom.accessory(),
                    CustomMod::accessoryName(custom.effectiveAccessory()), (unsigned)custom.effectiveAccessory(),
                    fs.dirty ? 1 : 0, (unsigned long)fs.nvsWriteCount);
    }
    return;
  }
  if (cmd == "studio" || cmd.startsWith("studio ")) {
    handleStudioSerialCmd(cmd);
    return;
  }
  if (cmd == "rec" || cmd.startsWith("rec ")) {
    String arg = (cmd.length() > 4) ? cmd.substring(4) : "status";
    arg.trim(); arg.toLowerCase();
    uint32_t now = millis();
    if (arg == "diag") {
      char buf[896];
      int len = recovery.formatDiagnosticsJson(buf, sizeof(buf));
      bool trunc = (len < 0) || ((size_t)len >= sizeof(buf));
      Serial.printf("[REC-DIAG] buf=%u len=%d truncated=%s\n%s\n",
                    (unsigned)sizeof(buf), len, trunc ? "YES" : "NO", buf);
    } else if (arg == "check") {
      int32_t fav = nvsInitOk ? prefs.getInt("fav_track", (int32_t)Lyrics::DEFAULT_PLAYLIST_IDX) : -1;
      recovery.runNonDestructiveChecks(nvsInitOk, fav, activeTempoBpm,
                                       wifiMgr.state() == WifiMod::WIFI_STATE_CONNECTED,
                                       music.isConnected(), now);
      char buf[896];
      int len = recovery.formatDiagnosticsJson(buf, sizeof(buf));
      bool trunc = (len < 0) || ((size_t)len >= sizeof(buf));
      Serial.printf("[REC-CHECK] buf=%u len=%d truncated=%s\n%s\n",
                    (unsigned)sizeof(buf), len, trunc ? "YES" : "NO", buf);
    } else if (arg.startsWith("stage ")) {
      String op = arg.substring(6); op.trim();
      RecoveryMod::RecoveryOpKind kind = RecoveryMod::ROP_NONE;
      if      (op == "cfg" || op == "config") kind = RecoveryMod::ROP_RESTORE_SAFE_CFG;
      else if (op == "safe")                  kind = RecoveryMod::ROP_ENTER_SAFE_MODE;
      else if (op == "normal" || op == "exit")kind = RecoveryMod::ROP_RESTART_NORMAL;
      uint32_t tok = recovery.stageOperation(kind, now);
      Serial.printf("[REC-CLI] stage(%s) -> %s token=%lu\n",
                    op.c_str(), (tok != 0) ? "STAGED" : "INVALID_OP", (unsigned long)tok);
    } else if (arg.startsWith("confirm ")) {
      uint32_t tok = (uint32_t)arg.substring(8).toInt();
      bool ok = recovery.confirmOperation(tok, now, applySafeDefaultConfigOnly);
      Serial.printf("[REC-CLI] confirm(%lu) -> %s\n", (unsigned long)tok, ok ? "APPLIED" : "REJECTED");
    } else if (arg == "cancel") {
      recovery.cancelPending();
      Serial.println(F("[REC-CLI] Pending recovery operation cancelled"));
    } else if (arg.startsWith("isolate ")) {
      uint16_t mask = (uint16_t)arg.substring(8).toInt();
      bool ok = recovery.isolateModule(mask, "cli_isolated", now);
      Serial.printf("[REC-CLI] isolate(0x%02X) -> %s activeIso=0x%02X\n",
                    (unsigned)mask, ok ? "OK" : "INVALID", (unsigned)recovery.isolatedMask());
    } else if (arg == "corrupt_cfg_test") {
      // Non-destructive validation check against corrupted config values (never wipes progression!)
      RecoveryMod::ConfigAuditInput badIn{ true, 99, 10, false, false };
      RecoveryMod::ConfigAuditResult badR = RecoveryMod::validateConfigValues(badIn);
      RecoveryMod::ConfigAuditInput okIn{ true, 4, 118, false, false };
      RecoveryMod::ConfigAuditResult okR = RecoveryMod::validateConfigValues(okIn);
      Serial.printf("[REC-CFG-TEST] bad=%s(mask=0x%X:%s) ok=%s(mask=0x%X:%s)\n",
                    RecoveryMod::checkStatusName(badR.status), (unsigned)badR.issueMask, badR.summary,
                    RecoveryMod::checkStatusName(okR.status),  (unsigned)okR.issueMask,  okR.summary);
    } else if (arg == "selftest") {
      // Non-destructive on-chip test of deliberate Safe Mode combo, accidental prevention,
      // boot-loop decision, config audit, confirmation tokens, V0->V1 migration & corruption!
      bool comboOk = RecoveryMod::evaluatePhysicalSafeCombo(true, true, 1200UL) &&
                     !RecoveryMod::evaluatePhysicalSafeCombo(true, false, 2000UL) &&
                     !RecoveryMod::evaluatePhysicalSafeCombo(false, true, 2000UL) &&
                     !RecoveryMod::evaluatePhysicalSafeCombo(true, true, 800UL);

      RecoveryMod::RecoveryBlob b{}; b.checksum = RecoveryMod::computeRecoveryChecksum(b);
      bool decNrm = (RecoveryMod::decideSafeModeOnBoot(b, false, true, true) == RecoveryMod::SAFE_NONE);
      bool decPhy = (RecoveryMod::decideSafeModeOnBoot(b, true,  true, true) == RecoveryMod::SAFE_PHYSICAL_COMBO);
      b.pendingSafeBoot = 1;
      bool decReq = (RecoveryMod::decideSafeModeOnBoot(b, false, true, true) == RecoveryMod::SAFE_REQUESTED);
      b.pendingSafeBoot = 0; b.consecBootFails = 3;
      bool decLp  = (RecoveryMod::decideSafeModeOnBoot(b, false, true, true) == RecoveryMod::SAFE_BOOT_LOOP);
      b.consecBootFails = 0;
      bool decErr = (RecoveryMod::decideSafeModeOnBoot(b, false, false, true) == RecoveryMod::SAFE_CRITICAL_ERR);
      bool decOk  = decNrm && decPhy && decReq && decLp && decErr;

      RecoveryMod::ConfigAuditInput ciBad{ true, 42, 30, false, false };
      RecoveryMod::ConfigAuditInput ciNvs{ false, 4, 118, false, false };
      RecoveryMod::ConfigAuditInput ciOk { true, 4, 118, false, false };
      bool cfgOk = (RecoveryMod::validateConfigValues(ciBad).status == RecoveryMod::CHK_WARNING) &&
                   (RecoveryMod::validateConfigValues(ciNvs).status == RecoveryMod::CHK_FAILURE) &&
                   (RecoveryMod::validateConfigValues(ciOk).status  == RecoveryMod::CHK_PASS);

      RecoveryMod::PendingConfirmation pc{};
      uint32_t t1 = RecoveryMod::stageRecoveryConfirmation(pc, RecoveryMod::ROP_RESTORE_SAFE_CFG, 1000UL);
      bool tokBad = (RecoveryMod::verifyAndConsumeConfirmation(pc, t1 + 1UL, 2000UL) == RecoveryMod::ROP_NONE);
      bool tokExp = (RecoveryMod::verifyAndConsumeConfirmation(pc, t1, 35000UL) == RecoveryMod::ROP_NONE);
      uint32_t t2 = RecoveryMod::stageRecoveryConfirmation(pc, RecoveryMod::ROP_RESTORE_SAFE_CFG, 40000UL);
      bool tokUse = (RecoveryMod::verifyAndConsumeConfirmation(pc, t2, 45000UL) == RecoveryMod::ROP_RESTORE_SAFE_CFG) &&
                    (RecoveryMod::verifyAndConsumeConfirmation(pc, t2, 46000UL) == RecoveryMod::ROP_NONE);
      bool tokOk  = (t1 >= 1000UL) && tokBad && tokExp && tokUse;

      RecoveryMod::RecoveryBlobV0 v0{ RecoveryMod::RECOVERY_MAGIC_V0, 0, 1, 2, RecoveryMod::SAFE_REQUESTED, 3, 1, 0 };
      v0.checksum = RecoveryMod::computeRecoveryV0Checksum(v0);
      RecoveryMod::RecoveryBlob v1{};
      bool migOk = RecoveryMod::migrateRecoveryV0ToV1(v0, v1) &&
                   RecoveryMod::validateAndRecoverRecoveryBlob(v1) &&
                   v1.pendingSafeBoot == 1 && v1.safeBootCount == 3 && v1.cfgRestoreCount == 1;
      RecoveryMod::RecoveryBlob bad = v1; bad.lastSafeReason = 99;
      bool corOk = (!RecoveryMod::validateAndRecoverRecoveryBlob(bad)) && (bad.safeBootCount == 0);

      bool allOk = comboOk && decOk && cfgOk && tokOk && migOk && corOk;
      Serial.printf("[REC-SELFTEST] combo=%d dec=%d cfg=%d tok=%d mig=%d cor=%d -> %s\n",
                    comboOk, decOk, cfgOk, tokOk, migOk, corOk, allOk ? "ALL_PASS" : "FAIL");
    } else {
      char buf[512];
      int len = recovery.formatStatusJson(buf, sizeof(buf), now);
      bool trunc = (len < 0) || ((size_t)len >= sizeof(buf));
      Serial.printf("[REC-STATUS] buf=%u len=%d truncated=%s\n%s\n",
                    (unsigned)sizeof(buf), len, trunc ? "YES" : "NO", buf);
    }
    return;
  }
  if (cmd == "hl" || cmd.startsWith("hl ")) {
    String arg = (cmd.length() > 3) ? cmd.substring(3) : "status";
    arg.trim(); arg.toLowerCase();
    uint32_t now = millis();
    if (arg == "json" || arg.startsWith("json ")) {
      int off = (arg.length() > 5) ? arg.substring(5).toInt() : 0;
      if (off < 0 || off >= (int)HighlightMod::HIGHLIGHT_CAPACITY) off = 0;
      char buf[896];
      int len = highlights.formatHighlightsJson(buf, sizeof(buf), -1, (uint8_t)off, 4);
      bool trunc = (len < 0) || ((size_t)len >= sizeof(buf));
      Serial.printf("[HL-JSON] off=%d buf=%u len=%d truncated=%s\n%s\n",
                    off, (unsigned)sizeof(buf), len, trunc ? "YES" : "NO", buf);
    } else if (arg.startsWith("item ")) {
      uint32_t hid = (uint32_t)arg.substring(5).toInt();
      char buf[384];
      int len = highlights.formatHighlightItemJson(buf, sizeof(buf), hid);
      bool trunc = (len < 0) || ((size_t)len >= sizeof(buf));
      Serial.printf("[HL-ITEM] id=%lu buf=%u len=%d truncated=%s\n%s\n",
                    (unsigned long)hid, (unsigned)sizeof(buf), len, trunc ? "YES" : "NO", buf);
    } else if (arg == "save") {
      bool w = highlights.flushIfDirty(now);
      auto hs = highlights.summary();
      Serial.printf("[HL-CLI] save -> %s (cnt=%u/%u dirty=%d writes=%lu)\n",
                    w ? "WROTE" : "SKIPPED (clean)", (unsigned)hs.count,
                    (unsigned)HighlightMod::HIGHLIGHT_CAPACITY, hs.dirty ? 1 : 0,
                    (unsigned long)hs.nvsWriteCount);
    } else if (arg == "livecap") {
      // Live end-to-end capture across real active state without corrupting progression!
      uint8_t frm = (uint8_t)custom.activeForm();
      uint32_t tl = timeline.rawData().nextSeq;
      bool b1 = highlights.onBossVictory(2, boss.snapshot().bestCombo, false, frm, 0, now);
      bool b2 = highlights.onTournamentResult(0, (uint16_t)arcade.snapshot().bestScore3R, frm, 0, now);
      bool b3 = highlights.onEvolutionEvent(1, (uint16_t)evolution.ascension(), evolution.level(), frm, tl, now);
      bool b4 = highlights.onDimensionEvent(0, false, frm, tl, now);
      bool b5 = highlights.onRareAchievement(0, 4, frm, 0, now);
      bool b6 = highlights.onContractCompleted(contracts.snapshot().nextContractId, 18, true, frm, 0, now);
      bool b7 = highlights.onConstellationMilestone(false, true, constellation.snapshot().unlockedCount, frm, tl, now);
      bool b8 = highlights.onLegacyMilestone(0, (uint8_t)legacy.bondLevel(), legacy.bondPoints(), frm, tl, now);
      // Immediate duplicate test (all 8 must be suppressed!)
      bool dupAny = highlights.onBossVictory(2, boss.snapshot().bestCombo, false, frm, 0, now) ||
                    highlights.onTournamentResult(0, (uint16_t)arcade.snapshot().bestScore3R, frm, 0, now) ||
                    highlights.onDimensionEvent(0, false, frm, tl, now) ||
                    highlights.onConstellationMilestone(false, true, constellation.snapshot().unlockedCount, frm, tl, now);
      auto hs = highlights.summary();
      Serial.printf("[HL-LIVECAP] cap=[%d,%d,%d,%d,%d,%d,%d,%d] dupSuppressed=%d cnt=%u/%u pin=%u rdy=%u\n",
                    b1, b2, b3, b4, b5, b6, b7, b8, dupAny ? 0 : 1,
                    (unsigned)hs.count, (unsigned)HighlightMod::HIGHLIGHT_CAPACITY,
                    (unsigned)hs.pinnedCount, (unsigned)hs.readyCount);
    } else if (arg == "selftest") {
      // Non-destructive on-chip verification of ALL 8 event types, duplicate prevention,
      // invalid event rejection, bounded priority eviction (repeated 40-event stress),
      // V0->V1 migration & corruption recovery!
      HighlightMod::HighlightBlob b{};
      b.checksum = HighlightMod::computeHighlightChecksum(b);
      bool all8 = true;
      for (uint8_t t = 0; t < HighlightMod::HL_TYPE_COUNT; t++) {
        HighlightMod::HighlightInput in{};
        in.type = t; in.result = HighlightMod::HL_RES_VICTORY; in.charForm = (uint8_t)(t % 6U);
        in.visualId = (uint8_t)(t % 12U); in.score = (uint16_t)(100U + t * 10U);
        in.sourceParam = (t == HighlightMod::HL_TYPE_DIMENSION) ? 1 : (uint16_t)t;
        in.timelineSeq = (uint32_t)(10UL + t);
        in.replayAvail = HighlightMod::HL_REPLAY_READY;
        in.flags = (t == 0 || t == 6) ? HighlightMod::HL_FLAG_PINNED : 0;
        in.onceBit = (t == 6) ? 14 : 0xFF;
        all8 &= HighlightMod::captureHighlightInBlob(b, in, 100UL + t, 20261230UL);
      }
      // Duplicate prevention (same timelineSeq, rapid identical signature, and onceBit)
      HighlightMod::HighlightInput dupTl{};
      dupTl.type = HighlightMod::HL_TYPE_BOSS_WIN; dupTl.result = HighlightMod::HL_RES_VICTORY;
      dupTl.timelineSeq = 10UL; dupTl.sourceParam = 0; dupTl.score = 100;
      bool dup1 = !HighlightMod::captureHighlightInBlob(b, dupTl, 105UL, 20261230UL);
      HighlightMod::HighlightInput dupOnce{};
      dupOnce.type = HighlightMod::HL_TYPE_CONSTELLATION; dupOnce.result = HighlightMod::HL_RES_MASTERY;
      dupOnce.sourceParam = 11; dupOnce.onceBit = 14;
      bool dup2 = !HighlightMod::captureHighlightInBlob(b, dupOnce, 500UL, 20261230UL);

      // Invalid inputs rejected cleanly
      HighlightMod::HighlightInput badT{}; badT.type = 9;
      HighlightMod::HighlightInput badF{}; badF.type = 0; badF.charForm = 9;
      HighlightMod::HighlightInput badD{}; badD.type = HighlightMod::HL_TYPE_DIMENSION; badD.sourceParam = 9;
      bool invRej = (!HighlightMod::captureHighlightInBlob(b, badT, 200UL, 20261230UL)) &&
                    (!HighlightMod::captureHighlightInBlob(b, badF, 200UL, 20261230UL)) &&
                    (!HighlightMod::captureHighlightInBlob(b, badD, 200UL, 20261230UL));

      // Repeated 40-event stress -> bounded at 16, pinned landmarks preserved!
      for (uint16_t k = 0; k < 40; k++) {
        HighlightMod::HighlightInput st{};
        st.type = HighlightMod::HL_TYPE_CONTRACT; st.result = HighlightMod::HL_RES_CLEAR;
        st.charForm = 1; st.visualId = 5; st.score = (uint16_t)(k + 1U); st.sourceParam = (uint16_t)(k + 10U);
        HighlightMod::captureHighlightInBlob(b, st, 200UL + k * 40UL, 20261230UL);
      }
      bool bndOk = (b.count == HighlightMod::HIGHLIGHT_CAPACITY) && (b.evictedCount == 32UL) &&
                   (HighlightMod::countPinnedHighlights(b) == 2U);

      // V0->V1 migration & corruption recovery
      HighlightMod::HighlightBlobV0 v0{};
      v0.magic = HighlightMod::HIGHLIGHT_MAGIC_V0; v0.version = 0; v0.count = 1; v0.nextId = 7; v0.onceMask = 0x10UL;
      v0.items[0] = b.items[0];
      v0.items[0].id = 7;
      v0.checksum = HighlightMod::computeHighlightV0Checksum(v0);
      HighlightMod::HighlightBlob v1{};
      bool migOk = HighlightMod::migrateHighlightV0ToV1(v0, v1) &&
                   HighlightMod::validateAndRecoverHighlightBlob(v1) &&
                   v1.count == 1 && v1.nextId == 7 && v1.onceMask == 0x10UL;
      HighlightMod::HighlightBlob bad = v1; bad.items[0].type = 99;
      bool corOk = (!HighlightMod::validateAndRecoverHighlightBlob(bad)) && (bad.count == 0);

      bool ok = all8 && dup1 && dup2 && invRej && bndOk && migOk && corOk;
      Serial.printf("[HL-SELFTEST] all8=%d dup=%d/%d inv=%d bnd=%d mig=%d cor=%d -> %s\n",
                    all8, dup1, dup2, invRej, bndOk, migOk, corOk, ok ? "ALL_PASS" : "FAIL");
    } else {
      auto hs = highlights.summary();
      Serial.printf("[HL-CLI] cnt=%u/%u pin=%u rdy=%u nextId=%lu evict=%lu once=0x%08lX dirty=%d writes=%lu\n",
                    (unsigned)hs.count, (unsigned)HighlightMod::HIGHLIGHT_CAPACITY,
                    (unsigned)hs.pinnedCount, (unsigned)hs.readyCount,
                    (unsigned long)hs.nextId, (unsigned long)hs.evictedCount,
                    (unsigned long)hs.onceMask, hs.dirty ? 1 : 0, (unsigned long)hs.nvsWriteCount);
    }
    return;
  }
  if (cmd == "const" || cmd.startsWith("const ")) {
    String arg = (cmd.length() > 6) ? cmd.substring(6) : "status";
    arg.trim(); arg.toLowerCase();
    uint32_t now = millis();
    if (arg == "ui") {
      Serial.println(F("[WEB-FIRST] Constellation OLED UI removed in Phase 20 — use WebUI/API"));
    } else if (arg == "eval") {
      auto r = constellation.evaluateNow(now, true);
      auto cs = constellation.snapshot();
      Serial.printf("[CONST-CLI] eval -> changed=%d newMask=0x%03X xp=%u total=%u/12\n",
                    r.changed ? 1 : 0, (unsigned)r.newlyUnlockedMask, (unsigned)r.xpAwarded,
                    (unsigned)cs.unlockedCount);
    } else if (arg == "json" || arg.startsWith("json ")) {
      int off = (arg.length() > 5) ? arg.substring(5).toInt() : 0;
      if (off < 0 || off >= (int)ConstellationMod::CONST_NODE_COUNT) off = 0;
      char buf[896];
      int len = constellation.formatConstellationJson(buf, sizeof(buf), (uint8_t)off, 6);
      bool trunc = (len < 0) || ((size_t)len >= sizeof(buf));
      Serial.printf("[CONST-JSON] off=%d buf=%u len=%d truncated=%s\n%s\n",
                    off, (unsigned)sizeof(buf), len, trunc ? "YES" : "NO", buf);
    } else if (arg.startsWith("branch ")) {
      int sp = arg.indexOf(' ', 7);
      int p  = (sp > 7) ? arg.substring(7, sp).toInt() : -1;
      int v  = (sp > 7) ? arg.substring(sp + 1).toInt() : -1;
      bool ok = (p >= 0 && v >= 0) ? constellation.selectBranch((uint8_t)p, (uint8_t)v, now) : false;
      auto cs = constellation.snapshot();
      Serial.printf("[CONST-CLI] branch pair=%d val=%d -> %s (A:%u S:%u)\n",
                    p, v, ok ? "OK" : "REJECTED_OR_LOCKED",
                    (unsigned)cs.choiceAction, (unsigned)cs.choiceSpirit);
    } else if (arg == "reset") {
      bool ok = constellation.resetBuild(now, false);
      auto cs = constellation.snapshot();
      Serial.printf("[CONST-CLI] reset -> %s (A:%u S:%u resets=%u stars=%u/12)\n",
                    ok ? "OK" : "COOLDOWN_OR_EMPTY",
                    (unsigned)cs.choiceAction, (unsigned)cs.choiceSpirit,
                    (unsigned)cs.resetCount, (unsigned)cs.unlockedCount);
    } else if (arg == "save") {
      bool w = constellation.flushIfDirty(now);
      auto cs = constellation.snapshot();
      Serial.printf("[CONST-CLI] save -> %s (dirty=%d writes=%lu)\n",
                    w ? "WROTE" : "SKIPPED (clean)", cs.dirty ? 1 : 0, (unsigned long)cs.nvsWriteCount);
    } else if (arg == "selftest") {
      // Non-destructive on-chip test of DAG validation, cycle rejection, prerequisites,
      // exact-once rewards, exclusive branch choices, cooldown reset, corruption & V0->V1 migration!
      bool gValid = ConstellationMod::validateConstellationGraph();
      // Synthetic 3-node cycle & self-loop rejection check
      ConstellationMod::EdgePair cyc[3] = {
        { 2, ConstellationMod::CONST_NONE },
        { 0, ConstellationMod::CONST_NONE },
        { 1, ConstellationMod::CONST_NONE }
      };
      bool cycDet = ConstellationMod::graphHasCycle(cyc, 3);
      ConstellationMod::EdgePair selfL[1] = { { 0, ConstellationMod::CONST_NONE } };
      bool selfDet = ConstellationMod::graphHasCycle(selfL, 1);

      // Prerequisite enforcement: Star 5 requires Star 1 even if bosses/contracts criteria met
      ConstellationMod::ConstellationInputs partial{};
      partial.bossesCleared = 3; partial.contractsDone = 3; partial.masterContracts = 1; // NOT evoStage>=1 -> Star 0 locked!
      ConstellationMod::ConstellationBlob tb{}; tb.checksum = ConstellationMod::computeConstellationChecksum(tb);
      auto rEmpty = ConstellationMod::evaluateConstellationInBlob(tb, partial, 20261230UL);
      bool prereqBlk = (tb.unlockedMask == 0) && (!rEmpty.changed);

      // Full progression lights all 12 stars in topological order & claims XP exactly once
      ConstellationMod::ConstellationInputs full{};
      full.evoStage = 2; full.ascRank = 3; full.bondLevel = 4; full.resonanceRank = 3;
      full.storiesUnlocked = 5; full.storyCh5Done = true; full.exhibitsUnlocked = 16;
      full.achCount = 14; full.platinumCount = 3; full.bossesCleared = 3; full.cupsCompleted = 2;
      full.secretVaultOpen = true; full.worldSecrets = 5; full.worldEventsFound = 6;
      full.dimsDiscovered = 4; full.dimsCompleted = 2; full.altFormsUnlocked = 4;
      full.postcardsUnlocked = 10; full.contractsDone = 3; full.masterContracts = 1;
      auto rFull1 = ConstellationMod::evaluateConstellationInBlob(tb, full, 20261230UL);
      auto rFull2 = ConstellationMod::evaluateConstellationInBlob(tb, full, 20261230UL);
      bool fullOk = rFull1.changed && (tb.unlockedMask == 0x0FFFU) && rFull1.firstStarLit &&
                    rFull1.polarisLit && (rFull1.xpAwarded > 0) && (!rFull2.changed) && (rFull2.xpAwarded == 0);

      // Exclusive branch selection + cooldown reset (preserves permanent stars & claims!)
      uint32_t lastRst = 0;
      bool br1 = ConstellationMod::selectBranchChoiceInBlob(tb, 0, 1) && tb.choiceAction == 1;
      bool br2 = ConstellationMod::selectBranchChoiceInBlob(tb, 0, 2) && tb.choiceAction == 2;
      bool brBad = (!ConstellationMod::selectBranchChoiceInBlob(tb, 0, 3)) &&
                   (!ConstellationMod::selectBranchChoiceInBlob(tb, 2, 1));
      bool rstOk = ConstellationMod::resetBranchChoicesInBlob(tb, 100000UL, lastRst, false) &&
                   tb.choiceAction == 0 && tb.unlockedMask == 0x0FFFU && tb.rewardClaimMask == 0x0FFFU;
      bool rstCd = !ConstellationMod::resetBranchChoicesInBlob(tb, 110000UL, lastRst, false); // blocked inside 60s
      auto rPostRst = ConstellationMod::evaluateConstellationInBlob(tb, full, 20261230UL);
      bool noDupXp = (rPostRst.xpAwarded == 0);

      // V0->V1 migration + corruption recovery
      ConstellationMod::ConstellationBlobV0 v0{ ConstellationMod::CONST_MAGIC_V0, 0, 0, 0, 0, 0x001FU, 0x001FU, 0 };
      v0.checksum = ConstellationMod::computeConstellationV0Checksum(v0);
      ConstellationMod::ConstellationBlob v1{};
      bool migOk = ConstellationMod::migrateConstellationV0ToV1(v0, v1) &&
                   ConstellationMod::validateAndRecoverConstellationBlob(v1) &&
                   v1.unlockedMask == 0x001FU;
      ConstellationMod::ConstellationBlob bad = v1; bad.unlockedMask = 0x0800U; // Star 11 without prereqs!
      bool corOk = (!ConstellationMod::validateAndRecoverConstellationBlob(bad)) && (bad.unlockedMask == 0);

      bool allOk = gValid && cycDet && selfDet && prereqBlk && fullOk && br1 && br2 && brBad &&
                   rstOk && rstCd && noDupXp && migOk && corOk;
      Serial.printf("[CONST-SELFTEST] dag=%d cyc=%d/%d pre=%d full=%d br=%d rst=%d/%d noDup=%d mig=%d cor=%d -> %s\n",
                    gValid, cycDet, selfDet, prereqBlk, fullOk, (br1 && br2 && brBad),
                    rstOk, rstCd, noDupXp, migOk, corOk, allOk ? "ALL_PASS" : "FAIL");
    } else {
      auto cs = constellation.snapshot();
      Serial.printf("[CONST-CLI] stars=%u/%u mask=0x%03X elig=0x%03X build=[A:%u S:%u] polaris=%d resets=%u dirty=%d writes=%lu\n",
                    (unsigned)cs.unlockedCount, (unsigned)ConstellationMod::CONST_NODE_COUNT,
                    (unsigned)cs.unlockedMask, (unsigned)cs.eligibleMask,
                    (unsigned)cs.choiceAction, (unsigned)cs.choiceSpirit,
                    cs.polarisActive ? 1 : 0, (unsigned)cs.resetCount,
                    cs.dirty ? 1 : 0, (unsigned long)cs.nvsWriteCount);
    }
    return;
  }
  if (cmd == "dim" || cmd.startsWith("dim ")) {
    String arg = (cmd.length() > 4) ? cmd.substring(4) : "status";
    arg.trim(); arg.toLowerCase();
    uint32_t now = millis();
    if (arg == "ui") {
      Serial.println(F("[WEB-FIRST] Secret Dimensions OLED UI removed in Phase 20 — use WebUI/API"));
    } else if (arg == "json") {
      char buf[1024];
      int len = dimensions.formatDimensionsJson(buf, sizeof(buf));
      bool trunc = (len < 0) || ((size_t)len >= sizeof(buf));
      Serial.printf("[DIM-JSON] buf=%u len=%d truncated=%s\n%s\n",
                    (unsigned)sizeof(buf), len, trunc ? "YES" : "NO", buf);
    } else if (arg.startsWith("enter ")) {
      int did = arg.substring(6).toInt();
      bool ok = dimensions.enterDimension(did, now);
      DimensionMod::DimensionSnapshot ds = dimensions.snapshot();
      Serial.printf("[DIM-CLI] enter id=%d -> %s (disc=%u/%u comp=%u/%u)\n",
                    did, ok ? "ENTERED" : "LOCKED_OR_INVALID",
                    (unsigned)ds.discoveredCount, (unsigned)DimensionMod::DIM_COUNT,
                    (unsigned)ds.completedCount, (unsigned)DimensionMod::DIM_COUNT);
    } else if (arg.startsWith("point ")) {
      int sp = arg.indexOf(' ', 6);
      int did = (sp > 6) ? arg.substring(6, sp).toInt() : -1;
      int pid = (sp > 6) ? arg.substring(sp + 1).toInt() : -1;
      bool ok = (pid >= 0 && pid < DimensionMod::DIM_POINTS_PER_DIM)
                  ? dimensions.inspectDiscoveryPoint(did, (uint8_t)pid, now) : false;
      Serial.printf("[DIM-CLI] point dim=%d pt=%d -> %s (ptM=0x%X comp=%d)\n",
                    did, pid, ok ? "FOUND" : "UNCHANGED_OR_LOCKED",
                    (did >= 0 && did < DimensionMod::DIM_COUNT) ? (unsigned)dimensions.pointsMask((DimensionMod::DimensionId)did) : 0U,
                    (did >= 0 && did < DimensionMod::DIM_COUNT && dimensions.isCompleted((DimensionMod::DimensionId)did)) ? 1 : 0);
    } else if (arg.startsWith("special ")) {
      int did = arg.substring(8).toInt();
      bool ok = dimensions.performSpecialInteraction(did, now);
      Serial.printf("[DIM-CLI] special dim=%d -> %s (comp=%d)\n",
                    did, ok ? "TRIGGERED" : "UNCHANGED_OR_LOCKED",
                    (did >= 0 && did < DimensionMod::DIM_COUNT && dimensions.isCompleted((DimensionMod::DimensionId)did)) ? 1 : 0);
    } else if (arg == "save") {
      bool w = dimensions.flushIfDirty(now);
      DimensionMod::DimensionSnapshot ds = dimensions.snapshot();
      Serial.printf("[DIM-CLI] save -> %s (dirty=%d writes=%lu)\n",
                    w ? "WROTE" : "SKIPPED (clean)", ds.dirty ? 1 : 0, (unsigned long)ds.nvsWriteCount);
    } else if (arg == "selftest") {
      // Non-destructive on-chip test of ALL 4 unlock formulas, incomplete/invalid combos,
      // unlock persistence across path changes, reward deduplication, V0->V1 migration & corruption!
      DimensionMod::DimensionUnlockInputs empty{};
      bool tInvalid = (DimensionMod::computeEligibleMask(empty) == 0) &&
                      (!DimensionMod::isValidDimensionId(-1)) && (!DimensionMod::isValidDimensionId(4));

      // Dim 0: Explorer(2) + Res R1+ + 3 World Secrets (test incomplete + exact)
      DimensionMod::DimensionUnlockInputs d0 = empty;
      d0.evoPath = 2; d0.resonanceRank = 1; d0.worldSecretCount = 2; // missing 3rd secret
      bool d0Inc = !DimensionMod::meetsUnlockCondition(DimensionMod::DIM_ASTRAL_VAULT, d0);
      d0.worldSecretCount = 3;
      bool d0Ok  = DimensionMod::meetsUnlockCondition(DimensionMod::DIM_ASTRAL_VAULT, d0);

      // Dim 1: Winter Slv(2) + Rare World Evt(1) + Glacier Secret(bit 1)
      DimensionMod::DimensionUnlockInputs d1 = empty;
      d1.winterAchTier = 2; d1.rareWorldEventsFound = 1; d1.worldSecretMask = 0x01; // wrong area secret!
      bool d1Inc = !DimensionMod::meetsUnlockCondition(DimensionMod::DIM_CRYSTAL_ECHO, d1);
      d1.worldSecretMask = 0x02;
      bool d1Ok  = DimensionMod::meetsUnlockCondition(DimensionMod::DIM_CRYSTAL_ECHO, d1);

      // Dim 2: (Champion(3) or 3Boss+Vault) + BossSlayer Slv(2) + 1 Cup
      DimensionMod::DimensionUnlockInputs d2 = empty;
      d2.evoPath = 3; d2.bossAchTier = 1; d2.cupsCompleted = 1; // Bronze not enough
      bool d2Inc = !DimensionMod::meetsUnlockCondition(DimensionMod::DIM_NEON_NULL, d2);
      d2.bossAchTier = 2;
      bool d2Ok  = DimensionMod::meetsUnlockCondition(DimensionMod::DIM_NEON_NULL, d2);

      // Dim 3: Res R2+ + StoryCh5 + (Dreamer(4)/Guard(1) or Spotter Slv(2))
      DimensionMod::DimensionUnlockInputs d3 = empty;
      d3.resonanceRank = 2; d3.storyCh5Done = false; d3.evoPath = 4; // missing Story Ch5
      bool d3Inc = !DimensionMod::meetsUnlockCondition(DimensionMod::DIM_DREAM_GARDEN, d3);
      d3.storyCh5Done = true;
      bool d3Ok  = DimensionMod::meetsUnlockCondition(DimensionMod::DIM_DREAM_GARDEN, d3);

      // Unlock persistence across path change + exact-once XP deduplication
      DimensionMod::DimensionBlob tb{}; uint16_t xp1 = 0, xp2 = 0; bool f1 = false, f2 = false;
      bool ent1 = DimensionMod::discoverDimensionInBlob(tb, DimensionMod::DIM_ASTRAL_VAULT, d0, 20261230UL, &xp1, &f1);
      DimensionMod::DimensionUnlockInputs switched = d0; switched.evoPath = 3; // switched away from Explorer
      bool persistPath = DimensionMod::isDimensionAccessible(tb, DimensionMod::DIM_ASTRAL_VAULT, switched);
      bool ent2 = DimensionMod::discoverDimensionInBlob(tb, DimensionMod::DIM_ASTRAL_VAULT, switched, 20261230UL, &xp2, &f2);
      bool dedupOk = ent1 && f1 && (xp1 == 55) && ent2 && (!f2) && (xp2 == 0) && persistPath;

      // V0->V1 migration & corruption recovery
      DimensionMod::DimensionBlobV0 v0{ DimensionMod::DIM_MAGIC_V0, 0, 0x05, 0x01, 0x05, {7, 0, 3, 0}, 0 };
      v0.checksum = DimensionMod::computeDimensionV0Checksum(v0);
      DimensionMod::DimensionBlob v1{};
      bool migOk = DimensionMod::migrateDimensionV0ToV1(v0, v1) &&
                   DimensionMod::validateAndRecoverDimensionBlob(v1) &&
                   v1.discoveredMask == 0x05 && v1.completedMask == 0x01 && v1.pointMask[2] == 3;
      DimensionMod::DimensionBlob bad = v1; bad.completedMask = 0x0F; // invalid (> discoveredMask) + bad crc
      bool corOk = (!DimensionMod::validateAndRecoverDimensionBlob(bad)) && (bad.discoveredMask == 0);

      bool allOk = tInvalid && d0Inc && d0Ok && d1Inc && d1Ok && d2Inc && d2Ok && d3Inc && d3Ok && dedupOk && migOk && corOk;
      Serial.printf("[DIM-SELFTEST] inv=%d d0=%d/%d d1=%d/%d d2=%d/%d d3=%d/%d dedup=%d mig=%d cor=%d -> %s\n",
                    tInvalid, d0Inc, d0Ok, d1Inc, d1Ok, d2Inc, d2Ok, d3Inc, d3Ok, dedupOk, migOk, corOk,
                    allOk ? "ALL_PASS" : "FAIL");
    } else {
      DimensionMod::DimensionSnapshot ds = dimensions.snapshot();
      DimensionMod::DimensionUnlockInputs in = dimensions.buildUnlockInputs();
      Serial.printf("[DIM-CLI] disc=%u/%u comp=%u/%u elig=0x%X discM=0x%X compM=0x%X colM=0x%X pts=%u/12 dirty=%d writes=%lu | path=%u res=%u wSec=%u(0x%X) rEvt=%u boss=%u cups=%u vlt=%d wT=%u bT=%u sT=%u\n",
                    (unsigned)ds.discoveredCount, (unsigned)DimensionMod::DIM_COUNT,
                    (unsigned)ds.completedCount, (unsigned)DimensionMod::DIM_COUNT,
                    (unsigned)ds.eligibleMask, (unsigned)ds.discoveredMask,
                    (unsigned)ds.completedMask, (unsigned)ds.collectibleMask,
                    (unsigned)ds.totalPoints, ds.dirty ? 1 : 0, (unsigned long)ds.nvsWriteCount,
                    (unsigned)in.evoPath, (unsigned)in.resonanceRank, (unsigned)in.worldSecretCount,
                    (unsigned)in.worldSecretMask, (unsigned)in.rareWorldEventsFound,
                    (unsigned)in.bossesCleared, (unsigned)in.cupsCompleted,
                    in.secretVaultUnlocked ? 1 : 0, (unsigned)in.winterAchTier,
                    (unsigned)in.bossAchTier, (unsigned)in.secretSpotterTier);
    }
    return;
  }
  if (cmd == "timeline" || cmd.startsWith("timeline ")) {
    String arg = (cmd.length() > 9) ? cmd.substring(9) : "status";
    arg.trim(); arg.toLowerCase();
    uint32_t now = millis();
    if (arg == "ui") {
      Serial.println(F("[WEB-FIRST] Memory Timeline OLED UI removed in Phase 20 — use WebUI/API"));
    } else if (arg == "cards" || arg.startsWith("cards ")) {
      int off = (arg.length() > 6) ? arg.substring(6).toInt() : 0;
      if (off < 0 || off >= (int)TimelineMod::POSTCARD_COUNT) off = 0;
      char buf[896];
      int len = timeline.formatPostcardsJson(buf, sizeof(buf), (uint8_t)off, 6);
      bool trunc = (len < 0) || ((size_t)len >= sizeof(buf));
      Serial.printf("[TL-CARDS] off=%d buf=%u len=%d truncated=%s\n%s\n",
                    off, (unsigned)sizeof(buf), len, trunc ? "YES" : "NO", buf);
    } else if (arg == "json" || arg.startsWith("json ")) {
      int flt = (arg.length() > 5) ? arg.substring(5).toInt() : 0;
      if (flt < 0 || flt >= (int)TimelineMod::FILTER_COUNT) flt = 0;
      char buf[1024];
      int len = timeline.formatTimelineJson(buf, sizeof(buf), (TimelineMod::MemoryFilter)flt, 0, 8, true);
      bool trunc = (len < 0) || ((size_t)len >= sizeof(buf));
      Serial.printf("[TL-JSON] flt=%d buf=%u len=%d truncated=%s\n%s\n",
                    flt, (unsigned)sizeof(buf), len, trunc ? "YES" : "NO", buf);
    } else if (arg == "selftest") {
      // Non-destructive on-chip verification of V0->V1 migration, corruption recovery & full-permanent protection
      TimelineMod::TimelineBlobV0 v0{};
      v0.magic = TimelineMod::TIMELINE_MAGIC_V0; v0.version = 0; v0.count = 2; v0.nextSeq = 2;
      v0.permanentMask = (1ULL << (TimelineMod::EVT_FIRST_BOSS_WIN - 1U)) | (1ULL << (TimelineMod::EVT_FIRST_EVO_BUDDY - 1U));
      v0.records[0] = { TimelineMod::EVT_FIRST_BOSS_WIN, TimelineMod::MEM_CAT_BOSS, TimelineMod::MEM_SYS_BOSS,
                        TimelineMod::MEM_RAR_RARE, TimelineMod::MVIS_SWORD,
                        TimelineMod::MFLAG_PERMANENT | TimelineMod::MFLAG_FIRST_TIME, 0, 20261229UL, 1 };
      v0.records[1] = { TimelineMod::EVT_FIRST_EVO_BUDDY, TimelineMod::MEM_CAT_EVOLUTION, TimelineMod::MEM_SYS_EVOLUTION,
                        TimelineMod::MEM_RAR_RARE, TimelineMod::MVIS_SPARK,
                        TimelineMod::MFLAG_PERMANENT | TimelineMod::MFLAG_FIRST_TIME, 5, 20261230UL, 2 };
      v0.checksum = TimelineMod::computeTimelineV0Checksum(v0);
      TimelineMod::TimelineBlob v1{};
      bool migOk = TimelineMod::migrateTimelineV0ToV1(v0, v1) && TimelineMod::validateAndRecoverTimelineBlob(v1) &&
                   v1.count == 2 && TimelineMod::isPostcardUnlocked(v1, TimelineMod::PC_FIRST_BOSS) &&
                   TimelineMod::isPostcardUnlocked(v1, TimelineMod::PC_FIRST_EVO);
      TimelineMod::TimelineBlob bad = v1;
      bad.records[0].eventId ^= 0xFFFFU;
      bool corOk = (!TimelineMod::validateAndRecoverTimelineBlob(bad)) && (bad.count == 0) && (bad.version == 1);
      TimelineMod::TimelineBlob fullP{};
      for (uint16_t i = 0; i < TimelineMod::TIMELINE_CAPACITY; i++) {
        TimelineMod::recordMemoryInBlob(fullP, (uint16_t)(300U + i), TimelineMod::MEM_CAT_MILESTONE,
          TimelineMod::MEM_SYS_LEGACY, TimelineMod::MEM_RAR_LEGENDARY, TimelineMod::MVIS_CROWN,
          TimelineMod::MFLAG_PERMANENT, (uint8_t)i, 20261230UL);
      }
      bool permProt = (!TimelineMod::recordMemoryInBlob(fullP, 999, TimelineMod::MEM_CAT_ARCADE,
        TimelineMod::MEM_SYS_ARCADE, TimelineMod::MEM_RAR_COMMON, TimelineMod::MVIS_SPARK, 0, 0, 20261230UL)) &&
        (fullP.evictedCount == 0);
      Serial.printf("[TL-SELFTEST] migV0toV1=%s corruptRecov=%s fullPermProt=%s -> %s\n",
                    migOk ? "PASS" : "FAIL", corOk ? "PASS" : "FAIL", permProt ? "PASS" : "FAIL",
                    (migOk && corOk && permProt) ? "ALL_PASS" : "FAIL");
    } else if (arg == "save") {
      bool w = timeline.flushIfDirty(now);
      TimelineMod::TimelineSnapshot ts = timeline.snapshot();
      Serial.printf("[TL-CLI] save -> %s (dirty=%d writes=%lu)\n",
                    w ? "WROTE" : "SKIPPED (clean)", ts.dirty ? 1 : 0, (unsigned long)ts.nvsWriteCount);
    } else if (arg.startsWith("rec ")) {
      int eid = arg.substring(4).toInt();
      bool ok = (eid >= 1 && eid <= (int)TimelineMod::EVT_PERM_MAX)
                  ? timeline.recordCatalog((TimelineMod::MemoryEventId)eid, now, 0)
                  : false;
      Serial.printf("[TL-CLI] rec id=%d -> %s (cnt=%u/%u cards=%u/%u)\n",
                    eid, ok ? "RECORDED" : "DUP_OR_INVALID",
                    (unsigned)timeline.snapshot().memoryCount, (unsigned)TimelineMod::TIMELINE_CAPACITY,
                    (unsigned)timeline.snapshot().postcardCount, (unsigned)TimelineMod::POSTCARD_COUNT);
    } else if (arg.startsWith("ord ")) {
      int oid = arg.substring(4).toInt();
      uint16_t evId = (uint16_t)(TimelineMod::EVT_ORD_CUSTOM_BASE + (oid % 50));
      bool ok = timeline.recordOrdinary(evId, TimelineMod::MEM_CAT_MILESTONE,
                                        TimelineMod::MEM_SYS_PROGRESSION,
                                        TimelineMod::MEM_RAR_COMMON,
                                        TimelineMod::MVIS_SPARK, (uint8_t)(oid & 0xFF), now);
      Serial.printf("[TL-CLI] ord id=%u -> %s (cnt=%u/%u perm=%u evict=%lu)\n",
                    (unsigned)evId, ok ? "RECORDED" : "DUP_OR_FULL",
                    (unsigned)timeline.snapshot().memoryCount, (unsigned)TimelineMod::TIMELINE_CAPACITY,
                    (unsigned)timeline.snapshot().permanentCount,
                    (unsigned long)timeline.snapshot().evictedCount);
    } else {
      TimelineMod::TimelineSnapshot ts = timeline.snapshot();
      Serial.printf("[TL-CLI] mem=%u/%u perm=%u cards=%u/%u (mask=0x%03X) seq=%lu evict=%lu dirty=%d writes=%lu\n",
                    (unsigned)ts.memoryCount, (unsigned)TimelineMod::TIMELINE_CAPACITY,
                    (unsigned)ts.permanentCount,
                    (unsigned)ts.postcardCount, (unsigned)TimelineMod::POSTCARD_COUNT,
                    (unsigned)ts.postcardMask,
                    (unsigned long)ts.totalRecorded, (unsigned long)ts.evictedCount,
                    ts.dirty ? 1 : 0, (unsigned long)ts.nvsWriteCount);
    }
    return;
  }
  if (cmd == "resetprog" || cmd.startsWith("resetprog ")) {
    handleResetProgSerialCmd(cmd);
    return;
  }
  if (cmd == "backup" || cmd.startsWith("backup ")) {
    String arg = (cmd.length() > 7) ? cmd.substring(7) : "status";
    arg.trim(); arg.toLowerCase();
    uint32_t now = millis();
    if (arg == "stage_self") {
      bool ok = backup.stageSelfSnapshot(now);
      Serial.printf("[BAK-CLI] stage_self -> %s state=%s\n", ok ? "OK" : "ERR", BackupMod::restoreStateName(backup.state()));
    } else if (arg == "corrupt_test") {
      const char* badJson = "{\"fmt\":\"DB_BAK\",\"ver\":1,\"compat\":\"ESP32C3_V2\",\"sec\":{\"evo\":{\"xp\":1,\"lvl\":1,\"stg\":0}},\"crc\":\"deadbeef\"}";
      bool ok = backup.stageBackupJson(badJson, strlen(badJson), now);
      Serial.printf("[BAK-CLI] corrupt_test -> accepted=%d state=%s reason='%s'\n",
                    ok ? 1 : 0, BackupMod::restoreStateName(backup.state()), backup.preview().reason);
    } else if (arg == "confirm") {
      bool ok = backup.confirmRestore(now, true);
      Serial.printf("[BAK-CLI] confirm -> %s state=%s safeSnap=%d\n",
                    ok ? "OK" : "REJECTED", BackupMod::restoreStateName(backup.state()), backup.hasSafetySnapshot() ? 1 : 0);
    } else if (arg == "cancel") {
      backup.cancelRestore("Cancelled via CLI");
      if (appState == STATE_BACKUP_CONFIRM) enterState(STATE_PET);
      Serial.printf("[BAK-CLI] cancel -> state=%s\n", BackupMod::restoreStateName(backup.state()));
    } else {
      char buf[WebCompanion::BACKUP_JSON_BUF_SIZE];
      int len = webUI.formatBackupStatusJson(buf, sizeof(buf));
      bool trunc = (len < 0) || ((size_t)len >= sizeof(buf));
      Serial.printf("[BAK-JSON] buf=%u len=%d truncated=%s\n%s\n",
                    (unsigned)sizeof(buf), len, trunc ? "YES" : "NO", buf);
    }
    return;
  }
  if (cmd == "records") {
    recordsPage = 0;
    enterState(STATE_RECORDS);
    return;
  }
  if (cmd == "jsoncheck") {
    char buf[WebCompanion::STATUS_JSON_BUF_SIZE];
    int len = webUI.formatStatusJson(buf, sizeof(buf));
    bool trunc = (len < 0) || ((size_t)len >= sizeof(buf));
    Serial.printf("[JSON] buf=%u len=%d maxSeen=%u truncated=%s\n%s\n",
                  (unsigned)sizeof(buf), len, (unsigned)webUI.maxObservedJsonLen(),
                  trunc ? "YES" : "NO", buf);
    return;
  }
  if (cmd == "reboot") {
    Serial.println(F("[SYS] Rebooting ESP32-C3..."));
    Serial.flush();
    delay(80);
    ESP.restart();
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
void updatePetMode(const TouchEvents& ev, const ButtonEvents& btn, float dt, uint32_t nowMs) {
  // Wake from Quick Sleep on any touch or GPIO5 button press!
  if (quickSleepMode) {
    if (ev.tap || ev.pressed || btn.shortPress || btn.pressed) {
      setQuickSleep(false);
    }
    eyes.update(dt, nowMs);
    eyes.draw(oled, nowMs, 0.0f, false);
    BatteryMod::BatteryUi::drawMiniBar(oled, 1, 1, battery.telemetry(), nowMs);
    drawTopRightStatusIcons(oled, wifiMgr.state(), music.isConnected(), nowMs);
    oled.display();
    return;
  }

  // Safe Mode physical exit: deliberate dual hold (GPIO4 + GPIO5 >= 1500ms) restarts Normal Mode!
  if (recovery.isSafeMode() && ev.down && btn.down && ev.heldMs >= 1500 && btn.heldMs >= 1500) {
    uint32_t tok = recovery.stageOperation(RecoveryMod::ROP_RESTART_NORMAL, nowMs);
    recovery.confirmOperation(tok, nowMs, applySafeDefaultConfigOnly);
    return;
  }

  // Phase 25: Calendar physical reminder alert (dismisses on tap/btn or after 10s, non-blocking)
  if (activeCalRem.active) {
    if (ev.tap || btn.shortPress || (nowMs - activeCalRem.startMs) >= 10000UL) {
      activeCalRem.active = false;
      if (ev.tap || btn.shortPress) { sound.play(SFX_MENU_TICK); return; }
    }
  } else if (!recovery.isSafeMode() && !physicalHeldNow && !isGameplayActiveNow() && !pixelShop.isDisplaying()) {
    StudioMod::CalendarEvent remEv{};
    if (mailCal.pollNextPhysicalReminder(remEv)) {
      triggerCalReminderAlert(remEv, nowMs);
    }
  }

  // GPIO5 short press on Home Screen -> opens existing Media Control screen!
  if (btn.shortPress) {
    sound.play(SFX_MENU_OPEN);
    enterState(STATE_MUSIC);
    return;
  }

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
    evolution.awardEvent(EvolutionMod::XP_EVT_CUDDLE, nowMs);
    progression.onPetInteraction(nowMs);
    legacy.recordQualityInteraction(nowMs);
    personality.rememberCuddle(nowMs);
    setRobotEmotion(EMO_LOVE, true, 0);
    nextAutoMoodMs = nowMs + custom.scaleFormCuddleHoldMs(10000);
  }

  if (ev.released && wasCuddling) {
    wasCuddling = false;
    activeMainAnim = ANIM_EMOTION;
    eyes.setScene(SCENE_NONE);
    setRobotEmotion(EMO_HAPPY, false, 2400);
    nextAutoMoodMs = nowMs + 9000;
  }

  if (ev.tap) {
    if (custom.isSecretActive()) {
      custom.dismissSecret(nowMs);
    }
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
      evolution.awardEvent(EvolutionMod::XP_EVT_PET_TAP, nowMs);
      progression.onPetInteraction(nowMs);
    legacy.recordQualityInteraction(nowMs);
      PersonalityMod::PersonalityReaction pr =
        personality.react(PersonalityMod::PCTX_USER_TAP, nowMs, isLateNightHour());
      Emotion tapEmo = (Emotion)custom.resolveFormTapEmotion((uint8_t)pr.emotion, true);
      setRobotEmotion(tapEmo, false, custom.scaleReactionHoldMs(pr.holdMs));
      if (pr.sfx != SFX_NONE && custom.reactionIntensity() != CustomMod::REACT_SUBTLE) {
        sound.play(pr.sfx);
      }
    }
    nextAutoMoodMs = nowMs + custom.scaleFormIdleDurationMs(personality.scaleIdleDurationMs(9000));
  }

  if (moodReturnMs != 0 && nowMs >= moodReturnMs && !ev.down) {
    moodReturnMs = 0;
    activeMainAnim = ANIM_EMOTION;
    eyes.setScene(SCENE_NONE);
    Emotion idleBase = (custom.preferredExpression() != CustomMod::EXPR_CURIOUS)
                         ? (Emotion)custom.preferredEmotionRaw()
                         : personality.profile().defaultHomeEmotion;
    idleBase = (Emotion)custom.resolveFormHomeEmotion((uint8_t)idleBase, true);
    setRobotEmotion(idleBase, false);
  }

  if (settingAutoMood && !settingLocked && !recovery.isIsolated(RecoveryMod::ISO_AUTO_MOOD) &&
      !ev.down && moodReturnMs == 0 && nowMs >= nextAutoMoodMs) {
    idleTickCounter++;
    PersonalityMod::PersonalityType pType = personality.active();
    uint8_t favScene = custom.chooseFavoriteSceneId(idleTickCounter);
    if (favScene != 0) {
      activeMainAnim = ANIM_SCENE;
      eyes.setScene((ActivityScene)favScene);
      nextAutoMoodMs = nowMs + personality.scaleIdleDurationMs(7000);
    } else if (custom.shouldPickAnimalIdle(idleTickCounter, pType)) {
      AnimalMod::AnimalSceneId ani = custom.chooseIdleAnimalScene(idleTickCounter, pType);
      animals.setScene(ani);
      activeMainAnim = ANIM_ANIMAL;
      nextAutoMoodMs = nowMs + personality.scaleIdleDurationMs(7500);
      if (ani == AnimalMod::ANIMAL_PENGUIN_WINTER) {
        progression.onWinterSceneDiscovered(nowMs);
      }
    } else {
      PersonalityMod::PersonalityReaction ir =
        personality.react(PersonalityMod::PCTX_IDLE_TICK, nowMs, isLateNightHour());
      nextAutoMoodMs = nowMs + personality.scaleIdleDurationMs(ir.holdMs ? ir.holdMs : 4500);
      if (ir.preferScene && ir.scene != SCENE_NONE) {
        activeMainAnim = ANIM_SCENE;
        eyes.setScene(ir.scene);
      } else {
        activeMainAnim = ANIM_EMOTION;
        eyes.setScene(SCENE_NONE);
        setRobotEmotion(ir.emotion, !personality.profile().subtleFeedback);
      }
    }
  }

  // Evaluate local Secret Surprise Events strictly on Home Pet Mode when safe!
  bool safeForSecrets = (!quickSleepMode && !wasCuddling && activeMainAnim != ANIM_ANIMAL &&
                         !recovery.isIsolated(RecoveryMod::ISO_SECRETS));
  custom.updateSecrets(nowMs, safeForSecrets);

  float menuProg = (ev.down && ev.heldMs > 850)
    ? constrain((float)(ev.heldMs - 850) / (float)(TOUCH_EXIT_HOLD_MS - 850), 0.0f, 1.0f)
    : 0.0f;

  // Render Home Screen (or active Pixel Workshop artwork when displayed safely in Pet Mode!)
  if (pixelShop.isDisplaying()) {
    pixelShop.renderActiveIfShown(oled);
  } else if (activeMainAnim == ANIM_ANIMAL) {
    animals.update(dt, nowMs);
    animals.render(oled, nowMs, false);
    if (menuProg > 0.02f) {
      int16_t barW = (int16_t)roundf(menuProg * 84.0f);
      oled.fillRect(20, 0, 88, 9, SSD1306_BLACK);
      oled.drawRect(21, 1, 86, 7, SSD1306_WHITE);
      if (barW > 0) oled.fillRect(22, 2, barW, 5, SSD1306_WHITE);
    }
  } else {
    eyes.update(dt, nowMs);
    eyes.draw(oled, nowMs, menuProg, false);
    custom.renderHomeOverlays(oled, activeMainAnim == ANIM_EMOTION, nowMs, (uint8_t)eyes.getEmotion());
    if (activeMainAnim == ANIM_EMOTION && !ev.down && !quickSleepMode &&
        !recovery.isIsolated(RecoveryMod::ISO_LIFE)) {
      life.renderOverlay(oled, nowMs, !progression.hasActiveToast(nowMs));
    }
  }

  // Keep compact Battery mini-bar & top-right Wi-Fi + BLE icons anchored cleanly!
  BatteryMod::BatteryUi::drawMiniBar(oled, 1, 1, battery.telemetry(), nowMs);
  if (recovery.isSafeMode()) {
    // Lightweight Safe Mode OLED indicator (no complex recovery dashboard!)
    oled.fillRect(47, 0, 30, 9, SSD1306_WHITE);
    oled.setTextColor(SSD1306_BLACK);
    oled.setTextSize(1);
    oled.setCursor(50, 1);
    oled.print(F("SAFE"));
    oled.setTextColor(SSD1306_WHITE);
  }
  drawTopRightStatusIcons(oled, wifiMgr.state(), music.isConnected(), nowMs);
  BatteryMod::BatteryUi::drawLowOverlayIfNeeded(oled, battery.telemetry(), nowMs);
  drawConnectivityToastIfActive(oled, nowMs);
  if (activeCalRem.active) {
    drawCalReminderCard(oled, nowMs);
  }
  if (!progression.hasActiveToast(nowMs)) {
    personality.drawCaptionIfActive(oled, nowMs);
  }
  progressionUI.drawToastIfActive(oled, nowMs);
  oled.display();
}

// ============================================================================
// Setup & Main 60 FPS Loop
// ============================================================================
void setup() {
  Serial.begin(115200);
  delay(250);

  nvsInitOk = prefs.begin("mini_agent", false);
  settingAutoMood = prefs.getBool("automood", true);
  settingDimMode  = prefs.getBool("dim", false);
  petCuddles      = prefs.getUInt("cuddles", 0);
  if (prefs.isKey("fav_track")) {
    int32_t savedFav = prefs.getInt("fav_track", (int32_t)Lyrics::DEFAULT_PLAYLIST_IDX);
    if (!Lyrics::isValidPlaylistIndex(savedFav)) {
      uint8_t safeIdx = Lyrics::sanitizePersistedIndex(savedFav, Lyrics::DEFAULT_PLAYLIST_IDX);
      prefs.putInt("fav_track", (int32_t)safeIdx);
      Serial.printf("[FAV] Boot sanitized invalid fav_track %ld -> %u\n", (long)savedFav, (unsigned)safeIdx);
    }
  }

  touch.begin();
  navBtn.begin();
  recovery.beginEarlyBoot(nvsInitOk);
  if (recovery.isSafeMode()) {
    // Safe in-memory display/sleep override (never wipes user NVS!)
    settingDimMode = false;
    quickSleepMode = false;
    settingLocked  = false;
  }
  sound.begin();
  sound.setMuted(prefs.getBool("muted", false));

  scanI2CAndInitOLED();
  eyes.begin();
  Serial.printf("[HEAP] Post-OLED   : free=%lu maxBlk=%lu\n", (unsigned long)ESP.getFreeHeap(), (unsigned long)ESP.getMaxAllocHeap());

  games.begin(&prefs, &sound);
  games.setResultCallback(onGame1PResult);
  games.setStartCallback(onGame1PStart);
  games2P.begin(&sound);
  games2P.setResultCallback(onGame2PResult);
  pomodoro.begin(&sound);
  pomodoro.setFocusCallback(onPomodoroFocus);
  stopwatch.begin(&sound);
  quotes.begin(&sound);
  tools.begin(&sound);
  tools.setTempoCallback(applyTempoBpm, activeTempoBpm);

  // Initialize BLE first, then Wi-Fi + LwIP, then LittleFS + WebUI so heap packs cleanly!
  music.begin(&sound);
  Serial.printf("[HEAP] Post-BLE    : free=%lu maxBlk=%lu\n", (unsigned long)ESP.getFreeHeap(), (unsigned long)ESP.getMaxAllocHeap());

  Lyrics::LyricsConfig lcfg;
  lcfg.transitionDurationMs = 500;
  lcfg.syncOffsetMs         = 0;
  lcfg.transitionStyle      = Lyrics::TRANS_MORPH;
  lcfg.maxWordsPerChunk     = 4;
  lyrics.begin(lcfg);

  wifiMgr.setStateCallback(onWifiStateChanged);
  wifiMgr.begin(DEFAULT_UTC_OFFSET_SEC);
  wifiUI.begin(&wifiMgr, &sound);
  deskClock.begin(&prefs, &sound, &wifiMgr);
  Serial.printf("[HEAP] Post-WiFi   : free=%lu maxBlk=%lu\n", (unsigned long)ESP.getFreeHeap(), (unsigned long)ESP.getMaxAllocHeap());

  // Mount LittleFS cleanly on the existing 896 KB `spiffs` partition AFTER BLE+Wi-Fi (NEVER stores images in NVS!)
  studioFsOk = LittleFS.begin(true, "/littlefs", 2, "spiffs");
  Serial.printf("[FS] LittleFS(spiffs): %s used=%u/%u B\n",
                studioFsOk ? "OK" : "FAIL",
                studioFsOk ? (unsigned)LittleFS.usedBytes() : 0U,
                studioFsOk ? (unsigned)LittleFS.totalBytes() : 0U);
  pixelShop.begin(studioFsOk);
  musicStudio.begin(studioFsOk);
  mailCal.begin(studioFsOk);
  knowPair.begin();
  {
    StudioMod::DeskSequenceModule::Hooks sHooks;
    sHooks.checkRemoteAllowed = checkWebRemoteAllowed;
    sHooks.onDeskProfile      = onWebDeskProfile;
    sHooks.onScene            = onSeqScene;
    sHooks.onEmotion          = onSeqEmotion;
    sHooks.onOledDim          = onSeqOledDim;
    sHooks.onAutoMood         = onSeqAutoMood;
    sHooks.onMelodyPreset     = onSeqMelodyPreset;
    sHooks.onPixelShow        = onSeqPixelShow;
    deskSeq.begin(studioFsOk, sHooks);
  }

  BatteryMod::BatteryConfig bcfg;
  bcfg.adcPin            = PIN_BATT_ADC;
  bcfg.chrgPin           = PIN_BATT_CHRG;
  bcfg.stdbyPin          = PIN_BATT_STDBY;
  bcfg.dividerRatio      = BATT_DIVIDER_RATIO;
  bcfg.calibrationFactor = BATT_CAL_FACTOR;
  battery.begin(bcfg);
  battery.setStateCallback(onBatteryStateChange);
  batteryUI.begin(&battery, &sound);

  timeline.begin();
  highlights.begin();

  evolution.begin();
  evolution.setLevelUpCallback(onEvolutionLevelUp);
  evolution.setAscensionCallback(onEvolutionAscended);
  evolution.setPathSwitchCallback(onEvolutionPathSwitched);
  evolutionUI.begin(&evolution, &sound);

  personality.begin();
  personality.setEvolutionContext((uint8_t)evolution.stage(), evolution.level());
  personality.setChangeCallback(onPersonalityChanged);
  personalityUI.begin(&personality, &sound);
  eyes.setEmotion(personality.profile().defaultHomeEmotion);

  progression.begin(&evolution, &personality);
  progression.setToastCallback(onProgressionToast);
  progression.setAchievementTierCallback(onAchievementTierForTimeline);
  progressionUI.begin(&progression, &sound);

  animals.begin();
  custom.begin(&evolution, &personality);
  custom.setSecretTriggerCallback(onSecretEventTriggered);
  customUI.begin(&custom, &sound, &eyes);

  boss.begin(&sound, &evolution, &personality, &progression);
  boss.setResultCallback(onBossResultForArcade);
  world.begin(&sound, &evolution, &personality, &progression, &boss);
  world.setDiscoveryCallbacks(onWorldSecretForTimeline, onWorldEventForTimeline);
  arcade.begin(&sound, &evolution, &personality, &progression, &boss, &world);
  arcade.setTimelineCallbacks(onCupCompleteForTimeline, onSecretVaultForTimeline);
  secretRoom.begin(&arcade, &sound, &evolution, &personality, &progression, &boss, &world);

  // Sync cross-module cumulative counters into 4-tier Mastery cleanly on boot (idempotent!)
  {
    BossMod::BossSnapshot     bs = boss.snapshot();
    ArcadeMod::ArcadeSnapshot as = arcade.snapshot();
    WorldMod::WorldSnapshot   ws = world.snapshot();
    progression.syncExternalStats(bs.totalWins, bs.defeatedMask, as.cupsCompleted,
                                  as.secretUnlocked, as.challengeDone, ws.discoveryCount,
                                  ProgressionMod::popcount32(as.modClearedMask), millis());
  }
  legacy.setMilestoneCallbacks(onBondForTimeline, onResonanceForTimeline, onStoryForTimeline);
  legacy.begin(&evolution, &personality, &progression, &boss, &world, &arcade);
  webUI.setLegacy(&legacy);
  {
    LegacyMod::LegacySnapshot ls = legacy.snapshot();
    custom.setIdentitySignals((uint8_t)ls.bondLevel, (uint8_t)ls.resonanceRank,
                              boss.snapshot().clearedCount, world.snapshot().discoveryCount,
                              progression.unlockedCount());
  }
  ghost.begin(&personality);
  legacy.setGhost(&ghost);
  webUI.setGhost(&ghost);
  {
    BackupMod::BackupModule::LiveRefs bRefs;
    bRefs.evo           = &evolution;
    bRefs.pers          = &personality;
    bRefs.prog          = &progression;
    bRefs.cust          = &custom;
    bRefs.boss          = &boss;
    bRefs.world         = &world;
    bRefs.arcade        = &arcade;
    bRefs.legacy        = &legacy;
    bRefs.ghost         = &ghost;
    bRefs.games         = &games;
    bRefs.flushAll      = flushAllModules;
    bRefs.onNeedConfirm = onBackupNeedConfirm;
    bRefs.onApplied     = onBackupApplied;
    backup.begin(bRefs);
    backupUI.begin(&backup, &sound);
    webUI.setBackup(&backup);
  }
  {
    LifeMod::LifeModule::Refs lRefs;
    lRefs.eyes   = &eyes;
    lRefs.sound  = &sound;
    lRefs.evo    = &evolution;
    lRefs.pers   = &personality;
    lRefs.prog   = &progression;
    lRefs.world  = &world;
    lRefs.arcade = &arcade;
    lRefs.boss   = &boss;
    lRefs.legacy = &legacy;
    lRefs.ghost  = &ghost;
    life.begin(lRefs);
    webUI.setLife(&life, buildLifeContext);
  }
  {
    DiagMod::DiagnosticsModule::Refs dRefs;
    dRefs.wifi    = &wifiMgr;
    dRefs.ble     = &music;
    dRefs.battery = &battery;
    dRefs.sound   = &sound;
    diag.begin(dRefs, oledInitOk, oledI2cAddr, nvsInitOk);
    diagUI.begin(&diag, &sound);
    webUI.setDiagnostics(&diag);
  }
  {
    DimensionMod::DimensionModule::Refs dimRefs;
    dimRefs.evo      = &evolution;
    dimRefs.legacy   = &legacy;
    dimRefs.world    = &world;
    dimRefs.prog     = &progression;
    dimRefs.boss     = &boss;
    dimRefs.arcade   = &arcade;
    dimRefs.timeline = &timeline;
    dimRefs.sfx      = &sound;
    dimensions.setHighlightCallback(onDimensionForHighlight);
    dimensions.begin(dimRefs);
    contracts.begin(&evolution, &timeline, &sound);
    contractUI.begin(&contracts, &sound);
    custom.setFormSignals(legacy.isStoryUnlocked(4), arcade.snapshot().cupsCompleted,
                          progression.platinumCount(),
                          (uint8_t)progression.tierOf(ProgressionMod::ACH_FOCUS_MASTER),
                          (uint8_t)progression.tierOf(ProgressionMod::ACH_WINTER_FRIEND),
                          (uint8_t)progression.tierOf(ProgressionMod::ACH_BOSS_SLAYER),
                          dimensions.snapshot().discoveredCount);
    {
      ConstellationMod::ConstellationModule::Refs cRefs;
      cRefs.evo       = &evolution;
      cRefs.legacy    = &legacy;
      cRefs.prog      = &progression;
      cRefs.boss      = &boss;
      cRefs.arcade    = &arcade;
      cRefs.world     = &world;
      cRefs.dims      = &dimensions;
      cRefs.custom    = &custom;
      cRefs.timeline  = &timeline;
      cRefs.contracts = &contracts;
      cRefs.sfx       = &sound;
      constellation.setHighlightCallback(onConstellationForHighlight);
      constellation.begin(cRefs);
    }
  }
  {
    SmartDeskMod::SmartDeskModule::Refs sdRefs;
    sdRefs.prefs = &prefs;
    sdRefs.music = &music;
    sdRefs.wifi  = &wifiMgr;
    sdRefs.life  = &life;
    sdRefs.pers  = &personality;
    sdRefs.sound = &sound;
    smartDesk.begin(sdRefs);
    smartDeskUI.begin(&smartDesk, &sound);
    webUI.setSmartDesk(&smartDesk, onWebDeskProfile, getWebDeskState);
  }

  WebCompanion::Hooks webHooks;
  webHooks.onMode        = onWebMode;
  webHooks.onEmo         = onWebEmo;
  webHooks.onScene       = onWebScene;
  webHooks.onAnimal           = onWebAnimal;
  webHooks.onBossStart        = onWebBossStart;
  webHooks.onWorldVisit       = onWebWorldVisit;
  webHooks.onArcadeStart      = onWebArcadeStart;
  webHooks.onGameCtrl         = onWebGameCtrl;
  webHooks.checkRemoteAllowed = checkWebRemoteAllowed;
  webHooks.onTool             = onWebTool;
  webHooks.onGame        = onWebGame;
  webHooks.onShowcase    = onWebShowcase;
  webHooks.onTempo       = onWebTempo;
  webHooks.onFav         = onWebFav;
  webHooks.onSleep       = onWebSleep;
  webHooks.isBleOnline     = isWebBleConnected;
  webHooks.getActiveAnim   = getWebActiveAnimName;
  webHooks.getGameMode     = getWebGameMode;
  webHooks.getPingPongMode = getWebPingPongMode;
  webHooks.isAutoCycle     = isWebAutoCycle;
  webHooks.isLocked      = isWebLocked;
  webHooks.isQuickSleep  = isWebQuickSleep;
  webHooks.isGamePaused  = isWebGamePaused;
  webHooks.getTempoBpm   = getWebTempoBpm;
  webHooks.getEmo        = getWebEmo;
  webHooks.getScene      = getWebScene;
  webHooks.getAnimal     = getWebAnimal;
  webHooks.getMainKind   = getWebMainKind;
  webHooks.getHighScore  = getWebHighScore;
  {
    WebCompanion::Phase23Backends p23;
    p23.timeline            = &timeline;
    p23.dims                = &dimensions;
    p23.contracts           = &contracts;
    p23.constellation       = &constellation;
    p23.highlights          = &highlights;
    p23.recovery            = &recovery;
    p23.pixelShop           = &pixelShop;
    p23.musicStudio         = &musicStudio;
    p23.mailCal             = &mailCal;
    p23.knowPair            = &knowPair;
    p23.deskSeq             = &deskSeq;
    p23.restoreCfgCb        = applySafeDefaultConfigOnly;
    p23.runRecoveryCheckCb  = onRunRecoveryCheckFromWeb;
    p23.isGameplayActiveCb  = isGameplayActiveNow;
    p23.isAudioBusyCb       = isAudioBusyForWeb;
    p23.isAudioMutedCb      = isAudioMutedForWeb;
    p23.onShowPixelOnPetCb  = onShowPixelOnPet;
    webUI.setPhase23Backends(p23);
  }
  webUI.begin(&lyrics, &wifiMgr, &battery, &evolution, &personality, &progression, &custom, &boss, &world, &arcade, webHooks);
  Serial.printf("[HEAP] Post-WebUI  : free=%lu maxBlk=%lu\n", (unsigned long)ESP.getFreeHeap(), (unsigned long)ESP.getMaxAllocHeap());

  eyes.draw(oled, millis(), 0.0f, true);
  sound.play(SFX_BOOT);

  recovery.finalizeStartupChecks(
    nvsInitOk, oledInitOk, oledI2cAddr,
    true, sound.isMuted(),
    nvsInitOk ? prefs.getInt("fav_track", (int32_t)Lyrics::DEFAULT_PLAYLIST_IDX) : -1,
    activeTempoBpm, true, true, millis());

  nextAutoMoodMs = millis() + personality.scaleIdleDurationMs(5500);
  lastFrameUs    = micros();

  Serial.println(F("\n========================================"));
  Serial.println(F("  DeskBuddy v2.0.0 - Ready! (60 FPS)"));
  Serial.println(F("  Evolution Complete + Creative Studio"));
  Serial.println(F("========================================"));
}

void loop() {
  uint32_t nowMs = millis();
  uint32_t nowUs = micros();

  sound.update(nowMs);
  handleSerial();
  battery.update(nowMs);
  backup.service(nowMs);
  // Safe, rate-limited NVS persistence strictly OUTSIDE 60 FPS render paths!
  // Skip flushing RAM state once a confirmed restore is waiting to reboot.
  if (!backup.isRebootPending() && !recovery.isRebootPending()) {
    evolution.service(nowMs);
    personality.service(nowMs);
    progression.service(nowMs);
    custom.setIdentitySignals((uint8_t)legacy.bondLevel(), (uint8_t)legacy.resonanceRank(),
                              boss.snapshot().clearedCount, world.snapshot().discoveryCount,
                              progression.unlockedCount());
    custom.setFormSignals(legacy.isStoryUnlocked(4), arcade.snapshot().cupsCompleted,
                          progression.platinumCount(),
                          (uint8_t)progression.tierOf(ProgressionMod::ACH_FOCUS_MASTER),
                          (uint8_t)progression.tierOf(ProgressionMod::ACH_WINTER_FRIEND),
                          (uint8_t)progression.tierOf(ProgressionMod::ACH_BOSS_SLAYER),
                          dimensions.snapshot().discoveredCount);
    custom.service(nowMs);
    boss.service(nowMs);
    if (!recovery.isIsolated(RecoveryMod::ISO_WORLD_EVENTS)) world.service(nowMs);
    arcade.service(nowMs);
    legacy.service(nowMs);
    ghost.service(nowMs);
    timeline.service(nowMs);
    dimensions.service(nowMs);
    contracts.service(nowMs);
    if (!recovery.isIsolated(RecoveryMod::ISO_CONSTELLATION)) constellation.service(nowMs);
    if (!recovery.isIsolated(RecoveryMod::ISO_HIGHLIGHTS))    highlights.service(nowMs);
  }
  recovery.service(nowMs, wifiMgr.state() == WifiMod::WIFI_STATE_CONNECTED,
                   music.isConnected(), !backup.isRebootPending());
  pixelShop.service(nowMs);
  musicStudio.service(nowMs, isGameplayActiveNow(), sound.isActive(), sound.isMuted());
  mailCal.service(nowMs);
  knowPair.service(nowMs);
  diag.service(nowMs, !backup.isRebootPending());
  smartDesk.service(nowMs, !backup.isRebootPending());
  if (!battery.shouldShutdownHeavyTasks()) {
    wifiMgr.update(nowMs);
    webUI.update();
  }

  uint32_t dtUs = nowUs - lastFrameUs;
  if (dtUs < FRAME_INTERVAL_US) return;
  lastFrameUs = nowUs;
  float dtSec = min(dtUs * 1e-6f, 0.08f);

  TouchEvents  ev  = touch.update(nowMs);
  ButtonEvents btn = navBtn.update(nowMs);
  diag.observeInputs(ev, btn);

  // Device-First Physical Input Priority Tracking (always overrides incoming remote commands & autonomous acts!)
  physicalHeldNow = (ev.down || btn.down);
  if (physicalHeldNow || ev.tap || ev.selectHold || ev.exitHold || ev.hold800 ||
      btn.shortPress || btn.hold800) {
    lastPhysicalInputMs = nowMs;
    if (pixelShop.isDisplaying()) pixelShop.dismissDisplay();
    life.onUserInterrupt(nowMs);
    personality.noteUserActivity(nowMs, appState == STATE_PET);
  }

  if (!recovery.isIsolated(RecoveryMod::ISO_LIFE)) {
    life.update(buildLifeContext(nowMs), nowMs);
  }

  switch (appState) {
    case STATE_PET:
      updatePetMode(ev, btn, dtSec, nowMs);
      break;

    case STATE_MAIN_MENU:
      if (ev.exitHold || btn.shortPress) { sound.play(SFX_MENU_BACK); enterState(STATE_PET); break; }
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
          case 4: enterState(STATE_EVOLUTION); break;
          case 5: enterState(STATE_PERSONALITY); break;
          case 6: enterState(STATE_ACHIEVEMENTS); break;
          case 7: enterState(STATE_MISSIONS); break;
          case 8: animals.setScene(AnimalMod::ANIMAL_PENGUIN_WINTER); enterState(STATE_ANIMALS); break;
          case 9: enterState(STATE_CUSTOMIZE); break;
          case 10: enterState(STATE_GAMES_MODE); break;
          case 11: enterState(STATE_SCENES_MENU); break;
          case 12: enterState(STATE_POMODORO); break;
          case 13: enterState(STATE_STOPWATCH); break;
          case 14: enterState(STATE_CLOCK); break;
          case 15: enterState(STATE_QUOTES); break;
          case 16: enterState(STATE_TOOLS_MENU); break;
          case 17: enterState(STATE_SETTINGS_MENU); break;
          case 18: boss.enterHub(); enterState(STATE_BOSS); break;
          case 19: world.enterMap(); enterState(STATE_WORLD); break;
          default: enterState(STATE_PET); break;
        }
        break;
      }
      drawAnimatedMainMenu(ev, dtSec, nowMs);
      break;

    case STATE_WIFI:
      if (btn.shortPress || wifiUI.updateAndDraw(oled, ev, nowMs, music.isConnected())) {
        if (btn.shortPress) sound.play(SFX_MENU_BACK);
        enterState(STATE_MAIN_MENU, 2);
      }
      break;

    case STATE_BATTERY:
      if (btn.shortPress || batteryUI.updateAndDraw(oled, ev, nowMs)) {
        if (btn.shortPress) {
          if (battery.isMock() && battery.state() == BatteryMod::BATT_CRITICAL_SHUTDOWN) battery.clearMock();
          sound.play(SFX_MENU_BACK);
        }
        enterState(STATE_MAIN_MENU, 3);
      }
      break;

    case STATE_EVOLUTION:
      if (btn.shortPress || evolutionUI.updateAndDraw(oled, ev, nowMs)) {
        if (btn.shortPress) sound.play(SFX_MENU_BACK);
        enterState(STATE_MAIN_MENU, 4);
      }
      break;

    case STATE_PERSONALITY:
      if (btn.shortPress || personalityUI.updateAndDraw(oled, ev, nowMs)) {
        if (btn.shortPress) sound.play(SFX_MENU_BACK);
        enterState(STATE_MAIN_MENU, 5);
      }
      break;

    case STATE_ACHIEVEMENTS:
      if (btn.shortPress || progressionUI.updateAndDrawAchievements(oled, ev, nowMs)) {
        if (btn.shortPress) sound.play(SFX_MENU_BACK);
        enterState(STATE_MAIN_MENU, 6);
      }
      break;

    case STATE_MISSIONS:
      if (btn.shortPress || progressionUI.updateAndDrawMissions(oled, ev, nowMs)) {
        if (btn.shortPress) sound.play(SFX_MENU_BACK);
        enterState(STATE_MAIN_MENU, 7);
      }
      break;

    case STATE_ANIMALS:
      if (ev.exitHold || btn.shortPress) { sound.play(SFX_MENU_BACK); enterState(STATE_MAIN_MENU, 8); break; }
      if (ev.tap) {
        animals.nextScene();
        if (animals.activeScene() == AnimalMod::ANIMAL_PENGUIN_WINTER) {
          progression.onWinterSceneDiscovered(nowMs);
        }
        sound.play(SFX_MENU_TICK);
      }
      animals.update(dtSec, nowMs);
      animals.render(oled, nowMs, true);
      drawTopRightStatusIcons(oled, wifiMgr.state(), music.isConnected(), nowMs);
      BatteryMod::BatteryUi::drawLowOverlayIfNeeded(oled, battery.telemetry(), nowMs);
      progressionUI.drawToastIfActive(oled, nowMs);
      drawAppExitBar(oled, ev);
      oled.display();
      break;

    case STATE_CUSTOMIZE:
      if (btn.shortPress || customUI.updateAndDraw(oled, ev, nowMs)) {
        if (btn.shortPress) sound.play(SFX_MENU_BACK);
        enterState(STATE_MAIN_MENU, 9);
      }
      break;

    case STATE_BOSS:
      if (boss.updateAndDraw(oled, ev, btn, dtSec, nowMs)) {
        enterState(STATE_MAIN_MENU, 18);
      }
      break;

    case STATE_WORLD:
      if (world.updateAndDraw(oled, ev, btn, dtSec, nowMs)) {
        enterState(STATE_MAIN_MENU, 19);
      }
      break;

    case STATE_CHAMPIONSHIP: {
      uint8_t act = arcade.updateAndDraw(oled, ev, btn, nowMs);
      if (act == 1) {
        enterState(STATE_GAMES_MODE, 2);
      } else if (act == 2) {
        GameId g = arcade.currentRoundGame1P();
        ArcadeMod::GameModifier em = arcade.effectiveModifierForRound(g);
        games.setModifier((uint8_t)em);
        games.setReactionTag("");
        games.start(g);
        enterState(STATE_GAME_PLAY);
      } else if (act == 3) {
        Game2PId g2 = arcade.currentRoundGame2P();
        games2P.setReactionTag("");
        games2P.start(g2);
        enterState(STATE_GAME_2P_PLAY);
      } else if (act == 4) {
        boss.startBossStrict((int32_t)arcade.currentBossRushStage(), nowMs);
        enterState(STATE_BOSS);
      } else if (act == 5) {
        secretRoom.enter(nowMs);
        enterState(STATE_SECRET_ROOM);
      }
      break;
    }

    case STATE_SECRET_ROOM:
      if (secretRoom.updateAndDraw(oled, ev, btn, petCuddles, nowMs)) {
        arcade.enterHub();
        enterState(STATE_CHAMPIONSHIP);
      }
      break;

    case STATE_LYRICS:
      if (ev.exitHold || btn.shortPress) { sound.play(SFX_MENU_BACK); enterState(STATE_MAIN_MENU, 0); break; }
      if (ev.tripleTap) {
        lyrics.cycleTransitionStyle();
        sound.play(SFX_SCORE);
      } else if (ev.tap) {
        lyrics.nextCue(nowMs);
        sound.play(SFX_MENU_TICK);
      }
      if (ev.selectHold) {
        lyrics.nextSampleTrack();
        applyTempoBpm(lyrics.tempoBpm());
        evolution.awardEvent(EvolutionMod::XP_EVT_LYRICS_TRACK, nowMs);
        sound.play(SFX_MENU_SELECT);
      }
      if (!lyrics.shouldActivate()) { enterState(STATE_PET); break; }
      lyrics.update(dtSec, nowMs);
      lyrics.render(oled, nowMs, false);
      drawTopRightStatusIcons(oled, wifiMgr.state(), music.isConnected(), nowMs);
      BatteryMod::BatteryUi::drawLowOverlayIfNeeded(oled, battery.telemetry(), nowMs);
      drawAppExitBar(oled, ev);
      oled.display();
      break;

    case STATE_MUSIC:
      if (btn.shortPress) { sound.play(SFX_MENU_BACK); enterState(STATE_PET); break; }
      if (music.updateAndDraw(oled, ev, nowMs)) enterState(STATE_MAIN_MENU, 1);
      break;

    case STATE_GAMES_MODE: {
      const uint8_t cnt = 7;
      if (ev.exitHold || ev.hold800 || btn.shortPress || btn.hold800) {
        sound.play(SFX_MENU_BACK);
        enterState(STATE_MAIN_MENU, 10);
        break;
      }
      if (ev.tap) { menuSel = (menuSel + 1) % cnt; sound.play(SFX_MENU_TICK); }
      if (ev.selectHold) {
        if (menuSel == 0)      { sound.play(SFX_MENU_SELECT); enterState(STATE_GAMES_MENU, 0); }
        else if (menuSel == 1) { sound.play(SFX_MENU_SELECT); enterState(STATE_GAMES_2P_MENU, 0); }
        else if (menuSel == 2) { sound.play(SFX_MENU_SELECT); arcade.enterHub(); enterState(STATE_CHAMPIONSHIP); }
        else if (menuSel == 3) { sound.play(SFX_MENU_SELECT); boss.enterHub(); enterState(STATE_BOSS); }
        else if (menuSel == 4) { sound.play(SFX_MENU_SELECT); recordsPage = 0; enterState(STATE_RECORDS); }
        else if (menuSel == 5) { sound.play(SFX_MENU_SELECT); contractUI.enter(); enterState(STATE_CONTRACTS); }
        else                   { sound.play(SFX_MENU_BACK);   enterState(STATE_MAIN_MENU, 10); }
        break;
      }
      drawListMenu("ARCADE CENTER", cnt, ev, gamesModeLabel);
      break;
    }

    case STATE_CONTRACTS: {
      uint8_t act = contractUI.updateAndDraw(oled, ev, btn, nowMs);
      if (act == 1) {
        enterState(STATE_GAMES_MODE, 5);
      } else if (act == 2) {
        GameId g = (GameId)(contractUI.selectedGameId() % GAME_COUNT);
        uint8_t mod = contractUI.selectedModId();
        progression.onGameStarted(false, (uint8_t)g, nowMs);
        games.setModifier(mod);
        games.setReactionTag("");
        games.start(g);
        enterState(STATE_GAME_PLAY);
      }
      break;
    }

    case STATE_RECORDS:
      if (ev.exitHold || btn.shortPress) { sound.play(SFX_MENU_BACK); enterState(STATE_GAMES_MODE, 4); break; }
      // Hidden Physical Easter Egg: triple-tap G4 on Records Page 3 to discover Secret Vault!
      if (recordsPage == 2 && ev.tripleTap && arcade.canUnlockSecretRoom()) {
        arcade.unlockSecretRoom(nowMs);
        secretRoom.enter(nowMs);
        enterState(STATE_SECRET_ROOM);
        break;
      }
      if (ev.tap) { recordsPage = (recordsPage + 1) % 3; sound.play(SFX_MENU_TICK); }
      drawRecordsScreen(ev, nowMs);
      break;

    case STATE_GAMES_MENU: {
      const uint8_t cnt = GAME_COUNT + 1;
      if (ev.exitHold || btn.shortPress) { sound.play(SFX_MENU_BACK); enterState(STATE_GAMES_MODE, 0); break; }
      if (ev.tap)      { menuSel = (menuSel + 1) % cnt; sound.play(SFX_MENU_TICK); }
      if (ev.selectHold) {
        if (menuSel < GAME_COUNT) {
          PersonalityMod::PersonalityReaction gr =
            personality.react(PersonalityMod::PCTX_GAME_ENTER, nowMs, isLateNightHour());
          sound.play((gr.sfx != SFX_NONE) ? gr.sfx : SFX_MENU_SELECT);
          petFun = min<uint8_t>(100, petFun + 8);
          evolution.awardEvent(EvolutionMod::XP_EVT_GAME_PLAYED, nowMs);
          progression.onGameStarted(false, (uint8_t)menuSel, nowMs);
          games.setModifier((uint8_t)arcade.effectiveModifierForRound((GameId)menuSel));
          games.setReactionTag("");
          games.start((GameId)menuSel);
          enterState(STATE_GAME_PLAY);
        } else {
          sound.play(SFX_MENU_BACK);
          enterState(STATE_GAMES_MODE, 0);
        }
        break;
      }
      drawListMenu("1P SOLO ARCADE", cnt, ev, gamesMenuLabel);
      break;
    }

    case STATE_GAME_PLAY: {
      if (!games.isGameOver() && !games.isPaused()) {
        char ghHud[14];
        ghost.updateLivePace(games.currentScore(), nowMs, ghHud, sizeof(ghHud));
        games.setGhostHud(ghHud);
      }
      if (games.updateAndDraw(oled, ev, btn, dtSec, nowMs)) {
        if (arcade.isTournamentActive()) {
          arcade.cancelTournament();
          enterState(STATE_CHAMPIONSHIP);
        } else {
          enterState(STATE_GAMES_MENU, 0);
        }
      }
      break;
    }

    case STATE_GAMES_2P_MENU: {
      const uint8_t cnt = GAME2P_COUNT + 1;
      if (ev.exitHold || btn.shortPress) { sound.play(SFX_MENU_BACK); enterState(STATE_GAMES_MODE, 1); break; }
      if (ev.tap)      { menuSel = (menuSel + 1) % cnt; sound.play(SFX_MENU_TICK); }
      if (ev.selectHold) {
        if (menuSel < GAME2P_COUNT) {
          PersonalityMod::PersonalityReaction gr =
            personality.react(PersonalityMod::PCTX_GAME_ENTER, nowMs, isLateNightHour());
          sound.play((gr.sfx != SFX_NONE) ? gr.sfx : SFX_MENU_SELECT);
          petFun = min<uint8_t>(100, petFun + 10);
          evolution.awardEvent(EvolutionMod::XP_EVT_GAME_PLAYED, nowMs);
          progression.onGameStarted(true, (uint8_t)menuSel, nowMs);
          games2P.setReactionTag("");
          games2P.start((Game2PId)menuSel);
          enterState(STATE_GAME_2P_PLAY);
        } else {
          sound.play(SFX_MENU_BACK);
          enterState(STATE_GAMES_MODE, 1);
        }
        break;
      }
      drawListMenu("2P VERSUS DUEL", cnt, ev, games2PMenuLabel);
      break;
    }

    case STATE_GAME_2P_PLAY:
      if (games2P.updateAndDraw(oled, ev, btn, dtSec, nowMs)) {
        if (arcade.isTournamentActive()) {
          arcade.cancelTournament();
          enterState(STATE_CHAMPIONSHIP);
        } else {
          enterState(STATE_GAMES_2P_MENU, 0);
        }
      }
      break;

    case STATE_SCENES_MENU: {
      const uint8_t cnt = SCENE_COUNT;
      if (ev.exitHold || btn.shortPress) { sound.play(SFX_MENU_BACK); enterState(STATE_MAIN_MENU, 11); break; }
      if (ev.tap)      { menuSel = (menuSel + 1) % cnt; sound.play(SFX_MENU_TICK); }
      if (ev.selectHold) {
        if (menuSel < SCENE_COUNT - 1) {
          sound.play(SFX_MENU_SELECT);
          eyes.setScene((ActivityScene)(menuSel + 1));
          enterState(STATE_SCENE_PLAY);
        } else {
          sound.play(SFX_MENU_BACK);
          enterState(STATE_MAIN_MENU, 11);
        }
        break;
      }
      drawListMenu("CUTE SCENES", cnt, ev, scenesMenuLabel);
      break;
    }

    case STATE_SCENE_PLAY: {
      if (ev.exitHold || btn.shortPress) { sound.play(SFX_MENU_BACK); enterState(STATE_SCENES_MENU, 0); break; }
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
      drawTopRightStatusIcons(oled, wifiMgr.state(), music.isConnected(), nowMs);
      BatteryMod::BatteryUi::drawLowOverlayIfNeeded(oled, battery.telemetry(), nowMs);
      oled.display();
      break;
    }

    case STATE_TOOLS_MENU: {
      const uint8_t cnt = TOOL_COUNT + 1;
      if (ev.exitHold || btn.shortPress) { sound.play(SFX_MENU_BACK); enterState(STATE_MAIN_MENU, 16); break; }
      if (ev.tap)      { menuSel = (menuSel + 1) % cnt; sound.play(SFX_MENU_TICK); }
      if (ev.selectHold) {
        if (menuSel < TOOL_COUNT) {
          sound.play(SFX_MENU_SELECT);
          evolution.awardEvent(EvolutionMod::XP_EVT_TOOL_USE, nowMs);
          progression.onToolUsed((uint8_t)menuSel, nowMs);
          tools.setPetStats(petLove, petFun, petCuddles);
          tools.start((ToolId)menuSel);
          enterState(STATE_TOOL_PLAY);
        } else {
          sound.play(SFX_MENU_BACK);
          enterState(STATE_MAIN_MENU, 16);
        }
        break;
      }
      drawListMenu("FUN & TOOLS", cnt, ev, toolsMenuLabel);
      break;
    }

    case STATE_TOOL_PLAY:
      if (btn.shortPress || tools.updateAndDraw(oled, ev, nowMs)) {
        if (btn.shortPress) { sound.stop(); sound.play(SFX_MENU_BACK); }
        enterState(STATE_TOOLS_MENU, 0);
      }
      break;

    case STATE_SETTINGS_MENU: {
      const uint8_t cnt = 9;
      if (ev.exitHold || btn.shortPress) { sound.play(SFX_MENU_BACK); enterState(STATE_MAIN_MENU, 17); break; }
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
          life.cycleMode(nowMs);
          sound.play(SFX_MENU_SELECT);
        } else if (menuSel == 4) {
          sound.play(SFX_MENU_SELECT);
          smartDeskUI.enter();
          enterState(STATE_SMART_DESK);
          break;
        } else if (menuSel == 5) {
          sound.play(SFX_MENU_SELECT);
          diagUI.enter();
          enterState(STATE_DIAGNOSTICS);
          break;
        } else if (menuSel == 6) {
          games.resetHighScores();
          sound.play(SFX_WIN);
        } else if (menuSel == 7) {
          progResetHoldStartMs = 0;
          progResetWaitRelease = true; // Require release after menu select before deliberate 1.2s hold!
          sound.play(SFX_SURPRISED);
          enterState(STATE_PROGRESSION_RESET_CONFIRM);
          break;
        } else {
          sound.play(SFX_MENU_BACK);
          enterState(STATE_MAIN_MENU, 17);
          break;
        }
      }
      drawListMenu("SETTINGS", cnt, ev, settingsMenuLabel);
      break;
    }

    case STATE_PROGRESSION_RESET_CONFIRM: {
      if (btn.shortPress) {
        progResetHoldStartMs = 0;
        sound.play(SFX_MENU_BACK);
        enterState(STATE_SETTINGS_MENU, 7);
        break;
      }
      uint32_t heldMs = 0;
      if (progResetWaitRelease) {
        if (!ev.down) progResetWaitRelease = false;
      } else if (ev.down) {
        if (progResetHoldStartMs == 0) progResetHoldStartMs = nowMs;
        heldMs = nowMs - progResetHoldStartMs;
        if (heldMs >= ProgressionResetMod::PHYSICAL_HOLD_MS) {
          progResetHoldStartMs = 0;
          executeFreshProgressionReset(nowMs);
          enterState(STATE_PET);
          break;
        }
      } else {
        progResetHoldStartMs = 0;
      }
      oled.clearDisplay();
      oled.setTextSize(1);
      oled.setTextColor(SSD1306_WHITE);
      oled.setCursor(16, 4);  oled.print(F("RESET PROGRESS?"));
      oled.drawFastHLine(0, 14, 128, SSD1306_WHITE);
      oled.setCursor(4, 19);  oled.print(F("Clears XP/Badges/Recs"));
      oled.setCursor(4, 29);  oled.print(F("Keeps WiFi/Cfg/Studio"));
      oled.setCursor(4, 41);  oled.print(F("HOLD G4=YES  G5=NO"));
      oled.drawRect(8, 52, 112, 8, SSD1306_WHITE);
      uint8_t fillW = (uint8_t)min<uint32_t>(108UL, (heldMs * 108UL) / ProgressionResetMod::PHYSICAL_HOLD_MS);
      if (fillW > 0) oled.fillRect(10, 54, fillW, 4, SSD1306_WHITE);
      oled.display();
      break;
    }

    case STATE_SMART_DESK: {
      bool needContrast = false;
      SmartDeskMod::DeskLaunchRequest req =
        smartDeskUI.updateAndDraw(oled, ev, btn, nowMs, settingDimMode, settingAutoMood, needContrast);
      if (needContrast) {
        prefs.putBool("dim", settingDimMode);
        prefs.putBool("automood", settingAutoMood);
        applyContrast();
      }
      if (req == SmartDeskMod::DLAUNCH_EXIT)           enterState(STATE_SETTINGS_MENU, 4);
      else if (req == SmartDeskMod::DLAUNCH_POMODORO)  enterState(STATE_POMODORO);
      else if (req == SmartDeskMod::DLAUNCH_CLOCK)     enterState(STATE_CLOCK);
      else if (req == SmartDeskMod::DLAUNCH_STOPWATCH) enterState(STATE_STOPWATCH);
      else if (req == SmartDeskMod::DLAUNCH_MUSIC)     enterState(STATE_MUSIC);
      else if (req == SmartDeskMod::DLAUNCH_ARCADE)    enterState(STATE_GAMES_MODE, 0);
      break;
    }

    case STATE_DIAGNOSTICS:
      if (diagUI.updateAndDraw(oled, ev, btn, nowMs)) {
        enterState(STATE_SETTINGS_MENU, 5);
      }
      break;

    case STATE_POMODORO:
      if (btn.shortPress || pomodoro.updateAndDraw(oled, ev, nowMs)) {
        if (btn.shortPress) sound.play(SFX_MENU_BACK);
        enterState(STATE_MAIN_MENU, 12);
      }
      break;

    case STATE_STOPWATCH:
      if (btn.shortPress || stopwatch.updateAndDraw(oled, ev, nowMs)) {
        if (btn.shortPress) sound.play(SFX_MENU_BACK);
        enterState(STATE_MAIN_MENU, 13);
      }
      break;

    case STATE_CLOCK:
      if (btn.shortPress || deskClock.updateAndDraw(oled, ev, nowMs)) {
        if (btn.shortPress) sound.play(SFX_MENU_BACK);
        enterState(STATE_MAIN_MENU, 14);
      }
      break;

    case STATE_QUOTES:
      if (btn.shortPress || quotes.updateAndDraw(oled, ev, nowMs)) {
        if (btn.shortPress) sound.play(SFX_MENU_BACK);
        enterState(STATE_MAIN_MENU, 15);
      }
      break;

    case STATE_BACKUP_CONFIRM:
      if (backupUI.updateAndDraw(oled, ev, btn, nowMs)) {
        enterState(STATE_PET);
      }
      break;
  }

  // Immediately service pending HTTP client after OLED frame to prevent Wi-Fi stalls!
  if (!battery.shouldShutdownHeavyTasks()) {
    webUI.handleClientFast();
  }
}
