#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>
#include "config.h"

// ============================================================================
// Pixel-Accurate Animated Eye, 14 Emotions & 18 Cute Activity Scenes Engine
// ============================================================================

enum Emotion : uint8_t {
  EMO_NORMAL = 0,
  EMO_HAPPY,
  EMO_LOVE,
  EMO_ANNOYED,
  EMO_ANGRY,
  EMO_SAD,
  EMO_SURPRISED,
  EMO_SLEEPY,
  EMO_SUSPICIOUS,
  EMO_DIZZY,
  EMO_WINK,
  EMO_STARRY,
  EMO_COOL,
  EMO_SHY,
  EMO_COUNT
};

enum ActivityScene : uint8_t {
  SCENE_NONE = 0,
  SCENE_READING,
  SCENE_WORKOUT,
  SCENE_COFFEE,
  SCENE_MUSIC,
  SCENE_NIGHT_SLEEP,
  SCENE_GAMER,
  SCENE_HACKER,
  SCENE_CHEF,
  SCENE_PIZZA,
  SCENE_RAINY,
  SCENE_SUNNY_COOL,
  SCENE_ROCKET,
  SCENE_HEARTBEAT,
  SCENE_MEDITATE,
  SCENE_PARTY,
  SCENE_GHOST,
  SCENE_CHARGING,
  SCENE_DJ_PARTY,
  SCENE_VINYL_SPIN,
  SCENE_EQ_WAVE,
  SCENE_LASER_PULSE,
  SCENE_CASSETTE_SPIN,
  SCENE_RETRO_SCOPE,
  SCENE_DANCING_ROBOT,
  SCENE_NEON_CITY,
  SCENE_OCEAN_WAVE,
  SCENE_SHOOTING_STARS,
  SCENE_RETRO_GAME,
  SCENE_COUNT
};

inline const char* emotionName(Emotion e) {
  switch (e) {
    case EMO_NORMAL:     return "Normal";
    case EMO_HAPPY:      return "Happy";
    case EMO_LOVE:       return "Love/Cuddle";
    case EMO_ANNOYED:    return "Annoyed";
    case EMO_ANGRY:      return "Angry";
    case EMO_SAD:        return "Sad";
    case EMO_SURPRISED:  return "Surprised";
    case EMO_SLEEPY:     return "Sleepy";
    case EMO_SUSPICIOUS: return "Suspicious";
    case EMO_DIZZY:      return "Dizzy";
    case EMO_WINK:       return "Wink";
    case EMO_STARRY:     return "Starry";
    case EMO_COOL:       return "Cool";
    case EMO_SHY:        return "Shy";
    default:             return "Unknown";
  }
}

inline const char* sceneName(ActivityScene s) {
  switch (s) {
    case SCENE_NONE:        return "Emotions";
    case SCENE_READING:     return "Reading Book";
    case SCENE_WORKOUT:     return "Workout Mode";
    case SCENE_COFFEE:      return "Coffee Break";
    case SCENE_MUSIC:       return "Music Vibe";
    case SCENE_NIGHT_SLEEP: return "Night Sleep";
    case SCENE_GAMER:       return "Gamer Mode";
    case SCENE_HACKER:      return "Hacker Code";
    case SCENE_CHEF:        return "Chef Flipping";
    case SCENE_PIZZA:       return "Pizza Time";
    case SCENE_RAINY:       return "Rainy Cozy";
    case SCENE_SUNNY_COOL:  return "Sunny Beach";
    case SCENE_ROCKET:      return "Space Rocket";
    case SCENE_HEARTBEAT:   return "Heartbeat Love";
    case SCENE_MEDITATE:    return "Zen Meditate";
    case SCENE_PARTY:       return "Party Confetti";
    case SCENE_GHOST:       return "Spooky Ghost";
    case SCENE_CHARGING:    return "Power Charge";
    case SCENE_DJ_PARTY:    return "DJ Party";
    case SCENE_VINYL_SPIN:    return "Vinyl Scratch";
    case SCENE_EQ_WAVE:       return "Equalizer Wave";
    case SCENE_LASER_PULSE:    return "Laser Pulse";
    case SCENE_CASSETTE_SPIN:  return "Cassette Spin";
    case SCENE_RETRO_SCOPE:    return "Retro Scope";
    case SCENE_DANCING_ROBOT:  return "Dancing Robot";
    case SCENE_NEON_CITY:      return "Neon City";
    case SCENE_OCEAN_WAVE:     return "Ocean Wave";
    case SCENE_SHOOTING_STARS: return "Shooting Stars";
    case SCENE_RETRO_GAME:     return "Retro Game";
    default:                   return "Scene";
  }
}

struct EyeTargets {
  float outerR;
  float pupilR;
  float lookX;
  float lookY;
  float topLid;
  float botLid;
  float browAngle;
  float bounceY;
  float mouthCurve;
  float mouthWidth;
  float mouthOpen;
};

class EyeEngine {
public:
  void begin() {
    uint32_t now = millis();
    nextBlinkMs_    = now + 2600;
    nextGazeMs_     = now + 1800;
    emotionStartMs_ = now;
    scene_          = SCENE_NONE;
    setEmotion(EMO_NORMAL, true);
  }

  void setEmotion(Emotion e, bool instant = false) {
    emotion_ = e;
    emotionStartMs_ = millis();
    target_ = baseTargetsFor(e);
    gazeOffsetX_ = 0.0f;
    gazeOffsetY_ = 0.0f;
    nextGazeMs_ = emotionStartMs_ + 1600;
    if (instant) cur_ = target_;
  }

  void setScene(ActivityScene s) {
    scene_ = s;
    sceneStartMs_ = millis();
    if (s == SCENE_NIGHT_SLEEP || s == SCENE_MEDITATE) setEmotion(EMO_SLEEPY);
    else if (s == SCENE_MUSIC || s == SCENE_COFFEE || s == SCENE_PARTY || s == SCENE_HEARTBEAT) setEmotion(EMO_HAPPY);
    else if (s == SCENE_SUNNY_COOL || s == SCENE_DJ_PARTY) setEmotion(EMO_COOL);
    else if (s == SCENE_ROCKET) setEmotion(EMO_STARRY);
    else setEmotion(EMO_NORMAL);
  }

  Emotion getEmotion() const { return emotion_; }
  ActivityScene getScene() const { return scene_; }

  void triggerBlink(bool doubleBlink = false) {
    if (blinkPhase_ == 0) {
      blinkPhase_ = 1;
      doubleBlinkPending_ = doubleBlink;
    }
  }

  bool update(float dtSec, uint32_t nowMs) {
    bool blinkStarted = false;
    float elapsed = (nowMs - emotionStartMs_) * 0.001f;

    updateGaze(nowMs);

    if (emotion_ != EMO_SURPRISED && emotion_ != EMO_LOVE && emotion_ != EMO_WINK) {
      if (blinkPhase_ == 0 && nowMs >= nextBlinkMs_) {
        blinkPhase_ = 1;
        doubleBlinkPending_ = (random(0, 100) < 22);
        blinkStarted = true;
      }
    }

    if (blinkPhase_ == 1) {
      float closeSpeed = (emotion_ == EMO_SLEEPY) ? 5.5f : 14.0f;
      blinkAmt_ += closeSpeed * dtSec;
      if (blinkAmt_ >= 1.0f) {
        blinkAmt_ = 1.0f; blinkPhase_ = 2;
        blinkHoldUntilMs_ = nowMs + ((emotion_ == EMO_SLEEPY) ? 140 : 45);
      }
    } else if (blinkPhase_ == 2) {
      if (nowMs >= blinkHoldUntilMs_) blinkPhase_ = 3;
    } else if (blinkPhase_ == 3) {
      float openSpeed = (emotion_ == EMO_SLEEPY) ? 4.5f : 11.5f;
      blinkAmt_ -= openSpeed * dtSec;
      if (blinkAmt_ <= 0.0f) {
        blinkAmt_ = 0.0f; blinkPhase_ = 0;
        if (doubleBlinkPending_) {
          doubleBlinkPending_ = false;
          nextBlinkMs_ = nowMs + 130;
        } else {
          uint32_t minGap = (emotion_ == EMO_SLEEPY) ? 1400 : 2400;
          uint32_t maxGap = (emotion_ == EMO_SLEEPY) ? 2800 : 5400;
          nextBlinkMs_ = nowMs + random(minGap, maxGap);
        }
      }
    }

    float smooth     = 1.0f - expf(-10.5f * dtSec);
    float fastSmooth = 1.0f - expf(-16.0f * dtSec);

    EyeTargets goal = target_;
    goal.lookX += gazeOffsetX_;
    goal.lookY += gazeOffsetY_;

    float breathY = sinf(nowMs * 0.0024f) * 0.7f;
    float shakeX  = 0.0f;
    float shakeY  = 0.0f;

    // Scene-specific lively eye & head motion
    switch (scene_) {
      case SCENE_READING: {
        float scan = fmodf(nowMs * 0.0012f, 2.0f);
        goal.outerR = 14.5f; goal.pupilR = 9.5f;
        goal.lookX  = (scan < 1.6f) ? (-4.0f + scan * 5.0f) : 4.0f - (scan - 1.6f) * 20.0f;
        goal.lookY  = 3.5f; goal.bounceY = -5.5f;
        break;
      }
      case SCENE_WORKOUT: {
        float rep = sinf(nowMs * 0.0075f);
        goal.outerR = 15.0f; goal.pupilR = 9.5f;
        goal.lookX = 0.0f; goal.lookY = -1.5f;
        goal.topLid = (rep > 0.3f) ? 0.34f : 0.12f;
        goal.browAngle = 0.55f; goal.bounceY = -4.0f - rep * 2.5f;
        goal.mouthCurve = (rep > 0.3f) ? -0.35f : 0.6f;
        break;
      }
      case SCENE_COFFEE:
        goal.outerR = 15.5f; goal.pupilR = 10.0f; goal.lookX = -2.5f; goal.lookY = 1.5f;
        goal.botLid = 0.25f; goal.bounceY = -4.5f + sinf(nowMs * 0.003f) * 1.0f;
        break;
      case SCENE_MUSIC:
      case SCENE_DJ_PARTY: {
        float beat = fabsf(sinf(nowMs * 0.0085f));
        goal.outerR = 15.5f; goal.pupilR = 10.0f;
        goal.lookX  = sinf(nowMs * 0.0042f) * 4.5f; goal.lookY = -2.0f;
        goal.botLid = 0.22f; goal.bounceY = -3.0f - beat * 3.5f;
        shakeX = sinf(nowMs * 0.0042f) * 2.6f;
        break;
      }
      case SCENE_NIGHT_SLEEP:
        goal.topLid = 0.85f; goal.bounceY = 2.0f + sinf(nowMs * 0.0015f) * 2.0f;
        goal.mouthCurve = 0.15f; goal.mouthWidth = 4.0f;
        break;
      case SCENE_GAMER:
        goal.outerR = 15.0f; goal.pupilR = 9.0f;
        goal.lookX = sinf(nowMs * 0.009f) * 5.0f; goal.lookY = 2.5f;
        goal.topLid = 0.22f; goal.browAngle = 0.4f; goal.bounceY = -5.5f;
        break;
      case SCENE_HACKER:
        goal.outerR = 14.0f; goal.pupilR = 8.5f;
        goal.lookX = sinf(nowMs * 0.006f) * 4.0f; goal.lookY = 0.0f;
        goal.topLid = 0.15f; goal.bounceY = -2.0f;
        break;
      case SCENE_CHEF:
        goal.outerR = 14.5f; goal.pupilR = 9.5f;
        goal.lookX = 0.0f; goal.lookY = -2.0f - fabsf(sinf(nowMs * 0.005f)) * 3.0f;
        goal.bounceY = 1.5f;
        break;
      case SCENE_PIZZA:
        goal.outerR = 15.5f; goal.pupilR = 10.5f;
        goal.lookX = -2.0f; goal.lookY = 3.0f; goal.botLid = 0.2f;
        goal.bounceY = -4.5f + fabsf(sinf(nowMs * 0.011f)) * 1.5f;
        break;
      case SCENE_RAINY:
        goal.outerR = 15.0f; goal.pupilR = 10.0f;
        goal.lookX = 3.0f; goal.lookY = -1.5f; goal.bounceY = 1.5f;
        break;
      case SCENE_SUNNY_COOL:
        goal.outerR = 16.0f; goal.pupilR = 10.0f;
        goal.bounceY = 1.0f + sinf(nowMs * 0.003f) * 1.5f;
        break;
      case SCENE_ROCKET:
        goal.outerR = 17.0f; goal.pupilR = 10.5f;
        goal.lookX = cosf(nowMs * 0.002f) * 4.5f; goal.lookY = -3.0f;
        goal.bounceY = 2.0f;
        break;
      case SCENE_HEARTBEAT: {
        float pulse = powf(0.5f + 0.5f * sinf(nowMs * 0.007f), 4.0f);
        goal.outerR = 15.0f + pulse * 2.0f; goal.pupilR = 10.0f;
        goal.botLid = 0.25f; goal.bounceY = -4.0f;
        break;
      }
      case SCENE_MEDITATE:
        goal.topLid = 0.88f; goal.outerR = 15.0f;
        goal.bounceY = sinf(nowMs * 0.0022f) * 4.0f - 2.0f;
        goal.mouthCurve = 0.65f; goal.mouthWidth = 6.0f;
        break;
      case SCENE_PARTY:
        goal.outerR = 15.5f; goal.pupilR = 10.0f;
        goal.botLid = 0.22f;
        goal.bounceY = 2.0f - fabsf(sinf(nowMs * 0.008f)) * 4.0f;
        break;
      case SCENE_GHOST:
        goal.outerR = 15.0f; goal.pupilR = 8.0f;
        goal.lookX = 4.0f; goal.lookY = -1.0f;
        goal.bounceY = sinf(nowMs * 0.004f) * 3.0f;
        goal.mouthOpen = 0.8f; goal.mouthWidth = 4.0f;
        break;
      case SCENE_CHARGING:
        goal.outerR = 15.0f; goal.pupilR = 10.0f;
        goal.botLid = 0.25f; goal.bounceY = -5.0f;
        break;
      case SCENE_NONE:
      default:
        if (emotion_ == EMO_HAPPY)      breathY = -fabsf(sinf(elapsed * 5.8f)) * 2.4f;
        else if (emotion_ == EMO_LOVE)  { breathY = sinf(elapsed * 4.2f) * 1.8f; shakeX = sinf(elapsed * 3.1f) * 1.4f; }
        else if (emotion_ == EMO_ANNOYED) { if (elapsed < 0.45f) shakeX = sinf(elapsed * 48.0f) * 1.6f * (1.0f - elapsed / 0.45f); }
        else if (emotion_ == EMO_ANGRY) { shakeX = sinf(nowMs * 0.055f) * 1.3f; shakeY = cosf(nowMs * 0.072f) * 0.8f; }
        else if (emotion_ == EMO_SAD)   breathY = sinf(elapsed * 1.8f) * 1.1f;
        else if (emotion_ == EMO_SURPRISED) { if (elapsed < 0.30f) shakeY = -sinf(elapsed / 0.30f * 3.14159f) * 3.5f; }
        else if (emotion_ == EMO_SLEEPY) breathY = sinf(elapsed * 1.4f) * 1.8f;
        else if (emotion_ == EMO_DIZZY) { goal.lookX = cosf(elapsed * 5.5f) * 5.2f; goal.lookY = sinf(elapsed * 5.5f) * 4.5f; }
        else if (emotion_ == EMO_SHY)   { shakeX = sinf(elapsed * 2.5f) * 1.2f; }
        break;
    }

    cur_.outerR     += (goal.outerR     - cur_.outerR)     * smooth;
    cur_.pupilR     += (goal.pupilR     - cur_.pupilR)     * fastSmooth;
    cur_.lookX      += (goal.lookX      - cur_.lookX)      * fastSmooth;
    cur_.lookY      += (goal.lookY      - cur_.lookY)      * fastSmooth;
    cur_.topLid     += (goal.topLid     - cur_.topLid)     * smooth;
    cur_.botLid     += (goal.botLid     - cur_.botLid)     * smooth;
    cur_.browAngle  += (goal.browAngle  - cur_.browAngle)  * smooth;
    cur_.bounceY    += ((goal.bounceY + breathY + shakeY) - cur_.bounceY) * fastSmooth;
    cur_.mouthCurve += (goal.mouthCurve - cur_.mouthCurve) * smooth;
    cur_.mouthWidth += (goal.mouthWidth - cur_.mouthWidth) * smooth;
    cur_.mouthOpen  += (goal.mouthOpen  - cur_.mouthOpen)  * smooth;
    shakeOffsetX_ = shakeX;

    return blinkStarted;
  }

  void draw(Adafruit_SSD1306& oled, uint32_t nowMs, float menuHoldProgress = 0.0f, bool flush = true) {
    oled.clearDisplay();

    int16_t leftCx  = (int16_t)roundf(32.0f + shakeOffsetX_);
    int16_t rightCx = (int16_t)roundf(96.0f + shakeOffsetX_);
    int16_t eyeCy   = (int16_t)roundf(25.0f + cur_.bounceY);

    if (scene_ == SCENE_NONE && emotion_ == EMO_LOVE) {
      drawLoveEye(oled, leftCx, eyeCy);
      drawLoveEye(oled, rightCx, eyeCy);
      drawBlushCheeks(oled, leftCx, rightCx, eyeCy);
      drawFloatingHearts(oled, nowMs);
    } else if (scene_ == SCENE_NONE && emotion_ == EMO_WINK) {
      float effTopLid = cur_.topLid + (1.0f - cur_.topLid) * blinkAmt_;
      drawSingleEye(oled, leftCx, eyeCy, false, effTopLid, cur_.botLid, nowMs);
      drawLoveEye(oled, rightCx, eyeCy); // Right eye cute playful wink!
      drawBlushCheeks(oled, leftCx, rightCx, eyeCy);
    } else {
      float effTopLid = cur_.topLid + (1.0f - cur_.topLid) * blinkAmt_;
      float effBotLid = cur_.botLid + (1.0f - cur_.botLid) * (blinkAmt_ * 0.25f);

      drawSingleEye(oled, leftCx,  eyeCy, false, effTopLid, effBotLid, nowMs);
      drawSingleEye(oled, rightCx, eyeCy, true,  effTopLid, effBotLid, nowMs);

      if (scene_ == SCENE_NONE) {
        if (emotion_ == EMO_HAPPY || emotion_ == EMO_SHY) drawBlushCheeks(oled, leftCx, rightCx, eyeCy);
        else if (emotion_ == EMO_SLEEPY) drawSleepyZzz(oled, nowMs);
        else if (emotion_ == EMO_ANGRY)  drawAngerVein(oled, nowMs);
        else if (emotion_ == EMO_COOL)   drawSunglasses(oled, leftCx, rightCx, eyeCy, nowMs);
      }
    }

    // Mouth (skip if a bottom prop occupies the mouth area)
    bool hideMouth = (scene_ == SCENE_READING || scene_ == SCENE_COFFEE ||
                      scene_ == SCENE_GAMER   || scene_ == SCENE_HEARTBEAT ||
                      scene_ == SCENE_CHARGING || scene_ == SCENE_PIZZA ||
                      scene_ == SCENE_DJ_PARTY);
    if (!hideMouth) {
      drawMouth(oled, (int16_t)roundf(64.0f + shakeOffsetX_),
                (int16_t)roundf(45.0f + cur_.bounceY * 0.65f), nowMs);
    }

    // Scene props!
    switch (scene_) {
      case SCENE_READING:     drawReadingBook(oled, nowMs); break;
      case SCENE_WORKOUT:     drawWorkoutProps(oled, nowMs); break;
      case SCENE_COFFEE:      drawCoffeeProps(oled, nowMs); break;
      case SCENE_MUSIC:       drawMusicNotes(oled, nowMs); break;
      case SCENE_NIGHT_SLEEP: drawNightProps(oled, nowMs); break;
      case SCENE_GAMER:       drawGamerProps(oled, nowMs); break;
      case SCENE_HACKER:      drawHackerProps(oled, leftCx, rightCx, eyeCy, nowMs); break;
      case SCENE_CHEF:        drawChefProps(oled, nowMs); break;
      case SCENE_PIZZA:       drawPizzaProps(oled, nowMs); break;
      case SCENE_RAINY:       drawRainyProps(oled, nowMs); break;
      case SCENE_SUNNY_COOL:  drawSunnyProps(oled, leftCx, rightCx, eyeCy, nowMs); break;
      case SCENE_ROCKET:      drawRocketProps(oled, nowMs); break;
      case SCENE_HEARTBEAT:   drawHeartbeatProps(oled, nowMs); break;
      case SCENE_MEDITATE:    drawMeditateProps(oled, nowMs); break;
      case SCENE_PARTY:       drawPartyProps(oled, nowMs); break;
      case SCENE_GHOST:       drawGhostProps(oled, nowMs); break;
      case SCENE_CHARGING:    drawChargingProps(oled, nowMs); break;
      case SCENE_DJ_PARTY:    drawDjPartyProps(oled, leftCx, rightCx, eyeCy, nowMs); break;
      case SCENE_VINYL_SPIN:    drawVinylSpinProps(oled, leftCx, rightCx, eyeCy, nowMs); break;
      case SCENE_EQ_WAVE:       drawEqWaveProps(oled, nowMs); break;
      case SCENE_LASER_PULSE:    drawLaserPulseProps(oled, nowMs); break;
      case SCENE_CASSETTE_SPIN:  drawCassetteSpinProps(oled, nowMs); break;
      case SCENE_RETRO_SCOPE:    drawRetroScopeProps(oled, nowMs); break;
      case SCENE_DANCING_ROBOT:  drawDancingRobotProps(oled, nowMs); break;
      case SCENE_NEON_CITY:      drawNeonCityProps(oled, nowMs); break;
      case SCENE_OCEAN_WAVE:     drawOceanWaveProps(oled, nowMs); break;
      case SCENE_SHOOTING_STARS: drawShootingStarsProps(oled, nowMs); break;
      case SCENE_RETRO_GAME:     drawRetroGameProps(oled, nowMs); break;
      default: break;
    }

    if (menuHoldProgress > 0.02f) {
      int16_t barW = (int16_t)roundf(menuHoldProgress * 84.0f);
      oled.fillRect(20, 0, 88, 9, SSD1306_BLACK);
      oled.drawRect(21, 1, 86, 7, SSD1306_WHITE);
      if (barW > 0) oled.fillRect(22, 2, barW, 5, SSD1306_WHITE);
    }

    if (flush) oled.display();
  }

  static void drawMiniEyes(Adafruit_SSD1306& oled, int16_t cx, int16_t cy, uint32_t nowMs, bool happy = false) {
    bool blink = ((nowMs % 4200) < 130);
    int16_t lx = cx - 11, rx = cx + 11;
    if (blink) {
      oled.drawFastHLine(lx - 4, cy, 9, SSD1306_WHITE);
      oled.drawFastHLine(rx - 4, cy, 9, SSD1306_WHITE);
      return;
    }
    if (happy) {
      oled.drawCircle(lx, cy + 2, 5, SSD1306_WHITE);
      oled.fillRect(lx - 6, cy + 2, 13, 6, SSD1306_BLACK);
      oled.drawCircle(rx, cy + 2, 5, SSD1306_WHITE);
      oled.fillRect(rx - 6, cy + 2, 13, 6, SSD1306_BLACK);
    } else {
      int8_t gx = (int8_t)roundf(sinf(nowMs * 0.0011f) * 1.5f);
      oled.fillCircle(lx, cy, 5, SSD1306_WHITE);
      oled.fillCircle(lx - 1 + gx, cy - 1, 3, SSD1306_BLACK);
      oled.drawPixel(lx - 2 + gx, cy - 2, SSD1306_WHITE);
      oled.fillCircle(rx, cy, 5, SSD1306_WHITE);
      oled.fillCircle(rx - 1 + gx, cy - 1, 3, SSD1306_BLACK);
      oled.drawPixel(rx - 2 + gx, cy - 2, SSD1306_WHITE);
    }
  }

private:
  EyeTargets baseTargetsFor(Emotion e) {
    switch (e) {
      case EMO_NORMAL:     return {18.0f, 12.0f, -4.5f, -3.5f, 0.00f, 0.00f,  0.00f,  0.0f,  1.00f, 7.0f, 0.0f};
      case EMO_HAPPY:      return {18.0f, 11.5f, -3.0f, -2.5f, 0.00f, 0.25f,  0.00f, -2.0f,  1.15f, 9.0f, 0.22f};
      case EMO_LOVE:       return {18.0f, 12.0f,  0.0f, -2.0f, 0.00f, 0.40f,  0.00f, -1.0f,  1.10f, 8.0f, 0.0f};
      case EMO_ANNOYED:    return {18.0f, 11.0f, -5.5f, -1.5f, 0.38f, 0.08f,  0.42f,  1.0f, -0.15f, 7.5f, 0.0f};
      case EMO_ANGRY:      return {18.0f,  9.5f, -3.5f,  0.0f, 0.44f, 0.14f,  0.95f,  1.5f, -0.90f, 8.5f, 0.0f};
      case EMO_SAD:        return {18.0f, 12.5f, -4.5f,  3.0f, 0.30f, 0.00f, -0.85f,  2.5f, -0.85f, 6.5f, 0.0f};
      case EMO_SURPRISED:  return {19.0f,  7.0f,  0.0f, -1.0f, 0.00f, 0.00f,  0.00f, -1.5f,  0.00f, 4.0f, 1.0f};
      case EMO_SLEEPY:     return {18.0f, 12.0f, -3.5f,  1.5f, 0.58f, 0.12f, -0.15f,  2.0f,  0.20f, 4.5f, 0.0f};
      case EMO_SUSPICIOUS: return {18.0f, 10.5f,  5.5f, -1.0f, 0.42f, 0.28f,  0.18f,  0.5f,  0.00f, 7.0f, 0.0f};
      case EMO_DIZZY:      return {18.0f, 10.0f,  0.0f,  0.0f, 0.08f, 0.08f,  0.00f,  0.0f,  0.00f, 8.0f, 0.0f};
      case EMO_WINK:       return {18.0f, 11.5f, -3.0f, -3.0f, 0.00f, 0.10f,  0.00f, -1.0f,  1.15f, 8.5f, 0.0f};
      case EMO_STARRY:     return {19.0f, 12.0f,  0.0f, -1.0f, 0.00f, 0.00f,  0.00f, -1.5f,  1.10f, 8.0f, 0.20f};
      case EMO_COOL:       return {18.0f, 11.0f, -3.0f, -2.0f, 0.18f, 0.00f,  0.00f,  0.0f,  0.75f, 8.0f, 0.0f};
      case EMO_SHY:        return {17.5f, 12.0f,  4.5f,  2.5f, 0.15f, 0.10f, -0.35f,  1.5f,  0.40f, 5.0f, 0.0f};
      default:             return {18.0f, 12.0f, -4.5f, -3.5f, 0.00f, 0.00f,  0.00f,  0.0f,  1.00f, 7.0f, 0.0f};
    }
  }

  void updateGaze(uint32_t nowMs) {
    if (emotion_ == EMO_DIZZY || scene_ != SCENE_NONE) return;
    if (nowMs >= nextGazeMs_) {
      if (emotion_ == EMO_NORMAL) {
        int pick = random(0, 10);
        if (pick < 5)      { gazeOffsetX_ = 0.0f; gazeOffsetY_ = 0.0f; }
        else if (pick < 7) { gazeOffsetX_ = 9.0f; gazeOffsetY_ = 0.0f; }
        else if (pick < 9) { gazeOffsetX_ = 4.5f; gazeOffsetY_ = -1.5f; }
        else               { gazeOffsetX_ = 2.0f; gazeOffsetY_ = 4.5f; }
        nextGazeMs_ = nowMs + random(1700, 3800);
      } else if (emotion_ == EMO_SUSPICIOUS) {
        gazeOffsetX_ = (gazeOffsetX_ > -2.0f) ? -11.0f : 0.0f;
        gazeOffsetY_ = 0.0f;
        nextGazeMs_ = nowMs + random(900, 1500);
      } else if (emotion_ == EMO_SHY) {
        gazeOffsetX_ = (random(0, 2) == 0) ? 0.0f : -8.5f;
        gazeOffsetY_ = 0.5f;
        nextGazeMs_ = nowMs + random(1100, 2100);
      } else {
        gazeOffsetX_ = 0.0f; gazeOffsetY_ = 0.0f;
        nextGazeMs_ = nowMs + 2000;
      }
    }
  }

  void drawSingleEye(Adafruit_SSD1306& oled, int16_t cx, int16_t cy,
                     bool isRight, float topLid, float botLid, uint32_t nowMs) {
    int16_t R  = (int16_t)roundf(cur_.outerR);
    int16_t Rp = (int16_t)roundf(cur_.pupilR);

    if (topLid >= 0.94f) {
      int16_t lineY = cy + 3;
      for (int16_t dx = -R + 3; dx <= R - 3; dx++) {
        float nx = (float)dx / (float)(R - 3);
        int16_t dy = (int16_t)roundf((1.0f - nx * nx) * 2.5f);
        oled.drawPixel(cx + dx, lineY + dy, SSD1306_WHITE);
        oled.drawPixel(cx + dx, lineY + dy + 1, SSD1306_WHITE);
      }
      return;
    }

    oled.fillCircle(cx, cy, R, SSD1306_WHITE);

    float lx = cur_.lookX, ly = cur_.lookY;
    float maxOff = (float)(R - Rp + 1.5f);
    float dist = sqrtf(lx * lx + ly * ly);
    if (dist > maxOff && dist > 0.001f) { lx *= maxOff / dist; ly *= maxOff / dist; }
    int16_t px = cx + (int16_t)roundf(lx);
    int16_t py = cy + (int16_t)roundf(ly);
    oled.fillCircle(px, py, Rp, SSD1306_BLACK);
    oled.drawCircle(cx, cy, R, SSD1306_WHITE);

    if (emotion_ == EMO_STARRY) {
      // Twinkling 4-point star sparkle inside the pupil!
      int16_t sr = 4 + ((nowMs / 200) % 2);
      oled.drawFastHLine(px - sr, py, sr * 2 + 1, SSD1306_WHITE);
      oled.drawFastVLine(px, py - sr, sr * 2 + 1, SSD1306_WHITE);
      oled.fillRect(px - 1, py - 1, 3, 3, SSD1306_WHITE);
    } else {
      int16_t gx = (Rp <= 8) ? (px - 2) : (px - 3);
      int16_t gy = (Rp <= 8) ? (py - 2) : (py - 3);
      drawGlintDot(oled, gx, gy);
    }

    if (emotion_ == EMO_SAD) oled.fillRect(px + 3, py + 4, 2, 2, SSD1306_WHITE);
    else if (emotion_ == EMO_HAPPY && ((nowMs / 250) % 2 == 0)) oled.drawPixel(px + 4, py + 4, SSD1306_WHITE);

    int16_t topY = cy - R - 2;
    int16_t baseCutY = (cy - R) + (int16_t)roundf(topLid * (2 * R + 2));

    if (topLid > 0.01f || fabsf(cur_.browAngle) > 0.03f) {
      float slopePx = cur_.browAngle * 11.0f;
      int16_t leftCutY  = !isRight ? (baseCutY - (int16_t)roundf(slopePx * 0.55f)) : (baseCutY + (int16_t)roundf(slopePx * 0.75f));
      int16_t rightCutY = !isRight ? (baseCutY + (int16_t)roundf(slopePx * 0.75f)) : (baseCutY - (int16_t)roundf(slopePx * 0.55f));
      int16_t x0 = cx - R - 2, x1 = cx + R + 2;
      int32_t r2 = (int32_t)R * (int32_t)R;
      for (int16_t x = x0; x <= x1; x++) {
        float t = (float)(x - x0) / (float)(x1 - x0);
        int16_t cutY = (int16_t)roundf(leftCutY + t * (rightCutY - leftCutY));
        if (cutY > topY) oled.drawFastVLine(x, topY, cutY - topY, SSD1306_BLACK);
        if (topLid > 0.20f && blinkAmt_ < 0.5f) {
          int32_t dx = x - cx, dy = cutY - cy;
          if (dx * dx + dy * dy <= r2) {
            oled.drawPixel(x, cutY, SSD1306_WHITE);
            oled.drawPixel(x, cutY + 1, SSD1306_WHITE);
          }
        }
      }
    }

    if (botLid > 0.02f) {
      if (emotion_ == EMO_HAPPY || scene_ == SCENE_COFFEE || scene_ == SCENE_MUSIC || scene_ == SCENE_PARTY) {
        int16_t cheekCy = cy + R + 16 - (int16_t)roundf(botLid * 26.0f);
        oled.fillCircle(cx, cheekCy, R + 4, SSD1306_BLACK);
      } else {
        int16_t botCutH = (int16_t)roundf(botLid * (2 * R));
        oled.fillRect(cx - R - 2, (cy + R + 1) - botCutH, 2 * R + 5, botCutH + 3, SSD1306_BLACK);
      }
    }
  }

  void drawGlintDot(Adafruit_SSD1306& oled, int16_t cx, int16_t cy) {
    oled.fillRect(cx - 1, cy - 2, 2, 4, SSD1306_WHITE);
    oled.fillRect(cx - 2, cy - 1, 4, 2, SSD1306_WHITE);
  }

  void drawLoveEye(Adafruit_SSD1306& oled, int16_t cx, int16_t cy) {
    oled.fillCircle(cx, cy + 5, 16, SSD1306_WHITE);
    oled.fillCircle(cx, cy + 10, 14, SSD1306_BLACK);
    oled.fillRect(cx - 18, cy + 7, 37, 20, SSD1306_BLACK);
  }

  void drawSunglasses(Adafruit_SSD1306& oled, int16_t lcx, int16_t rcx, int16_t cy, uint32_t nowMs) {
    // Cool pixel sunglasses with animated diagonal shine!
    oled.fillRect(lcx - 20, cy - 10, 40, 18, SSD1306_BLACK);
    oled.fillRect(rcx - 20, cy - 10, 40, 18, SSD1306_BLACK);
    oled.fillRoundRect(lcx - 19, cy - 9, 38, 17, 3, SSD1306_WHITE);
    oled.fillRoundRect(rcx - 19, cy - 9, 38, 17, 3, SSD1306_WHITE);
    oled.fillRect(lcx + 19, cy - 7, (rcx - 19) - (lcx + 19), 4, SSD1306_WHITE); // bridge
    // Animated dark lens interior + diagonal shine streak
    oled.fillRoundRect(lcx - 16, cy - 6, 32, 11, 2, SSD1306_BLACK);
    oled.fillRoundRect(rcx - 16, cy - 6, 32, 11, 2, SSD1306_BLACK);
    int16_t gl = ((nowMs / 45) % 34) - 14;
    for (int16_t cx : {lcx, rcx}) {
      if (gl >= -12 && gl <= 10) {
        oled.drawLine(cx + gl, cy - 5, cx + gl - 5, cy + 4, SSD1306_WHITE);
        oled.drawLine(cx + gl + 1, cy - 5, cx + gl - 4, cy + 4, SSD1306_WHITE);
      }
    }
  }

  void drawBlushCheeks(Adafruit_SSD1306& oled, int16_t lcx, int16_t rcx, int16_t cy) {
    int16_t by = cy + 19;
    for (int i = 0; i < 3; i++) {
      oled.drawLine(lcx - 16 + i * 4, by + 2, lcx - 14 + i * 4, by, SSD1306_WHITE);
      oled.drawLine(rcx + 6 + i * 4, by + 2, rcx + 8 + i * 4, by, SSD1306_WHITE);
    }
  }

  void drawTinyHeart(Adafruit_SSD1306& oled, int16_t x, int16_t y) {
    oled.drawPixel(x + 1, y, SSD1306_WHITE); oled.drawPixel(x + 3, y, SSD1306_WHITE);
    oled.fillRect(x, y + 1, 5, 2, SSD1306_WHITE);
    oled.fillRect(x + 1, y + 3, 3, 1, SSD1306_WHITE);
    oled.drawPixel(x + 2, y + 4, SSD1306_WHITE);
  }

  void drawFloatingHearts(Adafruit_SSD1306& oled, uint32_t nowMs) {
    float p1 = fmodf(nowMs * 0.0012f, 1.0f), p2 = fmodf(nowMs * 0.0012f + 0.5f, 1.0f);
    drawTinyHeart(oled, 61 + (int16_t)(sinf(p1 * 6.28f) * 3.0f), 14 - (int16_t)(p1 * 12.0f));
    drawTinyHeart(oled, 61 + (int16_t)(cosf(p2 * 6.28f) * 4.0f), 26 - (int16_t)(p2 * 14.0f));
  }

  void drawSleepyZzz(Adafruit_SSD1306& oled, uint32_t nowMs) {
    float p1 = fmodf(nowMs * 0.0007f, 1.0f), p2 = fmodf(nowMs * 0.0007f + 0.5f, 1.0f);
    oled.setTextSize(1); oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(114 + (int16_t)(sinf(p1 * 6.28f) * 2.0f), 14 - (int16_t)(p1 * 10.0f)); oled.print('z');
    oled.setCursor(59 + (int16_t)(cosf(p2 * 6.28f) * 2.0f), 16 - (int16_t)(p2 * 12.0f)); oled.print('Z');
  }

  void drawAngerVein(Adafruit_SSD1306& oled, uint32_t nowMs) {
    int16_t ox = 64, oy = 8 + (((nowMs / 180) % 2) ? 1 : 0);
    oled.drawLine(ox - 5, oy - 2, ox - 2, oy - 2, SSD1306_WHITE); oled.drawLine(ox - 2, oy - 2, ox - 2, oy - 5, SSD1306_WHITE);
    oled.drawLine(ox + 2, oy - 5, ox + 2, oy - 2, SSD1306_WHITE); oled.drawLine(ox + 2, oy - 2, ox + 5, oy - 2, SSD1306_WHITE);
    oled.drawLine(ox - 5, oy + 2, ox - 2, oy + 2, SSD1306_WHITE); oled.drawLine(ox - 2, oy + 2, ox - 2, oy + 5, SSD1306_WHITE);
    oled.drawLine(ox + 2, oy + 5, ox + 2, oy + 2, SSD1306_WHITE); oled.drawLine(ox + 2, oy + 2, ox + 5, oy + 2, SSD1306_WHITE);
  }

  // ===================== 18 CUTE ACTIVITY SCENE PROPS =====================
  void drawReadingBook(Adafruit_SSD1306& oled, uint32_t nowMs) {
    oled.fillRect(36, 42, 56, 20, SSD1306_BLACK);
    oled.drawLine(64, 46, 38, 42, SSD1306_WHITE); oled.drawLine(64, 46, 90, 42, SSD1306_WHITE);
    oled.drawLine(38, 42, 38, 59, SSD1306_WHITE); oled.drawLine(90, 42, 90, 59, SSD1306_WHITE);
    oled.drawLine(64, 46, 64, 62, SSD1306_WHITE);
    oled.drawLine(38, 59, 64, 62, SSD1306_WHITE); oled.drawLine(90, 59, 64, 62, SSD1306_WHITE);
    for (int i = 0; i < 3; i++) {
      oled.drawLine(43, 47 + i * 4, 59, 49 + i * 4, SSD1306_WHITE);
      oled.drawLine(69, 49 + i * 4, 85, 47 + i * 4, SSD1306_WHITE);
    }
    float flip = fmodf(nowMs * 0.000625f, 1.0f);
    if (flip > 0.80f) {
      float t = (flip - 0.80f) / 0.20f;
      int16_t px = 90 - (int16_t)(t * 52.0f);
      int16_t py = 42 - (int16_t)(sinf(t * 3.14159f) * 8.0f);
      oled.drawLine(64, 46, px, py, SSD1306_WHITE);
      oled.drawLine(64, 62, px, py + 14, SSD1306_WHITE);
      oled.drawLine(px, py, px, py + 14, SSD1306_WHITE);
    }
  }

  void drawWorkoutProps(Adafruit_SSD1306& oled, uint32_t nowMs) {
    int16_t dy = (int16_t)roundf(sinf(nowMs * 0.0075f) * 6.0f);
    int16_t y = 48 - dy;
    oled.fillRect(4, y - 4, 4, 11, SSD1306_WHITE); oled.fillRect(8, y, 8, 3, SSD1306_WHITE); oled.fillRect(16, y - 4, 4, 11, SSD1306_WHITE);
    oled.fillRect(108, y - 4, 4, 11, SSD1306_WHITE); oled.fillRect(112, y, 8, 3, SSD1306_WHITE); oled.fillRect(120, y - 4, 4, 11, SSD1306_WHITE);
    int16_t sy = 6 + ((nowMs / 160) % 5);
    oled.drawPixel(64, sy, SSD1306_WHITE); oled.fillRect(63, sy + 1, 3, 2, SSD1306_WHITE);
  }

  void drawCoffeeProps(Adafruit_SSD1306& oled, uint32_t nowMs) {
    oled.fillRect(53, 45, 22, 16, SSD1306_BLACK);
    oled.drawRoundRect(54, 46, 18, 15, 2, SSD1306_WHITE);
    oled.drawCircle(73, 53, 4, SSD1306_WHITE);
    oled.fillRect(69, 49, 4, 9, SSD1306_BLACK);
    for (int s = 0; s < 3; s++)
      for (int k = 0; k < 6; k++)
        oled.drawPixel(58 + s * 5 + (int16_t)roundf(sinf(nowMs * 0.006f + k * 0.8f + s) * 1.4f), 44 - k, SSD1306_WHITE);
  }

  void drawMusicNotes(Adafruit_SSD1306& oled, uint32_t nowMs) {
    for (int i = 0; i < 2; i++) {
      float p = fmodf(nowMs * 0.001f + i * 0.5f, 1.0f);
      int16_t nx = (i == 0 ? 58 : 66) + (int16_t)(sinf(p * 6.28f) * 4.0f);
      int16_t ny = 30 - (int16_t)(p * 24.0f);
      oled.fillCircle(nx, ny, 2, SSD1306_WHITE);
      oled.drawFastVLine(nx + 2, ny - 6, 7, SSD1306_WHITE);
      oled.drawLine(nx + 2, ny - 6, nx + 5, ny - 4, SSD1306_WHITE);
    }
  }

  void drawNightProps(Adafruit_SSD1306& oled, uint32_t nowMs) {
    oled.fillCircle(12, 10, 5, SSD1306_WHITE);
    oled.fillCircle(14, 9, 4, SSD1306_BLACK);
    if ((nowMs / 400) % 2 == 0) oled.drawPixel(64, 6, SSD1306_WHITE);
    else                        oled.drawPixel(58, 9, SSD1306_WHITE);
    drawSleepyZzz(oled, nowMs);
  }

  void drawGamerProps(Adafruit_SSD1306& oled, uint32_t nowMs) {
    // Pixel gamepad at bottom center with animated button presses!
    oled.fillRoundRect(42, 44, 44, 18, 6, SSD1306_BLACK);
    oled.drawRoundRect(42, 44, 44, 18, 6, SSD1306_WHITE);
    // D-pad left
    oled.fillRect(48, 51, 7, 3, SSD1306_WHITE);
    oled.fillRect(50, 49, 3, 7, SSD1306_WHITE);
    // Animated A/B buttons right
    bool mash = ((nowMs / 120) % 2 == 0);
    if (mash) oled.fillCircle(74, 54, 2, SSD1306_WHITE); else oled.drawCircle(74, 54, 2, SSD1306_WHITE);
    if (!mash) oled.fillCircle(80, 50, 2, SSD1306_WHITE); else oled.drawCircle(80, 50, 2, SSD1306_WHITE);
  }

  void drawHackerProps(Adafruit_SSD1306& oled, int16_t lcx, int16_t rcx, int16_t cy, uint32_t nowMs) {
    // Nerd glasses frames around eyes + falling binary 0/1 columns on sides!
    oled.drawRoundRect(lcx - 17, cy - 12, 34, 24, 3, SSD1306_WHITE);
    oled.drawRoundRect(rcx - 17, cy - 12, 34, 24, 3, SSD1306_WHITE);
    oled.drawFastHLine(lcx + 17, cy - 2, (rcx - 17) - (lcx + 17), SSD1306_WHITE);
    oled.setTextSize(1); oled.setTextColor(SSD1306_WHITE);
    for (int col = 0; col < 2; col++) {
      int16_t x = (col == 0) ? 2 : 120;
      int16_t y = ((nowMs / 55) + col * 28) % 64;
      oled.setCursor(x, y); oled.print(((nowMs / 150 + col) % 2) ? '1' : '0');
      oled.setCursor(x, (y + 20) % 64); oled.print(((nowMs / 180 + col) % 2) ? '0' : '1');
    }
  }

  void drawChefProps(Adafruit_SSD1306& oled, uint32_t nowMs) {
    // Cute chef toque hat at top center + flipping pancake!
    oled.fillCircle(57, 7, 5, SSD1306_WHITE);
    oled.fillCircle(64, 5, 6, SSD1306_WHITE);
    oled.fillCircle(71, 7, 5, SSD1306_WHITE);
    oled.fillRect(55, 8, 19, 6, SSD1306_WHITE);
    oled.drawFastHLine(55, 11, 19, SSD1306_BLACK);
    // Frying pan + tossing pancake on bottom
    float flip = fmodf(nowMs * 0.0014f, 1.0f);
    int16_t py = 54 - (int16_t)(sinf(flip * 3.14159f) * 14.0f);
    oled.fillRect(50, 56, 22, 4, SSD1306_WHITE);
    oled.drawLine(72, 57, 84, 53, SSD1306_WHITE);
    oled.fillRect(55, py, 12, 2, SSD1306_WHITE);
  }

  void drawPizzaProps(Adafruit_SSD1306& oled, uint32_t nowMs) {
    // Chomp-chomp mouth + pixel pizza slice bobbing up!
    int16_t chomp = (int16_t)(fabsf(sinf(nowMs * 0.011f)) * 4.0f);
    oled.fillCircle(64, 49, 5, SSD1306_WHITE);
    oled.fillRect(58, 43, 13, 5 + (4 - chomp), SSD1306_BLACK);
    // Pizza slice on right
    int16_t py = 46 - chomp;
    oled.drawTriangle(78, py + 12, 86, py, 94, py + 12, SSD1306_WHITE);
    oled.drawFastHLine(79, py + 10, 14, SSD1306_WHITE);
    oled.fillCircle(86, py + 6, 1, SSD1306_WHITE);
  }

  void drawRainyProps(Adafruit_SSD1306& oled, uint32_t nowMs) {
    // Cute tiny umbrella top center + animated diagonal raindrops!
    oled.fillCircle(64, 11, 9, SSD1306_WHITE);
    oled.fillRect(54, 11, 21, 10, SSD1306_BLACK);
    oled.drawFastVLine(64, 11, 10, SSD1306_WHITE);
    oled.drawPixel(63, 21, SSD1306_WHITE);
    for (int i = 0; i < 8; i++) {
      int16_t rx = (i * 17 + (nowMs / 35)) % 128;
      int16_t ry = (i * 11 + (nowMs / 18)) % 64;
      oled.drawLine(rx, ry, rx - 2, ry + 5, SSD1306_WHITE);
    }
  }

  void drawSunnyProps(Adafruit_SSD1306& oled, int16_t lcx, int16_t rcx, int16_t cy, uint32_t nowMs) {
    drawSunglasses(oled, lcx, rcx, cy, nowMs);
    // Spinning mini sun at top center
    int16_t sx = 64, sy = 7;
    oled.fillCircle(sx, sy, 3, SSD1306_WHITE);
    float a0 = nowMs * 0.002f;
    for (int i = 0; i < 6; i++) {
      float a = a0 + i * 1.047f;
      oled.drawLine(sx + (int16_t)(cosf(a)*5), sy + (int16_t)(sinf(a)*5),
                    sx + (int16_t)(cosf(a)*7), sy + (int16_t)(sinf(a)*7), SSD1306_WHITE);
    }
  }

  void drawRocketProps(Adafruit_SSD1306& oled, uint32_t nowMs) {
    // Tiny rocket streaking across the top of the sky + twinkling stars!
    int16_t rx = ((nowMs / 25) % 150) - 12;
    int16_t ry = 7 + (int16_t)(sinf(rx * 0.08f) * 2.0f);
    oled.fillRect(rx, ry, 7, 3, SSD1306_WHITE);
    oled.drawPixel(rx + 7, ry + 1, SSD1306_WHITE);
    oled.drawLine(rx - 4, ry + 1, rx - 1, ry + 1, SSD1306_WHITE); // exhaust flame
    if ((nowMs / 250) % 2 == 0) {
      oled.drawPixel(14, 6, SSD1306_WHITE); oled.drawPixel(115, 55, SSD1306_WHITE);
    } else {
      oled.drawPixel(64, 5, SSD1306_WHITE); oled.drawPixel(10, 56, SSD1306_WHITE);
    }
  }

  void drawHeartbeatProps(Adafruit_SSD1306& oled, uint32_t nowMs) {
    float beat = powf(0.5f + 0.5f * sinf(nowMs * 0.007f), 3.0f);
    int16_t s = (beat > 0.45f) ? 6 : 4;
    int16_t cx = 64, cy = 51;
    oled.fillCircle(cx - s/2, cy - 2, s/2 + 1, SSD1306_WHITE);
    oled.fillCircle(cx + s/2, cy - 2, s/2 + 1, SSD1306_WHITE);
    oled.fillTriangle(cx - s - 1, cy - 1, cx + s + 1, cy - 1, cx, cy + s + 2, SSD1306_WHITE);
    drawFloatingHearts(oled, nowMs);
  }

  void drawMeditateProps(Adafruit_SSD1306& oled, uint32_t nowMs) {
    // Expanding peaceful zen aura rings from center!
    int16_t r1 = 6 + ((nowMs / 60) % 26);
    int16_t r2 = 6 + (((nowMs / 60) + 13) % 26);
    oled.drawCircle(64, 32, r1, SSD1306_WHITE);
    oled.drawCircle(64, 32, r2, SSD1306_WHITE);
  }

  void drawPartyProps(Adafruit_SSD1306& oled, uint32_t nowMs) {
    // Party hat top center + falling animated confetti!
    oled.fillTriangle(64, 0, 56, 12, 72, 12, SSD1306_WHITE);
    oled.drawPixel(64, 0, SSD1306_WHITE);
    oled.drawLine(59, 8, 69, 8, SSD1306_BLACK);
    for (int i = 0; i < 10; i++) {
      int16_t cx = (i * 13 + (int16_t)(sinf(nowMs * 0.004f + i) * 6)) % 128;
      int16_t cy = (i * 9 + (nowMs / 35)) % 64;
      oled.fillRect(cx, cy, 2, 2, SSD1306_WHITE);
    }
  }

  void drawGhostProps(Adafruit_SSD1306& oled, uint32_t nowMs) {
    // Cute floating pixel ghost bobbing in center!
    int16_t gy = 46 + (int16_t)(sinf(nowMs * 0.006f) * 3.0f);
    oled.fillCircle(64, gy, 6, SSD1306_WHITE);
    oled.fillRect(58, gy, 13, 8, SSD1306_WHITE);
    oled.drawPixel(62, gy - 1, SSD1306_BLACK);
    oled.drawPixel(66, gy - 1, SSD1306_BLACK);
    oled.drawPixel(60, gy + 7, SSD1306_BLACK);
    oled.drawPixel(64, gy + 7, SSD1306_BLACK);
    oled.drawPixel(68, gy + 7, SSD1306_BLACK);
  }

  void drawChargingProps(Adafruit_SSD1306& oled, uint32_t nowMs) {
    // Animated filling battery + lightning bolt at bottom center!
    oled.drawRoundRect(46, 46, 32, 14, 2, SSD1306_WHITE);
    oled.fillRect(78, 50, 3, 6, SSD1306_WHITE);
    int16_t bars = ((nowMs / 350) % 5);
    for (int i = 0; i < bars; i++) {
      oled.fillRect(49 + i * 7, 49, 5, 8, SSD1306_WHITE);
    }
  }

  void drawDjPartyProps(Adafruit_SSD1306& oled, int16_t lcx, int16_t rcx, int16_t cy, uint32_t nowMs) {
    drawSunglasses(oled, lcx, rcx, cy, nowMs);
    // Headphone earcups on screen edges + bouncing beat equalizer at bottom!
    oled.fillRoundRect(0, cy - 10, 6, 20, 2, SSD1306_WHITE);
    oled.fillRoundRect(122, cy - 10, 6, 20, 2, SSD1306_WHITE);
    for (int i = 0; i < 14; i++) {
      int16_t h = 2 + (int16_t)(fabsf(sinf(nowMs * 0.009f + i * 0.7f)) * 11.0f);
      oled.fillRect(10 + i * 8, 63 - h, 5, h, SSD1306_WHITE);
    }
  }

  void drawVinylSpinProps(Adafruit_SSD1306& oled, int16_t lcx, int16_t rcx, int16_t cy, uint32_t nowMs) {
    (void)lcx; (void)rcx; (void)cy;
    // Dual spinning DJ vinyl decks at bottom + crossfader slider!
    float a = nowMs * 0.0065f;
    for (int d = 0; d < 2; d++) {
      int16_t vx = (d == 0) ? 26 : 102;
      int16_t vy = 53;
      oled.fillCircle(vx, vy, 10, SSD1306_BLACK);
      oled.drawCircle(vx, vy, 10, SSD1306_WHITE);
      oled.drawCircle(vx, vy, 6,  SSD1306_WHITE);
      oled.fillCircle(vx, vy, 2,  SSD1306_WHITE);
      float ang = (d == 0) ? a : -a * 1.15f;
      oled.drawLine(vx, vy, vx + (int16_t)(cosf(ang) * 9), vy + (int16_t)(sinf(ang) * 9), SSD1306_WHITE);
    }
    // Center mixer crossfader moving smoothly on beat
    oled.drawRoundRect(46, 48, 36, 12, 2, SSD1306_WHITE);
    oled.drawFastHLine(50, 54, 28, SSD1306_WHITE);
    int16_t faderX = 64 + (int16_t)(sinf(nowMs * 0.006f) * 10.0f);
    oled.fillRect(faderX - 2, 50, 5, 8, SSD1306_WHITE);
  }

  void drawEqWaveProps(Adafruit_SSD1306& oled, uint32_t nowMs) {
    // Flowing mirrored DJ audio waveform + pulsing bass spectrum across bottom!
    float t = nowMs * 0.008f;
    for (int16_t x = 4; x < 124; x += 4) {
      float env = sinf((float)(x - 4) * 3.14159f / 120.0f);
      float w = fabsf(sinf(t + x * 0.11f) * cosf(t * 0.55f - x * 0.05f));
      int16_t h = 2 + (int16_t)(env * w * 14.0f);
      oled.fillRect(x, 62 - h, 3, h, SSD1306_WHITE);
    }
  }

  void drawLaserPulseProps(Adafruit_SSD1306& oled, uint32_t nowMs) {
    // Sweeping concert DJ laser beams from dual top emitters + bass floor pulses!
    float t = nowMs * 0.0045f;
    for (int i = 0; i < 3; i++) {
      int16_t txL = 20 + (int16_t)(sinf(t + i * 0.9f) * 38.0f);
      int16_t txR = 108 + (int16_t)(cosf(t * 1.1f + i * 0.8f) * 38.0f);
      oled.drawLine(6, 0, constrain(txL, 2, 125), 63, SSD1306_WHITE);
      oled.drawLine(121, 0, constrain(txR, 2, 125), 63, SSD1306_WHITE);
    }
    int16_t pR = 2 + (int16_t)(fabsf(sinf(t * 2.5f)) * 4.0f);
    oled.drawCircle(64, 56, pR, SSD1306_WHITE);
  }

  void drawCassetteSpinProps(Adafruit_SSD1306& oled, uint32_t nowMs) {
    // Retro pixel cassette deck at bottom with twin spinning tape reels!
    oled.fillRoundRect(34, 44, 60, 19, 3, SSD1306_BLACK);
    oled.drawRoundRect(34, 44, 60, 19, 3, SSD1306_WHITE);
    oled.drawRect(44, 48, 40, 9, SSD1306_WHITE);
    float a = nowMs * 0.007f;
    for (int r = 0; r < 2; r++) {
      int16_t rx = (r == 0) ? 51 : 77;
      int16_t ry = 52;
      oled.drawCircle(rx, ry, 3, SSD1306_WHITE);
      oled.drawLine(rx, ry, rx + (int16_t)(cosf(a) * 3), ry + (int16_t)(sinf(a) * 3), SSD1306_WHITE);
    }
    oled.drawFastHLine(55, 52, 18, SSD1306_WHITE); // moving tape bridge
  }

  void drawRetroScopeProps(Adafruit_SSD1306& oled, uint32_t nowMs) {
    // CRT oscilloscope screen at bottom with live glowing sine/Lissajous trace!
    oled.fillRoundRect(16, 45, 96, 18, 3, SSD1306_BLACK);
    oled.drawRoundRect(16, 45, 96, 18, 3, SSD1306_WHITE);
    float t = nowMs * 0.009f;
    int16_t py = 54;
    for (int16_t x = 19; x < 109; x += 2) {
      float ph = (float)(x - 19) * 0.14f + t;
      int16_t y = 54 + (int16_t)(sinf(ph) * 5.0f * cosf(t * 0.35f + (x - 19) * 0.03f));
      if (x > 19) oled.drawLine(x - 2, py, x, y, SSD1306_WHITE);
      py = y;
    }
  }

  void drawDancingRobotProps(Adafruit_SSD1306& oled, uint32_t nowMs) {
    // Cute mini groove-dancing robot figure at bottom center!
    float t = nowMs * 0.009f;
    int16_t rx = 64 + (int16_t)(sinf(t) * 6.0f);
    int16_t ry = 49 - (int16_t)(fabsf(sinf(t * 2.0f)) * 3.0f);
    oled.fillRoundRect(rx - 6, ry - 4, 13, 9, 2, SSD1306_WHITE);
    oled.drawPixel(rx - 3, ry - 1, SSD1306_BLACK);
    oled.drawPixel(rx + 3, ry - 1, SSD1306_BLACK);
    int16_t arm = (int16_t)(sinf(t * 2.0f) * 4.0f);
    oled.drawLine(rx - 6, ry, rx - 12, ry - 2 + arm, SSD1306_WHITE);
    oled.drawLine(rx + 6, ry, rx + 12, ry - 2 - arm, SSD1306_WHITE);
    oled.drawLine(rx - 3, ry + 5, rx - 5 + (arm > 0 ? 2 : 0), ry + 11, SSD1306_WHITE);
    oled.drawLine(rx + 3, ry + 5, rx + 5 - (arm > 0 ? 2 : 0), ry + 11, SSD1306_WHITE);
  }

  void drawNeonCityProps(Adafruit_SSD1306& oled, uint32_t nowMs) {
    // Scrolling cyberpunk skyline silhouette with twinkling lit windows!
    static const uint8_t BLDG_H[10] PROGMEM = {14, 20, 11, 18, 13, 22, 12, 17, 15, 19};
    int16_t shift = (int16_t)((nowMs / 70) % 14);
    for (int i = 0; i < 10; i++) {
      int16_t bx = i * 14 - shift;
      int16_t bh = pgm_read_byte(&BLDG_H[i]);
      int16_t by = 64 - bh;
      oled.fillRect(bx, by, 12, bh, SSD1306_BLACK);
      oled.drawRect(bx, by, 12, bh, SSD1306_WHITE);
      for (int16_t wy = by + 3; wy < 61; wy += 4) {
        if (((nowMs / 450) + i + wy) % 3 != 0) oled.fillRect(bx + 3, wy, 2, 2, SSD1306_WHITE);
        if (((nowMs / 520) + i * 2 + wy) % 3 != 0) oled.fillRect(bx + 7, wy, 2, 2, SSD1306_WHITE);
      }
    }
  }

  void drawOceanWaveProps(Adafruit_SSD1306& oled, uint32_t nowMs) {
    // Layered rolling ocean sine waves + tiny bobbing sailboat!
    float t = nowMs * 0.0055f;
    for (int16_t x = 0; x < 128; x += 2) {
      int16_t y1 = 53 + (int16_t)(sinf(x * 0.09f + t) * 3.0f);
      int16_t y2 = 58 + (int16_t)(sinf(x * 0.11f - t * 1.3f) * 2.5f);
      oled.drawPixel(x, y1, SSD1306_WHITE);
      oled.drawPixel(x, y1 + 1, SSD1306_WHITE);
      oled.drawPixel(x, y2, SSD1306_WHITE);
    }
    int16_t bx = 56 + (int16_t)(sinf(t * 0.4f) * 14.0f);
    int16_t by = 48 + (int16_t)(sinf(bx * 0.09f + t) * 2.5f);
    oled.fillTriangle(bx, by, bx + 12, by, bx + 6, by + 4, SSD1306_WHITE);
    oled.drawTriangle(bx + 6, by, bx + 6, by - 8, bx + 11, by - 2, SSD1306_WHITE);
  }

  void drawShootingStarsProps(Adafruit_SSD1306& oled, uint32_t nowMs) {
    // Diagonal streaking shooting stars + twinkling stardust!
    for (int i = 0; i < 3; i++) {
      int16_t p = (int16_t)(((nowMs / 16) + i * 47) % 150) - 10;
      int16_t sx = p;
      int16_t sy = 4 + (i * 22) + (p / 6);
      if (sy < 62) {
        oled.drawLine(sx, sy, sx - 10, sy - 4, SSD1306_WHITE);
        oled.fillCircle(sx, sy, 1, SSD1306_WHITE);
      }
    }
    if ((nowMs / 240) % 2 == 0) {
      oled.drawPixel(14, 54, SSD1306_WHITE); oled.drawPixel(112, 52, SSD1306_WHITE);
    } else {
      oled.drawPixel(34, 58, SSD1306_WHITE); oled.drawPixel(92, 56, SSD1306_WHITE);
    }
  }

  void drawRetroGameProps(Adafruit_SSD1306& oled, uint32_t nowMs) {
    // Classic pixel arcade chomper chasing glowing dots across the bottom lane!
    int16_t px = (int16_t)((nowMs / 24) % 136) - 8;
    int16_t py = 54;
    for (int16_t dx = 8; dx < 124; dx += 12) {
      if (dx > px + 5) oled.fillCircle(dx, py, 1, SSD1306_WHITE);
    }
    oled.fillCircle(px, py, 5, SSD1306_WHITE);
    if ((nowMs / 130) % 2 == 0) {
      oled.fillTriangle(px, py, px + 6, py - 4, px + 6, py + 4, SSD1306_BLACK);
    }
  }

  void drawMouth(Adafruit_SSD1306& oled, int16_t mx, int16_t my, uint32_t nowMs) {
    if (cur_.mouthOpen > 0.65f) {
      int16_t r = (int16_t)roundf(cur_.mouthWidth);
      oled.drawCircle(mx, my + 4, r, SSD1306_WHITE);
      oled.drawCircle(mx, my + 4, r - 1, SSD1306_WHITE);
      return;
    }
    if (emotion_ == EMO_DIZZY || emotion_ == EMO_SHY) {
      float t = nowMs * 0.010f;
      int16_t hw = (emotion_ == EMO_SHY) ? 5 : 8;
      for (int16_t dx = -hw; dx <= hw; dx++) {
        int16_t y = my + 3 + (int16_t)roundf(sinf(dx * 0.75f + t) * 1.8f);
        oled.drawPixel(mx + dx, y, SSD1306_WHITE);
        oled.drawPixel(mx + dx, y + 1, SSD1306_WHITE);
      }
      return;
    }
    int16_t hw = (int16_t)roundf(cur_.mouthWidth);
    float curve = cur_.mouthCurve;
    int16_t prevX = 0, prevY = 0;
    bool hasPrev = false;
    for (int16_t dx = -hw; dx <= hw; dx++) {
      float nx = (hw > 0) ? ((float)dx / (float)hw) : 0.0f;
      float cup = sqrtf(fmaxf(0.0f, 1.0f - nx * nx));
      int16_t yOff = (curve >= 0.0f)
        ? (int16_t)roundf(cup * 6.0f * curve)
        : (int16_t)roundf(4.0f + cup * 5.0f * curve);
      int16_t x = mx + dx, y = my + yOff;
      if (hasPrev) {
        oled.drawLine(prevX, prevY, x, y, SSD1306_WHITE);
        oled.drawLine(prevX, prevY + 1, x, y + 1, SSD1306_WHITE);
      } else {
        oled.drawPixel(x, y, SSD1306_WHITE);
        oled.drawPixel(x, y + 1, SSD1306_WHITE);
      }
      prevX = x; prevY = y; hasPrev = true;
    }
    if (cur_.mouthOpen > 0.15f && curve > 0.8f) {
      oled.drawFastHLine(mx - hw + 2, my + 2, (hw - 2) * 2, SSD1306_WHITE);
    }
  }

  Emotion       emotion_ = EMO_NORMAL;
  ActivityScene scene_   = SCENE_NONE;
  EyeTargets    cur_     = {};
  EyeTargets    target_  = {};
  uint32_t      emotionStartMs_ = 0;
  uint32_t      sceneStartMs_   = 0;

  float    gazeOffsetX_ = 0.0f, gazeOffsetY_ = 0.0f;
  uint32_t nextGazeMs_  = 0;
  uint8_t  blinkPhase_  = 0;
  float    blinkAmt_    = 0.0f;
  bool     doubleBlinkPending_ = false;
  uint32_t nextBlinkMs_ = 0, blinkHoldUntilMs_ = 0;
  float    shakeOffsetX_ = 0.0f;
};
