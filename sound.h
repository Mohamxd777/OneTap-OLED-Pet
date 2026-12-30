#pragma once
#include <Arduino.h>
#include "config.h"

// ============================================================================
// Non-blocking Robot Chirp, UI, Retro Game & Jukebox Sound Engine
// ============================================================================

struct ToneStep {
  uint16_t freq;     // 0 = silence / rest
  uint16_t durMs;
};

enum SoundEffect : uint8_t {
  SFX_NONE = 0,
  SFX_BOOT,
  SFX_BLINK,
  SFX_TAP,
  SFX_HAPPY,
  SFX_LOVE_PURR,
  SFX_ANNOYED,
  SFX_ANGRY,
  SFX_SAD,
  SFX_SURPRISED,
  SFX_SLEEPY,
  SFX_SUSPICIOUS,
  SFX_DIZZY,
  // Menu & UI SFX
  SFX_MENU_OPEN,
  SFX_MENU_TICK,
  SFX_MENU_SELECT,
  SFX_MENU_BACK,
  // Game SFX
  SFX_JUMP,
  SFX_FLAP,
  SFX_SCORE,
  SFX_PONG_HIT,
  SFX_BRICK_HIT,
  SFX_LASER,
  SFX_GAME_OVER,
  SFX_WIN,
  // Timer / Jukebox
  SFX_POMO_DONE,
  SFX_SONG_HAPPY,
  SFX_SONG_LULLABY,
  SFX_SONG_ARCADE
};

namespace SoundData {
  static const ToneStep BOOT[]        = {{880,60},{0,18},{1175,60},{0,18},{1568,85},{1760,115}};
  static const ToneStep BLINK[]       = {{1850,12}};
  static const ToneStep TAP[]         = {{1320,35},{1760,50}};
  static const ToneStep HAPPY[]       = {{1047,50},{1319,50},{1568,60},{2093,100}};
  static const ToneStep LOVE_PURR[]   = {{988,65},{1175,65},{1319,80},{0,30},{1175,60},{1568,110}};
  static const ToneStep ANNOYED[]     = {{420,80},{0,22},{330,115}};
  static const ToneStep ANGRY[]       = {{290,70},{210,70},{0,20},{260,70},{175,120}};
  static const ToneStep SAD[]         = {{659,100},{587,100},{494,130},{440,180}};
  static const ToneStep SURPRISED[]   = {{900,32},{1350,32},{1900,70}};
  static const ToneStep SLEEPY[]      = {{523,130},{466,140},{392,190}};
  static const ToneStep SUSPICIOUS[]  = {{740,60},{0,35},{698,85}};
  static const ToneStep DIZZY[]       = {{988,40},{1319,40},{880,40},{1175,40},{784,55}};

  static const ToneStep MENU_OPEN[]   = {{784,35},{1047,35},{1319,55}};
  static const ToneStep MENU_TICK[]   = {{1480,18}};
  static const ToneStep MENU_SELECT[] = {{1047,30},{1568,55}};
  static const ToneStep MENU_BACK[]   = {{988,35},{659,55}};

  static const ToneStep JUMP[]        = {{520,25},{780,35},{1040,40}};
  static const ToneStep FLAP[]        = {{640,22},{920,26}};
  static const ToneStep SCORE[]       = {{1319,40},{1760,75}};
  static const ToneStep PONG_HIT[]    = {{880,22}};
  static const ToneStep BRICK_HIT[]   = {{1175,20},{1480,22}};
  static const ToneStep LASER[]       = {{1800,15},{1200,15},{700,18}};
  static const ToneStep GAME_OVER[]   = {{494,110},{440,110},{392,110},{330,240}};
  static const ToneStep WIN[]         = {{1047,70},{1319,70},{1568,70},{2093,140},{1568,70},{2093,200}};

  static const ToneStep POMO_DONE[]   = {
    {1047,90},{1319,90},{1568,90},{2093,160},{0,90},
    {1047,90},{1319,90},{1568,90},{2093,220}
  };
  static const ToneStep SONG_HAPPY[]  = {
    {523,110},{659,110},{784,110},{1047,160},{0,50},
    {880,110},{784,110},{659,110},{784,180},{0,60},
    {659,100},{784,100},{1047,120},{1319,220}
  };
  static const ToneStep SONG_LULLABY[] = {
    {523,220},{659,220},{784,320},{0,60},
    {659,220},{587,220},{523,360},{0,80},
    {440,220},{523,220},{659,360}
  };
  static const ToneStep SONG_ARCADE[] = {
    {659,85},{659,85},{0,85},{659,85},{0,85},{523,85},{659,130},{784,210},{0,120},{392,210}
  };
}

class SoundEngine {
public:
  void begin() {
    pinMode(PIN_BUZZER, OUTPUT);
    digitalWrite(PIN_BUZZER, LOW);
  }

  void setMuted(bool m) {
    muted_ = m;
    if (muted_) stop();
  }

  bool isMuted() const  { return muted_; }
  bool isActive() const { return active_; }

  void stop() {
    noTone(PIN_BUZZER);
    digitalWrite(PIN_BUZZER, LOW);
    seq_ = nullptr;
    len_ = 0;
    idx_ = 0;
    active_ = false;
  }

  void play(SoundEffect sfx) {
    if (muted_) return;
    #define PLAY_SEQ(NAME) start(SoundData::NAME, sizeof(SoundData::NAME)/sizeof(ToneStep)); break
    switch (sfx) {
      case SFX_BOOT:         PLAY_SEQ(BOOT);
      case SFX_BLINK:        PLAY_SEQ(BLINK);
      case SFX_TAP:          PLAY_SEQ(TAP);
      case SFX_HAPPY:        PLAY_SEQ(HAPPY);
      case SFX_LOVE_PURR:    PLAY_SEQ(LOVE_PURR);
      case SFX_ANNOYED:      PLAY_SEQ(ANNOYED);
      case SFX_ANGRY:        PLAY_SEQ(ANGRY);
      case SFX_SAD:          PLAY_SEQ(SAD);
      case SFX_SURPRISED:    PLAY_SEQ(SURPRISED);
      case SFX_SLEEPY:       PLAY_SEQ(SLEEPY);
      case SFX_SUSPICIOUS:   PLAY_SEQ(SUSPICIOUS);
      case SFX_DIZZY:        PLAY_SEQ(DIZZY);
      case SFX_MENU_OPEN:    PLAY_SEQ(MENU_OPEN);
      case SFX_MENU_TICK:    PLAY_SEQ(MENU_TICK);
      case SFX_MENU_SELECT:  PLAY_SEQ(MENU_SELECT);
      case SFX_MENU_BACK:    PLAY_SEQ(MENU_BACK);
      case SFX_JUMP:         PLAY_SEQ(JUMP);
      case SFX_FLAP:         PLAY_SEQ(FLAP);
      case SFX_SCORE:        PLAY_SEQ(SCORE);
      case SFX_PONG_HIT:     PLAY_SEQ(PONG_HIT);
      case SFX_BRICK_HIT:    PLAY_SEQ(BRICK_HIT);
      case SFX_LASER:        PLAY_SEQ(LASER);
      case SFX_GAME_OVER:    PLAY_SEQ(GAME_OVER);
      case SFX_WIN:          PLAY_SEQ(WIN);
      case SFX_POMO_DONE:    PLAY_SEQ(POMO_DONE);
      case SFX_SONG_HAPPY:   PLAY_SEQ(SONG_HAPPY);
      case SFX_SONG_LULLABY: PLAY_SEQ(SONG_LULLABY);
      case SFX_SONG_ARCADE:  PLAY_SEQ(SONG_ARCADE);
      default: break;
    }
    #undef PLAY_SEQ
  }

  void update(uint32_t nowMs) {
    if (!active_ || seq_ == nullptr) return;
    if (nowMs - stepStartMs_ >= seq_[idx_].durMs) {
      idx_++;
      if (idx_ >= len_) {
        stop();
      } else {
        playCurrentStep(nowMs);
      }
    }
  }

private:
  void start(const ToneStep* seq, uint8_t len) {
    seq_ = seq;
    len_ = len;
    idx_ = 0;
    active_ = true;
    playCurrentStep(millis());
  }

  void playCurrentStep(uint32_t nowMs) {
    stepStartMs_ = nowMs;
    uint16_t f = seq_[idx_].freq;
    if (f == 0) {
      noTone(PIN_BUZZER);
      digitalWrite(PIN_BUZZER, LOW);
    } else {
      tone(PIN_BUZZER, f);
    }
  }

  const ToneStep* seq_ = nullptr;
  uint8_t len_ = 0;
  uint8_t idx_ = 0;
  uint32_t stepStartMs_ = 0;
  bool active_ = false;
  bool muted_ = false;
};
