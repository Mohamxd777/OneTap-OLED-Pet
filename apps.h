#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include <time.h>
#include <Preferences.h>
#include <math.h>
#include "config.h"
#include "input.h"
#include "sound.h"
#include "eyes.h"
#include "wifi/WifiModule.h"

// ============================================================================
// Productivity, Focus & Fun Apps Suite (100% One-Touch Controlled!)
//   - Pomodoro Focus Timer (25m / 5m / 15m + cute mini eyes + chimes)
//   - Dedicated Stopwatch (MM:SS.cc + lap splits)
//   - 100+ Daily Focus Quotes (stored in Flash, auto word-wrapped)
//   - Smart Desk Clock (Wi-Fi NTP auto-sync + local fallback)
//   - Breathing Coach (4-4-4-4 Box Breathing circle animation)
//   - Magic 8-Ball / Decision Maker
//   - Dice & Coin Flip
//   - Robot Jukebox (play melodies with dancing eyes)
// ============================================================================

static const char* const FOCUS_QUOTES[] PROGMEM = {
  "Small steps every day build huge results.",
  "Deep focus is your quiet superpower.",
  "Start before you feel completely ready.",
  "Done beats perfect every single time.",
  "One task at a time. Finish strong.",
  "Consistency turns dreams into habits.",
  "Protect your attention like gold.",
  "Build something today your future self loves.",
  "Progress, not perfection, wins the race.",
  "You are one sprint away from a breakthrough.",
  "Quiet the noise. Do the real work.",
  "Action cures fear faster than thinking.",
  "Make it work, make it right, make it fast.",
  "Energy flows where your focus goes.",
  "Every expert started as a beginner.",
  "Keep going. You already passed the hardest part.",
  "Curiosity is the engine of achievement.",
  "Great things grow from tiny daily wins.",
  "Stay patient and trust your process.",
  "Your only real rival is yesterday's you.",
  "Focus on the next brick, not the whole wall.",
  "Discipline is choosing what matters most.",
  "Create more than you consume today.",
  "Momentum begins with a single minute.",
  "Clarity comes from doing, not worrying.",
  "Breathe deep. Reset. Crush this block.",
  "Simplicity is the ultimate sophistication.",
  "Fall seven times, stand up eight.",
  "The secret to getting ahead is starting.",
  "Make today count with zero regrets.",
  "Dreams work only when you do.",
  "Turn distractions off and brilliance on.",
  "Tiny improvements compound into magic.",
  "Master the basics and everything unlocks.",
  "Rest is part of the work, not its enemy.",
  "Be stubborn on goals, flexible on methods.",
  "A calm mind solves harder problems.",
  "Ship it, learn from it, level up.",
  "Excellence is a habit, not an accident.",
  "Keep your eyes on the craft.",
  "You did not come this far only to stop.",
  "Hard work beats talent when talent naps.",
  "One focused hour beats four distracted ones.",
  "Make your workspace a zone of flow.",
  "Solve one real problem today.",
  "Good code and good habits share clarity.",
  "Turn coffee and curiosity into creations.",
  "Stay humble, stay hungry, keep building.",
  "Let your results make all the noise.",
  "Today is a fresh blank canvas.",
  "Focus is saying no to a hundred good ideas.",
  "Every bug fixed makes you sharper.",
  "Celebrate the micro-wins along the way.",
  "Slow is smooth, and smooth is fast.",
  "Keep showing up even on low-energy days.",
  "Your hands can build what your mind imagines.",
  "Think clear, move deliberate, finish clean.",
  "Little by little, a little becomes a lot.",
  "Invest 25 minutes of pure undivided focus.",
  "Courage grows every time you try anyway.",
  "Learn fast, iterate faster, smile often.",
  "The best time to start was yesterday. Next best: now.",
  "Quality shows when nobody is watching.",
  "Guard your morning hours fiercely.",
  "Make peace with messy first drafts.",
  "Every master was once a disaster.",
  "Stay weird, stay inventive, stay kind.",
  "Do the hardest task first while fresh.",
  "A journey of a thousand miles begins here.",
  "Push through the dip; gold waits beyond.",
  "Keep your promises to yourself.",
  "Simple systems beat heroic willpower.",
  "You have everything needed to begin.",
  "Focus turns ordinary time into craft.",
  "Write it down, break it small, knock it out.",
  "Stay cool under pressure like a pro.",
  "Measure progress by effort and learning.",
  "Build with joy and ship with pride.",
  "One clean commit at a time.",
  "Silence notifications and hear yourself think.",
  "Today's struggle builds tomorrow's strength.",
  "Be the maker who actually finishes.",
  "Good things take time; great things take focus.",
  "Stay hydrated, fix posture, keep coding!",
  "Your future self is cheering for you.",
  "Turn obstacles into stepping stones.",
  "Work deeply, then play freely.",
  "Ideas are cheap; execution is priceless.",
  "Keep the main thing the main thing.",
  "Trust your curiosity to lead the way.",
  "Every minute of focus sharpens your edge.",
  "Believe you can and you are halfway there.",
  "Make tiny bets and learn quickly.",
  "Flow state starts 5 minutes after starting.",
  "Leave every project better than you found it.",
  "Smile—your tiny desk buddy believes in you!",
  "Chase mastery, and success follows.",
  "Clear mind, steady hands, bold vision.",
  "Finish what you started today.",
  "Let curiosity outrun perfectionism.",
  "One more Pomodoro. You've got this!"
};
constexpr uint16_t FOCUS_QUOTE_COUNT = sizeof(FOCUS_QUOTES) / sizeof(FOCUS_QUOTES[0]);

static const char* const MAGIC8_ANSWERS[] = {
  "YES! DO IT!",
  "DEFINITELY!",
  "LOOKS GOOD!",
  "100% YES!",
  "TRUST YOUR GUT",
  "ASK AGAIN..",
  "MAYBE LATER",
  "NOT RIGHT NOW",
  "DOUBTFUL...",
  "NOPE! SKIP IT"
};
constexpr uint8_t MAGIC8_COUNT = sizeof(MAGIC8_ANSWERS) / sizeof(MAGIC8_ANSWERS[0]);

// Helper to draw clean top hold-to-exit progress bar inside apps
inline void drawAppExitBar(Adafruit_SSD1306& oled, const TouchEvents& ev) {
  if (ev.down && ev.heldMs > 520) {
    float p = (float)(ev.heldMs - 520) / (float)(TOUCH_EXIT_HOLD_MS - 520);
    p = constrain(p, 0.0f, 1.0f);
    int16_t w = (int16_t)(p * 124.0f);
    oled.fillRect(0, 0, 128, 4, SSD1306_BLACK);
    oled.fillRect(2, 1, w, 2, SSD1306_WHITE);
  }
}

// ============================================================================
// 1. POMODORO FOCUS TIMER
// ============================================================================
class PomodoroApp {
public:
  void begin(SoundEngine* sfx) { sfx_ = sfx; resetMode(0); }

  void resetMode(uint8_t mode) {
    mode_ = mode % 3; // 0=25m Focus, 1=5m Short, 2=15m Long
    running_ = false;
    done_ = false;
    totalSec_ = (mode_ == 0) ? 25 * 60 : ((mode_ == 1) ? 5 * 60 : 15 * 60);
    remainMs_ = (uint32_t)totalSec_ * 1000UL;
    lastTickMs_ = millis();
  }

  // Returns true to exit back to menu
  bool updateAndDraw(Adafruit_SSD1306& oled, const TouchEvents& ev, uint32_t nowMs) {
    if (ev.exitHold) { sfx_->play(SFX_MENU_BACK); return true; }

    if (ev.tap) {
      if (done_) {
        // After completion, tap advances to break/focus automatically
        resetMode((mode_ == 0) ? 1 : 0);
        running_ = true;
        lastTickMs_ = nowMs;
        sfx_->play(SFX_MENU_SELECT);
      } else {
        running_ = !running_;
        lastTickMs_ = nowMs;
        sfx_->play(running_ ? SFX_MENU_SELECT : SFX_MENU_TICK);
      }
    }
    if (ev.selectHold) {
      // Switch between 25m Focus / 5m Break / 15m Long Break (resets timer)
      resetMode((mode_ + 1) % 3);
      sfx_->play(SFX_MENU_TICK);
    }

    if (running_ && !done_) {
      uint32_t delta = nowMs - lastTickMs_;
      lastTickMs_ = nowMs;
      if (delta >= remainMs_) {
        remainMs_ = 0;
        running_  = false;
        done_     = true;
        if (mode_ == 0) sessions_++;
        sfx_->play(SFX_POMO_DONE);
      } else {
        remainMs_ -= delta;
      }
    }

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    const char* label = (mode_ == 0) ? "FOCUS" : ((mode_ == 1) ? "SHORT BRK" : "LONG BRK");
    oled.setCursor(2, 4); oled.print(label);
    oled.setCursor(98, 4); oled.print('#'); oled.print(sessions_);

    // Cute mini eyes peeking in top center!
    EyeEngine::drawMiniEyes(oled, 68, 7, nowMs, done_ || mode_ != 0);

    // Big crisp MM:SS countdown
    uint32_t sec = (remainMs_ + 999) / 1000;
    uint16_t mm = sec / 60;
    uint16_t ss = sec % 60;
    oled.setTextSize(3);
    oled.setCursor(19, 20);
    if (done_ && ((nowMs / 350) % 2 == 0)) {
      oled.print(F("DONE!"));
    } else {
      oled.printf("%02u:%02u", mm, ss);
    }

    // Smooth progress bar
    float prog = 1.0f - ((float)remainMs_ / ((float)totalSec_ * 1000.0f));
    oled.drawRect(6, 47, 116, 6, SSD1306_WHITE);
    oled.fillRect(7, 48, (int16_t)(prog * 114.0f), 4, SSD1306_WHITE);

    oled.setTextSize(1);
    oled.setCursor(4, 56);
    oled.print(running_ ? F("TAP:Pause  HOLD:Mode") : F("TAP:Start  HOLD:Mode"));

    drawAppExitBar(oled, ev);
    oled.display();
    return false;
  }

private:
  SoundEngine* sfx_ = nullptr;
  uint8_t  mode_ = 0;
  bool     running_ = false;
  bool     done_ = false;
  uint32_t totalSec_ = 1500;
  uint32_t remainMs_ = 1500000;
  uint32_t lastTickMs_ = 0;
  uint16_t sessions_ = 0;
};

// ============================================================================
// 2. DEDICATED STOPWATCH (with Lap Splits)
// ============================================================================
class StopwatchApp {
public:
  void begin(SoundEngine* sfx) { sfx_ = sfx; reset(); }

  void reset() {
    running_ = false; elapsedMs_ = 0; lastTickMs_ = millis();
    lapCount_ = 0; laps_[0] = laps_[1] = 0;
  }

  bool updateAndDraw(Adafruit_SSD1306& oled, const TouchEvents& ev, uint32_t nowMs) {
    if (ev.exitHold) { sfx_->play(SFX_MENU_BACK); return true; }

    if (ev.tap) {
      running_ = !running_;
      lastTickMs_ = nowMs;
      sfx_->play(running_ ? SFX_MENU_SELECT : SFX_MENU_TICK);
    }
    if (ev.selectHold) {
      if (running_) {
        laps_[1] = laps_[0];
        laps_[0] = elapsedMs_;
        lapCount_++;
        sfx_->play(SFX_SCORE);
      } else {
        reset();
        sfx_->play(SFX_MENU_BACK);
      }
    }

    if (running_) {
      elapsedMs_ += (nowMs - lastTickMs_);
      lastTickMs_ = nowMs;
    }

    uint32_t cs = (elapsedMs_ / 10) % 100;
    uint32_t s  = (elapsedMs_ / 1000) % 60;
    uint32_t m  = (elapsedMs_ / 60000) % 100;

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(2, 4); oled.print(F("STOPWATCH"));
    oled.setCursor(92, 4); oled.print(running_ ? F("RUN") : F("PAUSE"));

    oled.setTextSize(2);
    oled.setCursor(14, 18);
    oled.printf("%02lu:%02lu.%02lu", (unsigned long)m, (unsigned long)s, (unsigned long)cs);

    oled.setTextSize(1);
    if (lapCount_ > 0) {
      uint32_t lm = (laps_[0] / 60000) % 100, ls = (laps_[0] / 1000) % 60, lc = (laps_[0] / 10) % 100;
      oled.setCursor(16, 40);
      oled.printf("Lap #%u  %02lu:%02lu.%02lu", lapCount_, (unsigned long)lm, (unsigned long)ls, (unsigned long)lc);
    }

    oled.setCursor(4, 55);
    oled.print(running_ ? F("TAP:Pause  HOLD:Lap") : F("TAP:Go   HOLD:Reset"));
    drawAppExitBar(oled, ev);
    oled.display();
    return false;
  }

private:
  SoundEngine* sfx_ = nullptr;
  bool     running_ = false;
  uint32_t elapsedMs_ = 0;
  uint32_t lastTickMs_ = 0;
  uint16_t lapCount_ = 0;
  uint32_t laps_[2] = {0, 0};
};

// ============================================================================
// 3. DAILY FOCUS QUOTES (100+ Quotes)
// ============================================================================
class QuotesApp {
public:
  void begin(SoundEngine* sfx) { sfx_ = sfx; idx_ = random(0, FOCUS_QUOTE_COUNT); }

  bool updateAndDraw(Adafruit_SSD1306& oled, const TouchEvents& ev, uint32_t nowMs) {
    (void)nowMs;
    if (ev.exitHold) { sfx_->play(SFX_MENU_BACK); return true; }
    if (ev.tap) {
      idx_ = (idx_ + 1) % FOCUS_QUOTE_COUNT;
      sfx_->play(SFX_MENU_TICK);
    }
    if (ev.selectHold) {
      idx_ = random(0, FOCUS_QUOTE_COUNT);
      sfx_->play(SFX_HAPPY);
    }

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(2, 4); oled.print(F("FOCUS QUOTE"));
    oled.setCursor(86, 4); oled.printf("%u/%u", idx_ + 1, FOCUS_QUOTE_COUNT);
    oled.drawFastHLine(0, 13, 128, SSD1306_WHITE);

    // Clean word-wrapping at ~20 chars per line
    const char* q = FOCUS_QUOTES[idx_];
    int16_t y = 18;
    int len = strlen(q);
    int pos = 0;
    while (pos < len && y <= 46) {
      int take = min(20, len - pos);
      if (pos + take < len) {
        int sp = take;
        while (sp > 0 && q[pos + sp] != ' ') sp--;
        if (sp > 0) take = sp;
      }
      oled.setCursor(4, y);
      for (int i = 0; i < take; i++) oled.print(q[pos + i]);
      pos += take;
      while (pos < len && q[pos] == ' ') pos++;
      y += 10;
    }

    oled.setCursor(4, 56);
    oled.print(F("TAP:Next  HOLD:Rand"));
    drawAppExitBar(oled, ev);
    oled.display();
    return false;
  }

private:
  SoundEngine* sfx_ = nullptr;
  uint16_t idx_ = 0;
};

// ============================================================================
// 4. WI-FI SMART DESK CLOCK (Uses modular WifiMod::WifiManager for status/RSSI!)
// ============================================================================
class DeskClockApp {
public:
  void begin(Preferences* prefs, SoundEngine* sfx, WifiMod::WifiManager* wifi) {
    prefs_ = prefs;
    sfx_   = sfx;
    wifi_  = wifi;
    baseEpoch_ = 12 * 3600;
    bootMs_    = millis();

    if (prefs_) {
      String savedPlace = prefs_->getString("w_place", "");
      if (savedPlace.length() == 0 || savedPlace == "UTC+2") {
        prefs_->putString("w_place", DEFAULT_PLACE);
      }
      place_       = prefs_->getString("w_place", DEFAULT_PLACE);
      tzOffsetSec_ = prefs_->getInt("w_tzsec", DEFAULT_UTC_OFFSET_SEC);
    }
    if (wifi_) wifi_->setUtcOffsetSec(tzOffsetSec_);
  }

  void setManualTime(uint8_t hh, uint8_t mm, uint8_t ss = 0) {
    baseEpoch_ = (uint32_t)hh * 3600UL + (uint32_t)mm * 60UL + ss;
    bootMs_    = millis();
  }

  const String& getPlace() const { return place_; }

  bool updateAndDraw(Adafruit_SSD1306& oled, const TouchEvents& ev, uint32_t nowMs) {
    if (ev.exitHold) { sfx_->play(SFX_MENU_BACK); return true; }
    if (ev.tap)      { use12h_ = !use12h_; sfx_->play(SFX_MENU_TICK); }
    if (ev.selectHold) {
      tzOffsetSec_ += 3600;
      if (tzOffsetSec_ > 14 * 3600) tzOffsetSec_ = -12 * 3600;
      if (prefs_) prefs_->putInt("w_tzsec", tzOffsetSec_);
      if (wifi_)  wifi_->setUtcOffsetSec(tzOffsetSec_);
      sfx_->play(SFX_SCORE);
    }

    bool online = (wifi_ && wifi_->isOnline());
    uint8_t hh = 12, mm = 0, ss = 0;
    bool synced = false;
    char dateStr[16] = "";
    struct tm ti;
    if (online && getLocalTime(&ti, 0)) {
      hh = ti.tm_hour; mm = ti.tm_min; ss = ti.tm_sec;
      synced = true;
      strftime(dateStr, sizeof(dateStr), "%a %d %b", &ti);
    } else {
      uint32_t total = baseEpoch_ + (nowMs - bootMs_) / 1000UL;
      hh = (total / 3600UL) % 24;
      mm = (total / 60UL) % 60;
      ss = total % 60;
    }

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(2, 2);
    oled.print(place_.substring(0, 12));

    // Live signal bars from modular WifiManager!
    if (wifi_) {
      WifiMod::WifiUI::drawMiniSignalBars(oled, 114, 1, wifi_->signalBars(), wifi_->state(), nowMs);
    }
    oled.drawFastHLine(0, 11, 128, SSD1306_WHITE);

    uint8_t dispH = hh;
    const char* ampm = "";
    if (use12h_) {
      ampm = (hh >= 12) ? "PM" : "AM";
      dispH = hh % 12;
      if (dispH == 0) dispH = 12;
    }

    oled.setTextSize(3);
    oled.setCursor(6, 16);
    bool colon = ((nowMs / 500) % 2 == 0);
    oled.printf("%02u%c%02u", dispH, colon ? ':' : ' ', mm);

    oled.setTextSize(1);
    oled.setCursor(100, 18); oled.printf(":%02u", ss);
    if (use12h_) { oled.setCursor(102, 30); oled.print(ampm); }

    oled.setCursor(4, 44);
    if (synced) oled.print(dateStr);
    else        oled.printf("UTC%+ld", (long)(tzOffsetSec_ / 3600));
    EyeEngine::drawMiniEyes(oled, 106, 47, nowMs, false);

    oled.setCursor(4, 56);
    oled.print(F("TAP:12/24  HOLD:TZ+1"));
    drawAppExitBar(oled, ev);
    oled.display();
    return false;
  }

private:
  Preferences*          prefs_ = nullptr;
  SoundEngine*          sfx_   = nullptr;
  WifiMod::WifiManager* wifi_  = nullptr;
  bool     use12h_         = false;
  int32_t  tzOffsetSec_    = DEFAULT_UTC_OFFSET_SEC;
  String   place_          = DEFAULT_PLACE;
  uint32_t baseEpoch_      = 43200;
  uint32_t bootMs_         = 0;
};

// ============================================================================
// 5. FUN & WELLNESS TOOLS (Breathing Coach, Magic 8-Ball, Dice/Coin, Jukebox)
// ============================================================================
enum ToolId : uint8_t {
  TOOL_BREATHE = 0,
  TOOL_MAGIC8,
  TOOL_DICE_COIN,
  TOOL_JUKEBOX,
  TOOL_STARFIELD,
  TOOL_MATRIX,
  TOOL_PET_STATS,
  TOOL_COUNT
};

inline const char* toolTitle(ToolId t) {
  switch (t) {
    case TOOL_BREATHE:   return "Breathing Coach";
    case TOOL_MAGIC8:    return "Magic 8-Ball";
    case TOOL_DICE_COIN: return "Dice & Coin";
    case TOOL_JUKEBOX:   return "Robot Jukebox";
    case TOOL_STARFIELD: return "3D Starfield";
    case TOOL_MATRIX:    return "Matrix Rain";
    case TOOL_PET_STATS: return "Pet Mood Stats";
    default:             return "Tool";
  }
}

class ToolsSuite {
public:
  void begin(SoundEngine* sfx) { sfx_ = sfx; }

  void start(ToolId t) {
    active_   = t;
    startMs_  = millis();
    rolling_  = false;
    answerIdx_= 0;
    diceVal_  = 6;
    isCoin_   = false;
    songIdx_  = 0;
    if (t == TOOL_JUKEBOX) playSong(0);
    if (t == TOOL_STARFIELD) initStars();
    if (t == TOOL_MATRIX)    initMatrix();
  }

  void setPetStats(uint8_t love, uint8_t fun, uint32_t cuddles) {
    petLove_ = love; petFun_ = fun; petCuddles_ = cuddles;
  }

  // Zero-heap Main-Screen showcase helpers (never call oled.display() so caller overlays HUD!)
  void beginShowcase(ToolId id, uint32_t nowMs) {
    startMs_ = nowMs;
    if (id == TOOL_STARFIELD) { initStars(); warpFast_ = true; }
    else if (id == TOOL_MATRIX) { initMatrix(); }
  }

  void renderShowcase(Adafruit_SSD1306& oled, ToolId id, uint32_t nowMs) {
    oled.clearDisplay();
    if (id == TOOL_STARFIELD) {
      float spd = 1.45f;
      for (int i = 0; i < 32; i++) {
        float prevZ = stars_[i].z;
        stars_[i].z -= spd;
        if (stars_[i].z <= 1.5f) {
          stars_[i].x = random(-60, 61);
          stars_[i].y = random(-32, 33);
          stars_[i].z = 64.0f;
          continue;
        }
        int16_t sx = 64 + (int16_t)(stars_[i].x * 48.0f / stars_[i].z);
        int16_t sy = 32 + (int16_t)(stars_[i].y * 48.0f / stars_[i].z);
        int16_t px = 64 + (int16_t)(stars_[i].x * 48.0f / prevZ);
        int16_t py = 32 + (int16_t)(stars_[i].y * 48.0f / prevZ);
        if (sx >= 0 && sx < 128 && sy >= 0 && sy < 64) {
          oled.drawLine(px, py, sx, sy, SSD1306_WHITE);
          if (stars_[i].z < 18.0f) oled.drawPixel(sx + 1, sy, SSD1306_WHITE);
        }
      }
    } else if (id == TOOL_MATRIX) {
      oled.setTextSize(1); oled.setTextColor(SSD1306_WHITE);
      for (int c = 0; c < 16; c++) {
        if ((nowMs / 45) % matSpd_[c] == 0) {
          matY_[c] += 2;
          if (matY_[c] > 88) { matY_[c] = -random(8, 30); matSpd_[c] = random(1, 3); }
        }
        int16_t x = c * 8;
        for (int k = 0; k < 4; k++) {
          int16_t y = matY_[c] - k * 8;
          if (y >= 9 && y < 60) {
            oled.setCursor(x, y);
            oled.print((char)('0' + ((nowMs / 130 + c * 7 + k * 3) % 10)));
          }
        }
      }
    } else if (id == TOOL_BREATHE) {
      uint32_t cyc = (nowMs - startMs_) % 8000UL;
      float phase = (cyc < 4000UL) ? (cyc / 4000.0f) : (1.0f - (cyc - 4000UL) / 4000.0f);
      int16_t r = 7 + (int16_t)(phase * 14.0f);
      oled.drawCircle(28, 34, r, SSD1306_WHITE);
      oled.drawCircle(28, 34, max<int16_t>(1, r - 2), SSD1306_WHITE);
      EyeEngine::drawMiniEyes(oled, 28, 34, nowMs, false);
      oled.setTextColor(SSD1306_WHITE);
      oled.setTextSize(2);
      oled.setCursor(55, 20); oled.print(cyc < 4000UL ? F("INHALE") : F("EXHALE"));
      oled.setTextSize(1);
      oled.setCursor(62, 42); oled.print(F("Zen Relax"));
    } else if (id == TOOL_JUKEBOX) {
      // Dancing Mini-Eyes + 12-Bar Live Music/Jukebox Equalizer!
      int16_t bob = (int16_t)(sinf(nowMs * 0.011f) * 2.5f);
      EyeEngine::drawMiniEyes(oled, 64, 20 + bob, nowMs, true);
      for (int i = 0; i < 12; i++) {
        int16_t h = 3 + (int16_t)(fabsf(sinf(nowMs * 0.009f + i * 0.72f)) * 18.0f);
        oled.fillRect(10 + i * 9, 58 - h, 6, h, SSD1306_WHITE);
      }
    }
  }

  bool updateAndDraw(Adafruit_SSD1306& oled, const TouchEvents& ev, uint32_t nowMs) {
    if (ev.exitHold) {
      sfx_->stop();
      sfx_->play(SFX_MENU_BACK);
      return true;
    }

    switch (active_) {
      case TOOL_BREATHE:   runBreathe(oled, ev, nowMs);   break;
      case TOOL_MAGIC8:    runMagic8(oled, ev, nowMs);    break;
      case TOOL_DICE_COIN: runDiceCoin(oled, ev, nowMs);  break;
      case TOOL_JUKEBOX:   runJukebox(oled, ev, nowMs);   break;
      case TOOL_STARFIELD: runStarfield(oled, ev, nowMs); break;
      case TOOL_MATRIX:    runMatrix(oled, ev, nowMs);    break;
      case TOOL_PET_STATS: runPetStats(oled, ev, nowMs);  break;
      default: break;
    }
    return false;
  }

private:
  // 4-4-4-4 Box Breathing Coach!
  void runBreathe(Adafruit_SSD1306& oled, const TouchEvents& ev, uint32_t nowMs) {
    if (ev.tap) { startMs_ = nowMs; sfx_->play(SFX_MENU_TICK); }
    uint32_t cyc = (nowMs - startMs_) % 16000UL;
    uint8_t phase = cyc / 4000UL; // 0=Inhale, 1=Hold, 2=Exhale, 3=Hold
    float t = (cyc % 4000UL) / 4000.0f;
    float r = 6.0f;
    const char* txt = "INHALE";
    if (phase == 0)      { r = 6.0f + t * 17.0f; txt = "INHALE"; }
    else if (phase == 1) { r = 23.0f;            txt = "HOLD"; }
    else if (phase == 2) { r = 23.0f - t * 17.0f; txt = "EXHALE"; }
    else                 { r = 6.0f;             txt = "REST"; }

    oled.clearDisplay();
    oled.drawCircle(36, 32, (int16_t)r, SSD1306_WHITE);
    oled.drawCircle(36, 32, max(1, (int16_t)r - 2), SSD1306_WHITE);
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(2);
    oled.setCursor(66, 16); oled.print(txt);
    oled.setTextSize(1);
    oled.setCursor(68, 40); oled.print(4 - (cyc % 4000UL) / 1000UL); oled.print(F(" sec"));
    oled.setCursor(66, 54); oled.print(F("HOLD:Exit"));
    drawAppExitBar(oled, ev);
    oled.display();
  }

  // Magic 8-Ball
  void runMagic8(Adafruit_SSD1306& oled, const TouchEvents& ev, uint32_t nowMs) {
    if (ev.tap && !rolling_) {
      rolling_ = true; rollEndMs_ = nowMs + 750;
      sfx_->play(SFX_DIZZY);
    }
    if (rolling_ && nowMs >= rollEndMs_) {
      rolling_ = false;
      answerIdx_ = random(0, MAGIC8_COUNT);
      sfx_->play(answerIdx_ < 5 ? SFX_HAPPY : SFX_SUSPICIOUS);
    }
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(24, 4); oled.print(F("MAGIC 8-BALL"));
    oled.drawRoundRect(6, 17, 116, 30, 5, SSD1306_WHITE);
    oled.setCursor(16, 28);
    if (rolling_) {
      oled.print(F("THINKING"));
      for (int i = 0; i < (int)((nowMs / 150) % 4); i++) oled.print('.');
    } else if (startMs_ == 0 || (answerIdx_ == 0 && rollEndMs_ == 0)) {
      oled.print(F("Ask & TAP me!"));
    } else {
      oled.print(MAGIC8_ANSWERS[answerIdx_]);
    }
    oled.setCursor(14, 54); oled.print(F("TAP:Ask  HOLD:Exit"));
    drawAppExitBar(oled, ev);
    oled.display();
  }

  // Dice & Coin Flip
  void runDiceCoin(Adafruit_SSD1306& oled, const TouchEvents& ev, uint32_t nowMs) {
    if (ev.selectHold) { isCoin_ = !isCoin_; sfx_->play(SFX_MENU_TICK); }
    if (ev.tap && !rolling_) {
      rolling_ = true; rollEndMs_ = nowMs + 550;
      sfx_->play(SFX_TAP);
    }
    if (rolling_) {
      diceVal_ = random(1, isCoin_ ? 3 : 7);
      if (nowMs >= rollEndMs_) { rolling_ = false; sfx_->play(SFX_SCORE); }
    }

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(32, 4); oled.print(isCoin_ ? F("COIN FLIP") : F("DICE ROLL"));

    if (isCoin_) {
      int16_t rx = rolling_ ? (int16_t)(4 + fabsf(sinf(nowMs * 0.03f)) * 14) : 18;
      oled.drawRoundRect(64 - rx, 16, rx * 2, 32, 8, SSD1306_WHITE);
      if (!rolling_) {
        oled.setTextSize(1);
        oled.setCursor(49, 28);
        oled.print(diceVal_ == 1 ? F("HEADS") : F("TAILS"));
      }
    } else {
      oled.drawRoundRect(46, 15, 36, 36, 5, SSD1306_WHITE);
      auto pip = [&](int16_t x, int16_t y) { oled.fillCircle(x, y, 3, SSD1306_WHITE); };
      if (diceVal_ % 2 == 1) pip(64, 33);
      if (diceVal_ >= 2) { pip(54, 23); pip(74, 43); }
      if (diceVal_ >= 4) { pip(74, 23); pip(54, 43); }
      if (diceVal_ == 6) { pip(54, 33); pip(74, 33); }
    }
    oled.setTextSize(1);
    oled.setCursor(4, 55); oled.print(F("TAP:Roll  HOLD:Mode"));
    drawAppExitBar(oled, ev);
    oled.display();
  }

  // Robot Jukebox
  void playSong(uint8_t idx) {
    songIdx_ = idx % 3;
    if (songIdx_ == 0)      sfx_->play(SFX_SONG_HAPPY);
    else if (songIdx_ == 1) sfx_->play(SFX_SONG_ARCADE);
    else                    sfx_->play(SFX_SONG_LULLABY);
  }

  void runJukebox(Adafruit_SSD1306& oled, const TouchEvents& ev, uint32_t nowMs) {
    if (ev.tap)        playSong((songIdx_ + 1) % 3);
    if (ev.selectHold) playSong(songIdx_);

    const char* names[3] = {"Happy Chiptune", "Retro Arcade", "Sleepy Lullaby"};
    oled.clearDisplay();
    EyeEngine::drawMiniEyes(oled, 64, 16 + (int16_t)(sinf(nowMs * 0.01f) * 2.5f), nowMs, true);
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(16, 34); oled.print(names[songIdx_]);
    // Animated equalizer bars
    for (int i = 0; i < 12; i++) {
      int16_t h = 2 + (int16_t)(fabsf(sinf(nowMs * 0.008f + i * 0.7f)) * 9.0f);
      oled.fillRect(16 + i * 8, 52 - h, 5, h, SSD1306_WHITE);
    }
    oled.setCursor(6, 55); oled.print(F("TAP:Next  HOLD:Exit"));
    drawAppExitBar(oled, ev);
    oled.display();
  }

  // 3D Hyperspace Starfield Screensaver! (Tap toggles warp speed!)
  struct Star3D { float x, y, z; };
  Star3D stars_[32];
  bool   warpFast_ = false;

  void initStars() {
    warpFast_ = false;
    for (int i = 0; i < 32; i++) {
      stars_[i].x = random(-60, 61);
      stars_[i].y = random(-32, 33);
      stars_[i].z = random(8, 64);
    }
  }

  void runStarfield(Adafruit_SSD1306& oled, const TouchEvents& ev, uint32_t nowMs) {
    (void)nowMs;
    if (ev.tap) { warpFast_ = !warpFast_; sfx_->play(SFX_MENU_TICK); }
    float spd = warpFast_ ? 1.85f : 0.75f;
    oled.clearDisplay();
    for (int i = 0; i < 32; i++) {
      float prevZ = stars_[i].z;
      stars_[i].z -= spd;
      if (stars_[i].z <= 1.5f) {
        stars_[i].x = random(-60, 61);
        stars_[i].y = random(-32, 33);
        stars_[i].z = 64.0f;
        continue;
      }
      int16_t sx = 64 + (int16_t)(stars_[i].x * 48.0f / stars_[i].z);
      int16_t sy = 32 + (int16_t)(stars_[i].y * 48.0f / stars_[i].z);
      int16_t px = 64 + (int16_t)(stars_[i].x * 48.0f / prevZ);
      int16_t py = 32 + (int16_t)(stars_[i].y * 48.0f / prevZ);
      if (sx >= 0 && sx < 128 && sy >= 0 && sy < 64) {
        if (warpFast_) oled.drawLine(px, py, sx, sy, SSD1306_WHITE);
        else           oled.drawPixel(sx, sy, SSD1306_WHITE);
        if (stars_[i].z < 18.0f) oled.drawPixel(sx + 1, sy, SSD1306_WHITE);
      }
    }
    drawAppExitBar(oled, ev);
    oled.display();
  }

  // Matrix Digital Rain Screensaver!
  int8_t  matY_[16];
  uint8_t matSpd_[16];

  void initMatrix() {
    for (int i = 0; i < 16; i++) { matY_[i] = -random(0, 60); matSpd_[i] = random(1, 3); }
  }

  void runMatrix(Adafruit_SSD1306& oled, const TouchEvents& ev, uint32_t nowMs) {
    oled.clearDisplay();
    oled.setTextSize(1); oled.setTextColor(SSD1306_WHITE);
    for (int c = 0; c < 16; c++) {
      if ((nowMs / 45) % matSpd_[c] == 0) {
        matY_[c] += 2;
        if (matY_[c] > 88) { matY_[c] = -random(8, 30); matSpd_[c] = random(1, 3); }
      }
      int16_t x = c * 8;
      for (int k = 0; k < 4; k++) {
        int16_t y = matY_[c] - k * 8;
        if (y >= 0 && y < 60) {
          oled.setCursor(x, y);
          oled.print((char)('0' + ((nowMs / 130 + c * 7 + k * 3) % 10)));
        }
      }
    }
    drawAppExitBar(oled, ev);
    oled.display();
  }

  // Mini-Pet Affection & Stats Card!
  void runPetStats(Adafruit_SSD1306& oled, const TouchEvents& ev, uint32_t nowMs) {
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(2, 2); oled.print(F("MINI AGENT STATS"));
    EyeEngine::drawMiniEyes(oled, 112, 6, nowMs, petLove_ >= 60);
    oled.drawFastHLine(0, 12, 128, SSD1306_WHITE);

    oled.setCursor(2, 17); oled.print(F("LOVE"));
    oled.drawRect(34, 17, 88, 7, SSD1306_WHITE);
    oled.fillRect(35, 18, (int16_t)(petLove_ * 86 / 100), 5, SSD1306_WHITE);

    oled.setCursor(2, 29); oled.print(F("FUN "));
    oled.drawRect(34, 29, 88, 7, SSD1306_WHITE);
    oled.fillRect(35, 30, (int16_t)(petFun_ * 86 / 100), 5, SSD1306_WHITE);

    oled.setCursor(2, 42);
    oled.printf("Cuddles: %lu  IP:", (unsigned long)petCuddles_);
    oled.setCursor(2, 53);
    if (WiFi.status() == WL_CONNECTED) oled.print(WiFi.localIP());
    else oled.print(F("WiFi Connecting..."));

    drawAppExitBar(oled, ev);
    oled.display();
  }

  SoundEngine* sfx_ = nullptr;
  ToolId   active_     = TOOL_BREATHE;
  uint32_t startMs_    = 0;
  bool     rolling_    = false;
  uint32_t rollEndMs_  = 0;
  uint8_t  answerIdx_  = 0;
  uint8_t  diceVal_    = 6;
  bool     isCoin_     = false;
  uint8_t  songIdx_    = 0;
  uint8_t  petLove_    = 75;
  uint8_t  petFun_     = 60;
  uint32_t petCuddles_ = 0;
};
