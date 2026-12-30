#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <BLE.h>
#include <hid/HIDTypes.h>
#include <math.h>
#include "config.h"
#include "input.h"
#include "sound.h"
#include "eyes.h"

// ============================================================================
// BLE HID Phone Music Controller ("Mini Agent")
// Works natively with ANY music/media app on Android (Samsung S26 Ultra),
// iOS, Windows, or macOS — pair once in Phone Bluetooth settings!
//
// Consumer Control ONLY (no keyboard collection -> never hides phone keyboard!)
//
// Exact Controls inside Music Control:
//   - 1 Tap             -> Play / Pause
//   - Hold ~1s + Rel    -> Previous Track
//   - 2 Taps in a row   -> Next Track
//   - 3 Taps in a row   -> Enter VOLUME UP section (Tap = Vol +, Hold = Back)
//   - 4 Taps in a row   -> Enter VOLUME DOWN section (Tap = Vol -, Hold = Back)
//   - Hold >= 2.0s      -> Exit Music Control back to Main Menu / Pet Mode
// ============================================================================

static constexpr uint8_t REPORT_ID_CONSUMER = 1;

static const uint8_t kConsumerReportMap[] = {
  USAGE_PAGE(1),      0x0C,  // Consumer
  USAGE(1),           0x01,  // Consumer Control
  COLLECTION(1),      0x01,  // Application
  REPORT_ID(1),       REPORT_ID_CONSUMER,

  LOGICAL_MINIMUM(1), 0x00,
  LOGICAL_MAXIMUM(1), 0x01,
  REPORT_SIZE(1),     0x01,  // 1 bit per media button
  REPORT_COUNT(1),    0x06,  // 6 buttons
  USAGE(1),           0xE9,  // Bit 0: Volume Up
  USAGE(1),           0xEA,  // Bit 1: Volume Down
  USAGE(1),           0xE2,  // Bit 2: Mute
  USAGE(1),           0xCD,  // Bit 3: Play / Pause
  USAGE(1),           0xB5,  // Bit 4: Scan Next Track
  USAGE(1),           0xB6,  // Bit 5: Scan Previous Track
  HIDINPUT(1),        0x02,  // Data, Variable, Absolute

  REPORT_SIZE(1),     0x02,  // 2 padding bits
  REPORT_COUNT(1),    0x01,
  HIDINPUT(1),        0x01,  // Constant
  END_COLLECTION(0)
};

static constexpr uint8_t MEDIA_VOL_UP    = (1 << 0);
static constexpr uint8_t MEDIA_VOL_DOWN  = (1 << 1);
static constexpr uint8_t MEDIA_MUTE      = (1 << 2);
static constexpr uint8_t MEDIA_PLAYPAUSE = (1 << 3);
static constexpr uint8_t MEDIA_NEXT      = (1 << 4);
static constexpr uint8_t MEDIA_PREV      = (1 << 5);

class MusicControllerApp {
public:
  enum SubMode : uint8_t {
    SUB_MAIN = 0,
    SUB_VOL_UP,
    SUB_VOL_DOWN
  };

  void begin(SoundEngine* sfx) {
    sfx_ = sfx;
    initBLE();
  }

  void enter() {
    subMode_      = SUB_MAIN;
    pendingTaps_  = 0;
    lastTapMs_    = 0;
    actionText_   = connected_ ? "READY" : "PAIR BT";
    actionMs_     = millis();
    prevHoldArmed_= false;
    volPulseMs_   = 0;
  }

  bool        isConnected()  const { return connected_; }
  uint16_t    commandsSent() const { return sentCount_; }
  const char* lastAction()   const { return actionText_ ? actionText_ : "NONE"; }

  // Returns true ONLY when BLE is actively connected and HID Consumer Control report was notified!
  bool sendMediaKey(uint8_t bitmask, const char* label) {
    actionText_ = label;
    actionMs_   = millis();
    Serial.printf("[MUSIC] Action=%s (BLE=%s)\n", label, connected_ ? "CONNECTED" : "NOT_PAIRED");

    if (!bleReady_ || !connected_) return false;
    uint8_t rpt = bitmask;
    inputConsumer_.setValue(&rpt, 1);
    inputConsumer_.notify();
    delay(25);
    rpt = 0x00;
    inputConsumer_.setValue(&rpt, 1);
    inputConsumer_.notify();
    if (sentCount_ < 65535U) sentCount_++;
    return true;
  }

  // Returns true to exit back to Main Menu / Pet Mode
  bool updateAndDraw(Adafruit_SSD1306& oled, const TouchEvents& ev, uint32_t nowMs) {
    if (subMode_ == SUB_VOL_UP || subMode_ == SUB_VOL_DOWN) {
      return runVolumeSubmode(oled, ev, nowMs);
    }
    return runMainMusicMode(oled, ev, nowMs);
  }

private:
  void initBLE() {
    BTStatus status = BLE.begin(BLE_DEVICE_NAME);
    if (!status) {
      Serial.printf("[BLE] Init failed: %s\n", status.toString());
      bleReady_ = false;
      return;
    }

    BLESecurity sec = BLE.getSecurity();
    sec.setIOCapability(BLEIOCapability::NoInputNoOutput);
    sec.setAuthenticationMode(true, false, true); // bonding=true, MITM=false, SC=true

    BLEServer server = BLE.createServer();
    server.onConnect([this](BLEServer, const BLEConnInfo& conn) {
      connected_ = true;
      Serial.printf("[BLE] Phone connected: %s\n", conn.getAddress().toString().c_str());
    });
    server.onDisconnect([this](BLEServer, const BLEConnInfo&, uint8_t reason) {
      connected_ = false;
      Serial.printf("[BLE] Phone disconnected (0x%02X), re-advertising...\n", reason);
      BLE.startAdvertising();
    });

    BLEHIDDevice hid(server);
    hid.manufacturer("MiniAgent");
    hid.pnp(0x02, 0x16C0, 0x05DF, 0x0100);
    hid.hidInfo(0x00, 0x01);
    hid.reportMap(kConsumerReportMap, sizeof(kConsumerReportMap));
    hid.setBatteryLevel(100);

    inputConsumer_ = hid.inputReport(REPORT_ID_CONSUMER);
    server.start();

    BLEAdvertising adv = BLE.getAdvertising();
    adv.setAppearance(BLE_APPEARANCE_HID_GENERIC);
    adv.setScanResponse(true);
    adv.start();

    bleReady_ = true;
    Serial.printf("[BLE] Advertising media remote as '%s'\n", BLE_DEVICE_NAME);
  }

  bool runMainMusicMode(Adafruit_SSD1306& oled, const TouchEvents& ev, uint32_t nowMs) {
    // Extra-long hold (>= 2.0s) -> Exit Music Control cleanly
    if (ev.musicExitHold) {
      pendingTaps_   = 0;
      prevHoldArmed_ = false;
      sfx_->play(SFX_MENU_BACK);
      return true;
    }

    // Track ~1s hold for PREVIOUS TRACK (0.70s .. 1.95s, fires cleanly on release!)
    if (ev.down && ev.heldMs >= TOUCH_PREV_MIN_MS && ev.heldMs < TOUCH_MUSIC_EXIT_MS) {
      if (!prevHoldArmed_) {
        prevHoldArmed_ = true;
        pendingTaps_   = 0;
        sfx_->play(SFX_MENU_TICK);
      }
    }
    if (ev.released && prevHoldArmed_) {
      prevHoldArmed_ = false;
      if (ev.lastHeldMs >= TOUCH_PREV_MIN_MS && ev.lastHeldMs < TOUCH_MUSIC_EXIT_MS) {
        sendMediaKey(MEDIA_PREV, "<< PREV");
        sfx_->play(SFX_MENU_BACK);
      }
    }

    // Multi-tap accumulation (1=Play/Pause, 2=Next, 3=Vol Up mode, 4=Vol Down mode)
    if (ev.tap) {
      if (pendingTaps_ < 4) pendingTaps_++;
      lastTapMs_ = nowMs;
      sfx_->play(SFX_MENU_TICK);
      // Commit immediately upon reaching 4 taps!
      if (pendingTaps_ == 4) {
        commitTaps(4, nowMs);
      }
    }

    if (pendingTaps_ > 0 && !ev.down && (nowMs - lastTapMs_ >= MUSIC_MULTITAP_GAP_MS)) {
      uint8_t n = pendingTaps_;
      pendingTaps_ = 0;
      commitTaps(n, nowMs);
    }

    // --- Render sleek Music Control HUD ---
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);

    // Header: Title + Bluetooth status badge
    oled.setCursor(2, 2);
    oled.print(F("MUSIC"));
    if (connected_) {
      oled.fillRoundRect(74, 1, 52, 9, 2, SSD1306_WHITE);
      oled.setTextColor(SSD1306_BLACK);
      oled.setCursor(78, 2);
      oled.print(F("BT LIVE"));
      oled.setTextColor(SSD1306_WHITE);
    } else {
      oled.drawRoundRect(58, 1, 69, 9, 2, SSD1306_WHITE);
      oled.setCursor(62, 2);
      oled.print((nowMs / 500) % 2 == 0 ? F("PAIR BT...") : F("Mini Agent"));
    }
    oled.drawFastHLine(0, 12, 128, SSD1306_WHITE);

    // Middle visual: animated equalizer + dancing mini-eyes or action banner
    if (prevHoldArmed_) {
      oled.setTextSize(2);
      oled.setCursor(16, 20);
      oled.print(F("<< PREV"));
      oled.setTextSize(1);
      oled.setCursor(10, 40);
      oled.print(F("Release=Prev Hold=Ex"));
    } else if (pendingTaps_ > 0) {
      // Live multi-tap visual counter dots!
      oled.setTextSize(1);
      oled.setCursor(20, 18);
      if (pendingTaps_ == 1)      oled.print(F("1: Play / Pause"));
      else if (pendingTaps_ == 2) oled.print(F("2: Next Track >>"));
      else if (pendingTaps_ == 3) oled.print(F("3: Volume UP (+)"));
      else                        oled.print(F("4: Volume DOWN (-)"));

      for (uint8_t i = 0; i < 4; i++) {
        int16_t cx = 34 + i * 20;
        if (i < pendingTaps_) oled.fillCircle(cx, 35, 5, SSD1306_WHITE);
        else                  oled.drawCircle(cx, 35, 5, SSD1306_WHITE);
      }
    } else {
      // Cute dancing mini eyes + animated equalizer bars
      int16_t bob = playingVisual_ ? (int16_t)(sinf(nowMs * 0.011f) * 2.0f) : 0;
      EyeEngine::drawMiniEyes(oled, 28, 24 + bob, nowMs, playingVisual_);

      // Equalizer bars on right side
      for (int i = 0; i < 7; i++) {
        int16_t h = playingVisual_
          ? (3 + (int16_t)(fabsf(sinf(nowMs * 0.009f + i * 0.85f)) * 15.0f))
          : 3;
        oled.fillRect(62 + i * 9, 36 - h, 6, h, SSD1306_WHITE);
      }

      // Action toast or compact legend
      oled.setCursor(4, 42);
      if (nowMs - actionMs_ < 1700 && actionText_) {
        oled.print(F("> "));
        oled.print(actionText_);
      } else {
        oled.print(F("1:Pl 2:Nx H:Pr 3/4:V"));
      }
    }

    // Bottom hint bar
    oled.setCursor(2, 55);
    oled.print(F("3x:Vol+ 4x:Vol- H2:Ex"));

    // Exit progress bar when holding past 1.3s toward 2.0s
    if (ev.down && ev.heldMs > 1250) {
      float p = constrain((float)(ev.heldMs - 1250) / (float)(TOUCH_MUSIC_EXIT_MS - 1250), 0.0f, 1.0f);
      oled.fillRect(0, 0, 128, 4, SSD1306_BLACK);
      oled.fillRect(2, 1, (int16_t)(p * 124.0f), 2, SSD1306_WHITE);
    }

    oled.display();
    return false;
  }

  void commitTaps(uint8_t n, uint32_t nowMs) {
    pendingTaps_ = 0;
    if (n == 1) {
      playingVisual_ = !playingVisual_;
      sendMediaKey(MEDIA_PLAYPAUSE, playingVisual_ ? "PLAY" : "PAUSE");
      sfx_->play(SFX_MENU_SELECT);
    } else if (n == 2) {
      playingVisual_ = true;
      sendMediaKey(MEDIA_NEXT, "NEXT >>");
      sfx_->play(SFX_HAPPY);
    } else if (n == 3) {
      subMode_    = SUB_VOL_UP;
      volLevel_   = min<int8_t>(volLevel_ + 1, 12);
      volPulseMs_ = nowMs;
      sendMediaKey(MEDIA_VOL_UP, "VOL +");
      sfx_->play(SFX_SCORE);
    } else if (n >= 4) {
      subMode_    = SUB_VOL_DOWN;
      volLevel_   = max<int8_t>(volLevel_ - 1, 0);
      volPulseMs_ = nowMs;
      sendMediaKey(MEDIA_VOL_DOWN, "VOL -");
      sfx_->play(SFX_ANNOYED);
    }
  }

  bool runVolumeSubmode(Adafruit_SSD1306& oled, const TouchEvents& ev, uint32_t nowMs) {
    bool isUp = (subMode_ == SUB_VOL_UP);

    // Hold >= 0.9s returns cleanly to Main Music Control screen
    if (ev.down && ev.heldMs >= 900) {
      subMode_    = SUB_MAIN;
      actionText_ = isUp ? "VOL+ DONE" : "VOL- DONE";
      actionMs_   = nowMs;
      sfx_->play(SFX_MENU_BACK);
      return false;
    }

    // Every single tap immediately steps Volume UP or Volume DOWN!
    if (ev.tap) {
      if (isUp) {
        volLevel_ = min<int8_t>(volLevel_ + 1, 12);
        sendMediaKey(MEDIA_VOL_UP, "VOL +");
        sfx_->play(SFX_SCORE);
      } else {
        volLevel_ = max<int8_t>(volLevel_ - 1, 0);
        sendMediaKey(MEDIA_VOL_DOWN, "VOL -");
        sfx_->play(SFX_MENU_TICK);
      }
      volPulseMs_ = nowMs;
    }

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(2, 3);
    oled.print(isUp ? F("VOLUME UP (+)") : F("VOLUME DOWN (-)"));
    oled.setCursor(98, 3);
    oled.print(connected_ ? F("BT") : F("NO BT"));
    oled.drawFastHLine(0, 12, 128, SSD1306_WHITE);

    // Big iconic speaker + big +/- symbol
    oled.fillRect(14, 25, 6, 10, SSD1306_WHITE);
    oled.fillTriangle(20, 25, 20, 35, 29, 20, SSD1306_WHITE);
    oled.fillTriangle(20, 35, 29, 20, 29, 40, SSD1306_WHITE);

    bool pulse = (nowMs - volPulseMs_ < 180);
    oled.setTextSize(3);
    oled.setCursor(pulse ? 40 : 42, 19);
    oled.print(isUp ? '+' : '-');

    // Visual step meter bars
    for (int i = 0; i < 8; i++) {
      int16_t bx = 68 + i * 7;
      int16_t bh = 5 + i * 2;
      if (i * 12 / 8 < volLevel_) oled.fillRect(bx, 40 - bh, 5, bh, SSD1306_WHITE);
      else                        oled.drawRect(bx, 40 - bh, 5, bh, SSD1306_WHITE);
    }

    oled.setTextSize(1);
    oled.setCursor(4, 54);
    oled.print(isUp ? F("TAP:Vol+   HOLD:Back") : F("TAP:Vol-   HOLD:Back"));

    // Progress bar for returning to Music main screen
    if (ev.down && ev.heldMs > 200) {
      float p = constrain((float)(ev.heldMs - 200) / 700.0f, 0.0f, 1.0f);
      oled.fillRect(2, 0, (int16_t)(p * 124.0f), 2, SSD1306_WHITE);
    }

    oled.display();
    return false;
  }

  SoundEngine*      sfx_          = nullptr;
  BLECharacteristic inputConsumer_;
  bool              bleReady_     = false;
  volatile bool     connected_    = false;
  uint16_t          sentCount_    = 0;

  SubMode           subMode_      = SUB_MAIN;
  uint8_t           pendingTaps_  = 0;
  uint32_t          lastTapMs_    = 0;
  bool              prevHoldArmed_= false;
  bool              playingVisual_= true;
  int8_t            volLevel_     = 6;
  uint32_t          volPulseMs_   = 0;
  const char*       actionText_   = nullptr;
  uint32_t          actionMs_     = 0;
};
