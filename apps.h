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
// 4. WI-FI SMART DESK CLOCK (Auto-sync NTP if Wi-Fi configured + Offline fallback)
// ============================================================================
class DeskClockApp {
public:
  void begin(Preferences* prefs, SoundEngine* sfx) {
    prefs_ = prefs;
    sfx_   = sfx;
    baseEpoch_ = 12 * 3600; // default 12:00:00 if offline
    bootMs_    = millis();
    tryConnectSavedWiFi();
  }

  void saveWiFi(const String& ssid, const String& pass, int tzOffsetHours = 2) {
    if (!prefs_) return;
    prefs_->putString("w_ssid", ssid);
    prefs_->putString("w_pass", pass);
    prefs_->putInt("w_tz", tzOffsetHours);
    tryConnectSavedWiFi();
  }

  void setManualTime(uint8_t hh, uint8_t mm, uint8_t ss = 0) {
    manualMode_ = true;
    baseEpoch_  = (uint32_t)hh * 3600UL + (uint32_t)mm * 60UL + ss;
    bootMs_     = millis();
  }

  void tryConnectSavedWiFi() {
    if (!prefs_) return;
    String ssid = prefs_->getString("w_ssid", "");
    String pass = prefs_->getString("w_pass", "");
    tzHours_    = prefs_->getInt("w_tz", 2);
    if (ssid.length() > 0) {
      WiFi.mode(WIFI_STA);
      WiFi.begin(ssid.c_str(), pass.c_str());
      configTime(tzHours_ * 3600L, 0, "pool.ntp.org", "time.nist.gov");
      wifiConfigured_ = true;
    }
  }

  bool isWiFiConnected() const { return WiFi.status() == WL_CONNECTED; }

  bool updateAndDraw(Adafruit_SSD1306& oled, const TouchEvents& ev, uint32_t nowMs) {
    if (ev.exitHold) { sfx_->play(SFX_MENU_BACK); return true; }
    if (ev.tap)      { use12h_ = !use12h_; sfx_->play(SFX_MENU_TICK); }
    if (ev.selectHold) {
      // Quick +1 hour timezone tweak right from the touch button!
      tzHours_ = (tzHours_ >= 14) ? -12 : (tzHours_ + 1);
      if (prefs_) prefs_->putInt("w_tz", tzHours_);
      if (wifiConfigured_) configTime(tzHours_ * 3600L, 0, "pool.ntp.org", "time.nist.gov");
      else baseEpoch_ += 3600;
      sfx_->play(SFX_SCORE);
    }

    uint8_t hh = 12, mm = 0, ss = 0;
    bool synced = false;
    struct tm ti;
    if (WiFi.status() == WL_CONNECTED && getLocalTime(&ti, 0)) {
      hh = ti.tm_hour; mm = ti.tm_min; ss = ti.tm_sec;
      synced = true;
    } else {
      uint32_t total = baseEpoch_ + (nowMs - bootMs_) / 1000UL;
      hh = (total / 3600UL) % 24;
      mm = (total / 60UL) % 60;
      ss = total % 60;
    }

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(2, 4);
    oled.print(synced ? F("WiFi NTP") : F("DESK CLK"));
    EyeEngine::drawMiniEyes(oled, 68, 7, nowMs, false);
    oled.setCursor(98, 4);
    oled.printf("UTC%+d", tzHours_);

    uint8_t dispH = hh;
    const char* ampm = "";
    if (use12h_) {
      ampm = (hh >= 12) ? "PM" : "AM";
      dispH = hh % 12;
      if (dispH == 0) dispH = 12;
    }

    oled.setTextSize(3);
    oled.setCursor(8, 22);
    bool colon = ((nowMs / 500) % 2 == 0);
    oled.printf("%02u%c%02u", dispH, colon ? ':' : ' ', mm);

    oled.setTextSize(1);
    oled.setCursor(102, 24); oled.printf(":%02u", ss);
    if (use12h_) { oled.setCursor(104, 36); oled.print(ampm); }

    oled.setCursor(4, 55);
    oled.print(F("TAP:12/24  HOLD:TZ+1"));
    drawAppExitBar(oled, ev);
    oled.display();
    return false;
  }

private:
  Preferences* prefs_ = nullptr;
  SoundEngine* sfx_   = nullptr;
  bool     wifiConfigured_ = false;
  bool     manualMode_     = false;
  bool     use12h_         = false;
  int      tzHours_        = 2;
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
  TOOL_COUNT
};

inline const char* toolTitle(ToolId t) {
  switch (t) {
    case TOOL_BREATHE:   return "Breathing Coach";
    case TOOL_MAGIC8:    return "Magic 8-Ball";
    case TOOL_DICE_COIN: return "Dice & Coin";
    case TOOL_JUKEBOX:   return "Robot Jukebox";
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
  }

  bool updateAndDraw(Adafruit_SSD1306& oled, const TouchEvents& ev, uint32_t nowMs) {
    if (ev.exitHold) {
      sfx_->stop();
      sfx_->play(SFX_MENU_BACK);
      return true;
    }

    switch (active_) {
      case TOOL_BREATHE:   runBreathe(oled, ev, nowMs);  break;
      case TOOL_MAGIC8:    runMagic8(oled, ev, nowMs);   break;
      case TOOL_DICE_COIN: runDiceCoin(oled, ev, nowMs); break;
      case TOOL_JUKEBOX:   runJukebox(oled, ev, nowMs);  break;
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

  SoundEngine* sfx_ = nullptr;
  ToolId   active_     = TOOL_BREATHE;
  uint32_t startMs_    = 0;
  bool     rolling_    = false;
  uint32_t rollEndMs_  = 0;
  uint8_t  answerIdx_  = 0;
  uint8_t  diceVal_    = 6;
  bool     isCoin_     = false;
  uint8_t  songIdx_    = 0;
};
