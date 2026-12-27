// ============================================================================
// My_mini_agent v0.2 - Full One-Touch Companion OS
// ESP32-C3 SuperMini + 0.96" SSD1306 OLED (SDA=8, SCL=9)
// + TTP223 Touch Sensor (GPIO 4) + Buzzer (GPIO 3)
//
// Everything controlled cleanly with ONE Touch Sensor (GPIO 4):
//   - Pet Mode:
//       * Short Tap       -> Happy / Surprised (rapid pokes -> Annoyed -> Angry!)
//       * Hold 0.55-1.4s  -> Cuddle / Petting (hearts, blushing, purrs!)
//       * Hold 1.45s+     -> Toggle Main Menu (Games, Pomodoro, Timers, Tools!)
//   - Menus:
//       * Short Tap       -> Next item
//       * Hold 0.45s      -> Open / Select item
//       * Long Hold 1.45s -> Back to Pet Mode
//   - 8 Built-in Retro Games, Pomodoro Timer, Stopwatch, 100+ Quotes,
//     Wi-Fi Desk Clock, Cute Activity Scenes, Breathing Coach, 8-Ball,
//     Dice/Coin, Jukebox & Settings — all at 60 FPS!
// ============================================================================

#include <Arduino.h>
#include <Wire.h>
#include <Preferences.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include "config.h"
#include "input.h"
#include "sound.h"
#include "eyes.h"
#include "games.h"
#include "apps.h"

Adafruit_SSD1306 oled(OLED_WIDTH, OLED_HEIGHT, &Wire, -1, 600000UL, 400000UL);
Preferences  prefs;
TouchManager touch;
SoundEngine  sound;
EyeEngine    eyes;
GameSuite    games;
PomodoroApp  pomodoro;
StopwatchApp stopwatch;
QuotesApp    quotes;
DeskClockApp deskClock;
ToolsSuite   tools;

enum AppState : uint8_t {
  STATE_PET = 0,
  STATE_MAIN_MENU,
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

// Settings persisted in NVS
bool settingAutoMood = true;
bool settingDimMode  = false;

// Pet mode mood scheduling
uint32_t nextAutoMoodMs = 0;
uint8_t  showcaseIdx    = 0;
uint32_t moodReturnMs   = 0;
bool     wasCuddling    = false;

static const Emotion SHOWCASE_ORDER[] = {
  EMO_NORMAL, EMO_HAPPY, EMO_SURPRISED, EMO_ANNOYED,
  EMO_SUSPICIOUS, EMO_LOVE, EMO_SAD, EMO_ANGRY, EMO_SLEEPY, EMO_DIZZY
};
constexpr uint8_t SHOWCASE_LEN = sizeof(SHOWCASE_ORDER) / sizeof(Emotion);

// Main Menu items
static const char* const MAIN_MENU_ITEMS[] = {
  "Games Arcade (8)",
  "Pomodoro Timer",
  "Stopwatch",
  "Focus Quotes",
  "Desk Clock",
  "Cute Scenes",
  "Fun & Tools",
  "Settings",
  "< Back to Pet"
};
constexpr uint8_t MAIN_MENU_COUNT = sizeof(MAIN_MENU_ITEMS) / sizeof(MAIN_MENU_ITEMS[0]);

uint32_t lastFrameUs = 0;
String   serialLine;

// ============================================================================
// Helpers
// ============================================================================
void applyContrast() {
  oled.dim(settingDimMode);
}

void setRobotEmotion(Emotion emo, bool playSfx = true, uint32_t holdMs = 0) {
  eyes.setEmotion(emo);
  moodReturnMs = (holdMs > 0) ? (millis() + holdMs) : 0;
  if (playSfx) {
    switch (emo) {
      case EMO_HAPPY:      sound.play(SFX_HAPPY); break;
      case EMO_LOVE:       sound.play(SFX_LOVE_PURR); break;
      case EMO_ANNOYED:    sound.play(SFX_ANNOYED); break;
      case EMO_ANGRY:      sound.play(SFX_ANGRY); break;
      case EMO_SAD:        sound.play(SFX_SAD); break;
      case EMO_SURPRISED:  sound.play(SFX_SURPRISED); break;
      case EMO_SLEEPY:     sound.play(SFX_SLEEPY); break;
      case EMO_SUSPICIOUS: sound.play(SFX_SUSPICIOUS); break;
      case EMO_DIZZY:      sound.play(SFX_DIZZY); break;
      default: break;
    }
  }
  Serial.print(F("[MOOD] "));
  Serial.println(emotionName(emo));
}

void enterState(AppState s, int8_t defaultSel = 0) {
  appState = s;
  menuSel  = defaultSel;
  menuTop  = 0;
  if (s == STATE_PET) {
    eyes.setScene(SCENE_NONE);
    eyes.setEmotion(EMO_NORMAL);
    moodReturnMs   = 0;
    wasCuddling    = false;
    nextAutoMoodMs = millis() + 6000;
  }
  Serial.print(F("[STATE] "));
  Serial.println((int)s);
}

// Generic sleek OLED list renderer (shows 4 visible items + highlight + hold bar)
void drawListMenu(const char* title, const char* const* items, uint8_t count,
                  const TouchEvents& ev, bool customLabels = false,
                  const char* (*labelFn)(uint8_t) = nullptr) {
  if (menuSel < menuTop) menuTop = menuSel;
  if (menuSel >= menuTop + 4) menuTop = menuSel - 3;

  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setTextColor(SSD1306_WHITE);

  // Header bar
  oled.setCursor(2, 1);
  oled.print(title);
  oled.setCursor(100, 1);
  oled.printf("%u/%u", menuSel + 1, count);
  oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

  // 4 visible menu rows (y = 13, 24, 35, 46)
  for (uint8_t row = 0; row < 4; row++) {
    uint8_t idx = menuTop + row;
    if (idx >= count) break;
    int16_t y = 13 + row * 11;
    const char* lbl = customLabels ? labelFn(idx) : items[idx];

    if (idx == menuSel) {
      oled.fillRoundRect(1, y - 1, 121, 10, 2, SSD1306_WHITE);
      oled.setTextColor(SSD1306_BLACK);
      oled.setCursor(5, y);
      oled.print('>');
      oled.print(' ');
      oled.print(lbl);
      // Visual fill indicator while holding to confirm selection
      if (ev.down && ev.heldMs > 60 && ev.heldMs < TOUCH_SELECT_HOLD_MS) {
        float p = (float)ev.heldMs / (float)TOUCH_SELECT_HOLD_MS;
        int16_t pw = (int16_t)(p * 117.0f);
        oled.drawFastHLine(3, y + 8, pw, SSD1306_BLACK);
      }
      oled.setTextColor(SSD1306_WHITE);
    } else {
      oled.setCursor(7, y);
      oled.print(lbl);
    }
  }

  // Right-side mini scrollbar
  if (count > 4) {
    int16_t trackH = 42;
    int16_t thumbH = max<int16_t>(8, (trackH * 4) / count);
    int16_t thumbY = 12 + ((trackH - thumbH) * menuSel) / (count - 1);
    oled.drawFastVLine(125, 12, trackH, SSD1306_WHITE);
    oled.fillRect(124, thumbY, 3, thumbH, SSD1306_WHITE);
  }

  // Footer hint
  oled.setCursor(2, 56);
  oled.print(F("TAP:Next  HOLD:Open"));

  drawAppExitBar(oled, ev);
  oled.display();
}

// Dynamic label callbacks for submenus
const char* gamesMenuLabel(uint8_t idx) {
  return (idx < GAME_COUNT) ? gameTitle((GameId)idx) : "< Back";
}

const char* scenesMenuLabel(uint8_t idx) {
  static const char* const SC[6] = {
    "Reading Book", "Workout Mode", "Coffee Break",
    "Music Vibe", "Night Sleep", "< Back"
  };
  return SC[idx % 6];
}

const char* toolsMenuLabel(uint8_t idx) {
  return (idx < TOOL_COUNT) ? toolTitle((ToolId)idx) : "< Back";
}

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

  uint8_t foundAddr = 0;
  for (uint8_t addr : {OLED_ADDR_PRIMARY, OLED_ADDR_SECONDARY}) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) { foundAddr = addr; break; }
  }
  if (foundAddr == 0) {
    Serial.printf("[WARN] No OLED ACK on SDA=%u, SCL=%u. Retrying 0x3C...\n", PIN_OLED_SDA, PIN_OLED_SCL);
    foundAddr = OLED_ADDR_PRIMARY;
  } else {
    Serial.printf("[OLED] Detected at 0x%02X (SDA=%u, SCL=%u)\n", foundAddr, PIN_OLED_SDA, PIN_OLED_SCL);
  }

  if (!oled.begin(SSD1306_SWITCHCAPVCC, foundAddr)) {
    Serial.println(F("[ERR] SSD1306 init failed!"));
  } else {
    applyContrast();
    oled.clearDisplay();
    oled.display();
  }
}

// ============================================================================
// Serial Command Line (for testing & Wi-Fi/Clock configuration)
// ============================================================================
void printSerialHelp() {
  Serial.println(F("\n=== My_mini_agent v0.2 (One-Touch OS) ==="));
  Serial.println(F("  t = Touch Tap   s = Touch Hold(Select)   x = Long Hold(Menu/Exit)"));
  Serial.println(F("  n/h/l/a/g/o/z/u/d = Trigger Emotions in Pet Mode"));
  Serial.println(F("  wifi <SSID> <PASS> [TZ_HOURS]  = Save Wi-Fi for Smart Clock"));
  Serial.println(F("  time <HH:MM>                   = Set Clock manually"));
  Serial.println(F("  i = I2C Scan    q = Mute       ? = Help\n"));
}

void processSerialLine(const String& cmd) {
  if (cmd.startsWith("wifi ")) {
    int sp1 = cmd.indexOf(' ', 5);
    if (sp1 > 5) {
      String ssid = cmd.substring(5, sp1);
      String rest = cmd.substring(sp1 + 1);
      int sp2 = rest.lastIndexOf(' ');
      String pass = rest;
      int tz = 2;
      if (sp2 > 0) {
        String maybeTz = rest.substring(sp2 + 1);
        if (maybeTz.length() <= 3 && (isDigit(maybeTz[0]) || maybeTz[0] == '-' || maybeTz[0] == '+')) {
          tz = maybeTz.toInt();
          pass = rest.substring(0, sp2);
        }
      }
      deskClock.saveWiFi(ssid, pass, tz);
      Serial.printf("[WIFI] Saved SSID='%s' TZ=UTC%+d\n", ssid.c_str(), tz);
    }
    return;
  }
  if (cmd.startsWith("time ") && cmd.length() >= 10) {
    uint8_t hh = cmd.substring(5, 7).toInt();
    uint8_t mm = cmd.substring(8, 10).toInt();
    deskClock.setManualTime(hh, mm, 0);
    Serial.printf("[CLOCK] Set manual time %02u:%02u\n", hh, mm);
    return;
  }
  if (cmd.length() == 1) {
    char c = cmd[0];
    switch (c) {
      case 't': case 'T': touch.injectTap(); break;
      case 's': case 'S': touch.injectSelectHold(); break;
      case 'x': case 'X': touch.injectExitHold(); break;
      case 'n': enterState(STATE_PET); setRobotEmotion(EMO_NORMAL, false); break;
      case 'h': enterState(STATE_PET); setRobotEmotion(EMO_HAPPY, true); break;
      case 'l': enterState(STATE_PET); setRobotEmotion(EMO_LOVE, true); break;
      case 'a': enterState(STATE_PET); setRobotEmotion(EMO_ANNOYED, true); break;
      case 'g': enterState(STATE_PET); setRobotEmotion(EMO_ANGRY, true); break;
      case 'o': enterState(STATE_PET); setRobotEmotion(EMO_SURPRISED, true); break;
      case 'z': enterState(STATE_PET); setRobotEmotion(EMO_SLEEPY, true); break;
      case 'u': enterState(STATE_PET); setRobotEmotion(EMO_SUSPICIOUS, true); break;
      case 'd': enterState(STATE_PET); setRobotEmotion(EMO_DIZZY, true); break;
      case 'q': sound.setMuted(!sound.isMuted()); prefs.putBool("muted", sound.isMuted()); break;
      case 'i': {
        Serial.printf("[I2C] Scan SDA=%u SCL=%u:\n", PIN_OLED_SDA, PIN_OLED_SCL);
        for (uint8_t a = 1; a < 127; a++) {
          Wire.beginTransmission(a);
          if (Wire.endTransmission() == 0) Serial.printf("  0x%02X\n", a);
        }
        break;
      }
      case '?': printSerialHelp(); break;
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
// Pet Mode Logic
// ============================================================================
void updatePetMode(const TouchEvents& ev, float dt, uint32_t nowMs) {
  // Long hold >= 1.45s -> Toggle to Main Menu!
  if (ev.exitHold) {
    wasCuddling = false;
    sound.play(SFX_MENU_OPEN);
    enterState(STATE_MAIN_MENU, 0);
    return;
  }

  // Medium hold >= 0.52s -> Enter Blissful Cuddle Mode!
  if (ev.cuddleHold) {
    wasCuddling = true;
    setRobotEmotion(EMO_LOVE, true, 0);
    nextAutoMoodMs = nowMs + 10000;
  }

  // Released after cuddling -> stay happily smiling for 2.4s!
  if (ev.released && wasCuddling) {
    wasCuddling = false;
    setRobotEmotion(EMO_HAPPY, false, 2400);
    nextAutoMoodMs = nowMs + 9000;
  }

  // Short tap -> Playful reaction (rapid pokes -> Annoyed -> Angry!)
  if (ev.tap) {
    if (ev.rapidTapCount >= TOUCH_ANGRY_TAPS) {
      setRobotEmotion(EMO_ANGRY, true, 3200);
      touch.resetRapidTaps();
    } else if (ev.rapidTapCount >= TOUCH_ANNOYED_TAPS) {
      setRobotEmotion(EMO_ANNOYED, true, 2600);
    } else if (ev.rapidTapCount == 2) {
      setRobotEmotion(EMO_SURPRISED, true, 1600);
    } else {
      if (eyes.getEmotion() == EMO_SLEEPY) setRobotEmotion(EMO_SURPRISED, true, 1500);
      else                                 setRobotEmotion(EMO_HAPPY, true, 2600);
    }
    nextAutoMoodMs = nowMs + 9000;
  }

  // Return temporary emotion back to iconic Normal face
  if (moodReturnMs != 0 && nowMs >= moodReturnMs && !ev.down) {
    moodReturnMs = 0;
    setRobotEmotion(EMO_NORMAL, false);
  }

  // Living idle mood showcase
  if (settingAutoMood && !ev.down && moodReturnMs == 0 && nowMs >= nextAutoMoodMs) {
    showcaseIdx = (showcaseIdx + 1) % SHOWCASE_LEN;
    Emotion nextEmo = SHOWCASE_ORDER[showcaseIdx];
    setRobotEmotion(nextEmo, true);
    nextAutoMoodMs = nowMs + ((nextEmo == EMO_NORMAL) ? 5500 : 3800);
  }

  // Compute menu-hold bar progress (appears gently after 850ms of cuddling!)
  float menuProg = 0.0f;
  if (ev.down && ev.heldMs > 850) {
    menuProg = (float)(ev.heldMs - 850) / (float)(TOUCH_EXIT_HOLD_MS - 850);
    menuProg = constrain(menuProg, 0.0f, 1.0f);
  }

  eyes.update(dt, nowMs);
  eyes.draw(oled, nowMs, menuProg, true);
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

  touch.begin();
  sound.begin();
  sound.setMuted(prefs.getBool("muted", false));

  scanI2CAndInitOLED();
  eyes.begin();
  games.begin(&prefs, &sound);
  pomodoro.begin(&sound);
  stopwatch.begin(&sound);
  quotes.begin(&sound);
  deskClock.begin(&prefs, &sound);
  tools.begin(&sound);

  eyes.draw(oled, millis(), 0.0f, true);
  sound.play(SFX_BOOT);

  nextAutoMoodMs = millis() + 5500;
  lastFrameUs    = micros();

  Serial.println(F("\n========================================"));
  Serial.println(F("  My_mini_agent v0.2 - Ready! (60 FPS)"));
  Serial.printf ("  OLED: SDA=%u SCL=%u | Touch=%u | Buzzer=%u\n",
                 PIN_OLED_SDA, PIN_OLED_SCL, PIN_TOUCH, PIN_BUZZER);
  Serial.println(F("========================================"));
  printSerialHelp();
}

void loop() {
  uint32_t nowMs = millis();
  uint32_t nowUs = micros();

  sound.update(nowMs);
  handleSerial();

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
      if (ev.tap)      { menuSel = (menuSel + 1) % MAIN_MENU_COUNT; sound.play(SFX_MENU_TICK); }
      if (ev.selectHold) {
        sound.play(SFX_MENU_SELECT);
        switch (menuSel) {
          case 0: enterState(STATE_GAMES_MENU); break;
          case 1: enterState(STATE_POMODORO); break;
          case 2: enterState(STATE_STOPWATCH); break;
          case 3: enterState(STATE_QUOTES); break;
          case 4: enterState(STATE_CLOCK); break;
          case 5: enterState(STATE_SCENES_MENU); break;
          case 6: enterState(STATE_TOOLS_MENU); break;
          case 7: enterState(STATE_SETTINGS_MENU); break;
          default: enterState(STATE_PET); break;
        }
        break;
      }
      drawListMenu("MAIN MENU", MAIN_MENU_ITEMS, MAIN_MENU_COUNT, ev);
      break;

    case STATE_GAMES_MENU: {
      const uint8_t cnt = GAME_COUNT + 1;
      if (ev.exitHold) { sound.play(SFX_MENU_BACK); enterState(STATE_MAIN_MENU, 0); break; }
      if (ev.tap)      { menuSel = (menuSel + 1) % cnt; sound.play(SFX_MENU_TICK); }
      if (ev.selectHold) {
        if (menuSel < GAME_COUNT) {
          sound.play(SFX_MENU_SELECT);
          games.start((GameId)menuSel);
          enterState(STATE_GAME_PLAY);
        } else {
          sound.play(SFX_MENU_BACK);
          enterState(STATE_MAIN_MENU, 0);
        }
        break;
      }
      drawListMenu("GAMES ARCADE", nullptr, cnt, ev, true, gamesMenuLabel);
      break;
    }

    case STATE_GAME_PLAY:
      if (games.updateAndDraw(oled, ev, dtSec, nowMs)) {
        enterState(STATE_GAMES_MENU, 0);
      }
      break;

    case STATE_SCENES_MENU: {
      const uint8_t cnt = 6;
      if (ev.exitHold) { sound.play(SFX_MENU_BACK); enterState(STATE_MAIN_MENU, 5); break; }
      if (ev.tap)      { menuSel = (menuSel + 1) % cnt; sound.play(SFX_MENU_TICK); }
      if (ev.selectHold) {
        if (menuSel < 5) {
          sound.play(SFX_MENU_SELECT);
          eyes.setScene((ActivityScene)(menuSel + 1));
          enterState(STATE_SCENE_PLAY);
        } else {
          sound.play(SFX_MENU_BACK);
          enterState(STATE_MAIN_MENU, 5);
        }
        break;
      }
      drawListMenu("CUTE SCENES", nullptr, cnt, ev, true, scenesMenuLabel);
      break;
    }

    case STATE_SCENE_PLAY: {
      if (ev.exitHold) { sound.play(SFX_MENU_BACK); enterState(STATE_SCENES_MENU, 0); break; }
      if (ev.tap) {
        // Tap cycles to next cute activity scene immediately!
        uint8_t nextS = ((uint8_t)eyes.getScene() % 5) + 1;
        eyes.setScene((ActivityScene)nextS);
        sound.play(SFX_MENU_TICK);
      }
      float prog = (ev.down && ev.heldMs > 520)
        ? constrain((float)(ev.heldMs - 520) / (float)(TOUCH_EXIT_HOLD_MS - 520), 0.0f, 1.0f)
        : 0.0f;
      eyes.update(dtSec, nowMs);
      eyes.draw(oled, nowMs, prog, true);
      break;
    }

    case STATE_TOOLS_MENU: {
      const uint8_t cnt = TOOL_COUNT + 1;
      if (ev.exitHold) { sound.play(SFX_MENU_BACK); enterState(STATE_MAIN_MENU, 6); break; }
      if (ev.tap)      { menuSel = (menuSel + 1) % cnt; sound.play(SFX_MENU_TICK); }
      if (ev.selectHold) {
        if (menuSel < TOOL_COUNT) {
          sound.play(SFX_MENU_SELECT);
          tools.start((ToolId)menuSel);
          enterState(STATE_TOOL_PLAY);
        } else {
          sound.play(SFX_MENU_BACK);
          enterState(STATE_MAIN_MENU, 6);
        }
        break;
      }
      drawListMenu("FUN & TOOLS", nullptr, cnt, ev, true, toolsMenuLabel);
      break;
    }

    case STATE_TOOL_PLAY:
      if (tools.updateAndDraw(oled, ev, nowMs)) {
        enterState(STATE_TOOLS_MENU, 0);
      }
      break;

    case STATE_SETTINGS_MENU: {
      const uint8_t cnt = 5;
      if (ev.exitHold) { sound.play(SFX_MENU_BACK); enterState(STATE_MAIN_MENU, 7); break; }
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
          enterState(STATE_MAIN_MENU, 7);
          break;
        }
      }
      drawListMenu("SETTINGS", nullptr, cnt, ev, true, settingsMenuLabel);
      break;
    }

    case STATE_POMODORO:
      if (pomodoro.updateAndDraw(oled, ev, nowMs)) enterState(STATE_MAIN_MENU, 1);
      break;

    case STATE_STOPWATCH:
      if (stopwatch.updateAndDraw(oled, ev, nowMs)) enterState(STATE_MAIN_MENU, 2);
      break;

    case STATE_QUOTES:
      if (quotes.updateAndDraw(oled, ev, nowMs)) enterState(STATE_MAIN_MENU, 3);
      break;

    case STATE_CLOCK:
      if (deskClock.updateAndDraw(oled, ev, nowMs)) enterState(STATE_MAIN_MENU, 4);
      break;
  }
}
