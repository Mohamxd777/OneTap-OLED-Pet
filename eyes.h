#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>
#include "config.h"

// ============================================================================
// Pixel-Accurate Animated Eye, Emotion & Activity Scene Engine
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
  EMO_COUNT
};

enum ActivityScene : uint8_t {
  SCENE_NONE = 0,
  SCENE_READING,
  SCENE_WORKOUT,
  SCENE_COFFEE,
  SCENE_MUSIC,
  SCENE_NIGHT_SLEEP,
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
    default:             return "Unknown";
  }
}

inline const char* sceneName(ActivityScene s) {
  switch (s) {
    case SCENE_NONE:        return "Emotions";
    case SCENE_READING:     return "Reading Book";
    case SCENE_WORKOUT:     return "Workout";
    case SCENE_COFFEE:      return "Coffee Break";
    case SCENE_MUSIC:       return "Music Vibe";
    case SCENE_NIGHT_SLEEP: return "Night Sleep";
    default:                return "Scene";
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
    if (s == SCENE_NIGHT_SLEEP) {
      setEmotion(EMO_SLEEPY);
    } else if (s == SCENE_MUSIC || s == SCENE_COFFEE) {
      setEmotion(EMO_HAPPY);
    } else {
      setEmotion(EMO_NORMAL);
    }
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

    updateGaze(nowMs, elapsed);

    if (emotion_ != EMO_SURPRISED && emotion_ != EMO_LOVE) {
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
        blinkAmt_ = 1.0f;
        blinkPhase_ = 2;
        blinkHoldUntilMs_ = nowMs + ((emotion_ == EMO_SLEEPY) ? 140 : 45);
      }
    } else if (blinkPhase_ == 2) {
      if (nowMs >= blinkHoldUntilMs_) blinkPhase_ = 3;
    } else if (blinkPhase_ == 3) {
      float openSpeed = (emotion_ == EMO_SLEEPY) ? 4.5f : 11.5f;
      blinkAmt_ -= openSpeed * dtSec;
      if (blinkAmt_ <= 0.0f) {
        blinkAmt_ = 0.0f;
        blinkPhase_ = 0;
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

    // Activity scene motion overrides!
    if (scene_ == SCENE_READING) {
      float scan = fmodf(nowMs * 0.0012f, 2.0f);
      goal.outerR = 14.5f;
      goal.pupilR = 9.5f;
      goal.lookX  = (scan < 1.6f) ? (-4.0f + scan * 5.0f) : 4.0f - (scan - 1.6f) * 20.0f;
      goal.lookY  = 3.5f;
      goal.bounceY = -5.5f;
      goal.mouthCurve = 0.55f;
      goal.mouthWidth = 5.5f;
    } else if (scene_ == SCENE_WORKOUT) {
      float rep = sinf(nowMs * 0.0075f);
      goal.outerR = 15.0f;
      goal.pupilR = 9.5f;
      goal.lookX  = 0.0f;
      goal.lookY  = -1.5f;
      goal.topLid = (rep > 0.3f) ? 0.34f : 0.12f;
      goal.browAngle = 0.55f;
      goal.bounceY = -4.0f - rep * 2.5f;
      goal.mouthCurve = (rep > 0.3f) ? -0.35f : 0.6f;
    } else if (scene_ == SCENE_COFFEE) {
      goal.outerR = 15.5f;
      goal.pupilR = 10.0f;
      goal.lookX  = -2.5f;
      goal.lookY  = 1.5f;
      goal.botLid = 0.25f;
      goal.bounceY = -4.5f + sinf(nowMs * 0.003f) * 1.0f;
      goal.mouthCurve = 1.0f;
    } else if (scene_ == SCENE_MUSIC) {
      float beat = fabsf(sinf(nowMs * 0.0085f));
      goal.outerR = 16.0f;
      goal.pupilR = 10.5f;
      goal.lookX  = sinf(nowMs * 0.0042f) * 4.5f;
      goal.lookY  = -2.0f;
      goal.botLid = 0.22f;
      goal.bounceY = -3.0f - beat * 3.5f;
      shakeX = sinf(nowMs * 0.0042f) * 2.8f;
      goal.mouthCurve = 1.1f;
      goal.mouthWidth = 8.5f;
    } else if (scene_ == SCENE_NIGHT_SLEEP) {
      goal.topLid = 0.85f;
      goal.bounceY = 2.0f + sinf(nowMs * 0.0015f) * 2.0f;
      goal.mouthCurve = 0.15f;
      goal.mouthWidth = 4.0f;
    } else {
      // Standard emotion micro-motion
      if (emotion_ == EMO_HAPPY) {
        breathY = -fabsf(sinf(elapsed * 5.8f)) * 2.4f;
      } else if (emotion_ == EMO_LOVE) {
        breathY = sinf(elapsed * 4.2f) * 1.8f;
        shakeX  = sinf(elapsed * 3.1f) * 1.4f;
      } else if (emotion_ == EMO_ANNOYED) {
        if (elapsed < 0.45f) shakeX = sinf(elapsed * 48.0f) * 1.6f * (1.0f - elapsed / 0.45f);
      } else if (emotion_ == EMO_ANGRY) {
        shakeX = sinf(nowMs * 0.055f) * 1.3f;
        shakeY = cosf(nowMs * 0.072f) * 0.8f;
      } else if (emotion_ == EMO_SAD) {
        breathY = sinf(elapsed * 1.8f) * 1.1f;
      } else if (emotion_ == EMO_SURPRISED) {
        if (elapsed < 0.30f) shakeY = -sinf(elapsed / 0.30f * 3.14159f) * 3.5f;
      } else if (emotion_ == EMO_SLEEPY) {
        breathY = sinf(elapsed * 1.4f) * 1.8f;
      } else if (emotion_ == EMO_DIZZY) {
        goal.lookX = cosf(elapsed * 5.5f) * 5.2f;
        goal.lookY = sinf(elapsed * 5.5f) * 4.5f;
      }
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

  // Draw eyes into buffer (caller may draw overlays before oled.display(), or pass flush=true)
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
    } else {
      float effTopLid = cur_.topLid + (1.0f - cur_.topLid) * blinkAmt_;
      float effBotLid = cur_.botLid + (1.0f - cur_.botLid) * (blinkAmt_ * 0.25f);

      drawSingleEye(oled, leftCx,  eyeCy, false, effTopLid, effBotLid, nowMs);
      drawSingleEye(oled, rightCx, eyeCy, true,  effTopLid, effBotLid, nowMs);

      if (scene_ == SCENE_NONE) {
        if (emotion_ == EMO_HAPPY)       drawBlushCheeks(oled, leftCx, rightCx, eyeCy);
        else if (emotion_ == EMO_SLEEPY) drawSleepyZzz(oled, nowMs);
        else if (emotion_ == EMO_ANGRY)  drawAngerVein(oled, nowMs);
      }
    }

    // Draw mouth (unless hidden by book in Reading scene)
    if (scene_ != SCENE_READING && scene_ != SCENE_COFFEE) {
      drawMouth(oled, (int16_t)roundf(64.0f + shakeOffsetX_),
                (int16_t)roundf(45.0f + cur_.bounceY * 0.65f), nowMs);
    }

    // Draw cute scene props
    if (scene_ == SCENE_READING)          drawReadingBook(oled, nowMs);
    else if (scene_ == SCENE_WORKOUT)     drawWorkoutProps(oled, nowMs);
    else if (scene_ == SCENE_COFFEE)      drawCoffeeProps(oled, nowMs);
    else if (scene_ == SCENE_MUSIC)       drawMusicNotes(oled, nowMs);
    else if (scene_ == SCENE_NIGHT_SLEEP) drawNightProps(oled, nowMs);

    // Hold-touch-for-menu smooth top progress bar
    if (menuHoldProgress > 0.02f) {
      int16_t barW = (int16_t)roundf(menuHoldProgress * 84.0f);
      oled.fillRect(20, 0, 88, 9, SSD1306_BLACK);
      oled.drawRect(21, 1, 86, 7, SSD1306_WHITE);
      if (barW > 0) oled.fillRect(22, 2, barW, 5, SSD1306_WHITE);
    }

    if (flush) oled.display();
  }

  // Cute compact mini-eyes for Desk Clock / Pomodoro headers!
  static void drawMiniEyes(Adafruit_SSD1306& oled, int16_t cx, int16_t cy, uint32_t nowMs, bool happy = false) {
    bool blink = ((nowMs % 4200) < 130);
    int16_t lx = cx - 11;
    int16_t rx = cx + 11;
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
      default:             return {18.0f, 12.0f, -4.5f, -3.5f, 0.00f, 0.00f,  0.00f,  0.0f,  1.00f, 7.0f, 0.0f};
    }
  }

  void updateGaze(uint32_t nowMs, float elapsed) {
    (void)elapsed;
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
      } else if (emotion_ == EMO_ANNOYED) {
        gazeOffsetX_ = (random(0, 2) == 0) ? 0.0f : 9.0f;
        gazeOffsetY_ = -0.5f;
        nextGazeMs_ = nowMs + random(1100, 2200);
      } else if (emotion_ == EMO_HAPPY) {
        gazeOffsetX_ = random(-2, 7) * 0.8f;
        gazeOffsetY_ = -0.5f;
        nextGazeMs_ = nowMs + random(900, 1800);
      } else {
        gazeOffsetX_ = 0.0f;
        gazeOffsetY_ = 0.0f;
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
      if (emotion_ == EMO_HAPPY || emotion_ == EMO_NORMAL) {
        for (int16_t dx = -R + 3; dx <= R - 3; dx++) {
          float nx = (float)dx / (float)(R - 3);
          int16_t dy = (int16_t)roundf((1.0f - nx * nx) * 2.5f);
          oled.drawPixel(cx + dx, lineY + dy, SSD1306_WHITE);
          oled.drawPixel(cx + dx, lineY + dy + 1, SSD1306_WHITE);
        }
      } else {
        oled.fillRect(cx - R + 2, lineY, (R - 2) * 2, 2, SSD1306_WHITE);
      }
      return;
    }

    oled.fillCircle(cx, cy, R, SSD1306_WHITE);

    float lx = cur_.lookX;
    float ly = cur_.lookY;
    float maxOff = (float)(R - Rp + 1.5f);
    float dist = sqrtf(lx * lx + ly * ly);
    if (dist > maxOff && dist > 0.001f) {
      lx = lx * (maxOff / dist);
      ly = ly * (maxOff / dist);
    }
    int16_t px = cx + (int16_t)roundf(lx);
    int16_t py = cy + (int16_t)roundf(ly);
    oled.fillCircle(px, py, Rp, SSD1306_BLACK);
    oled.drawCircle(cx, cy, R, SSD1306_WHITE);

    int16_t gx = (Rp <= 8) ? (px - 2) : (px - 3);
    int16_t gy = (Rp <= 8) ? (py - 2) : (py - 3);
    drawGlintDot(oled, gx, gy);

    if (emotion_ == EMO_SAD) {
      oled.fillRect(px + 3, py + 4, 2, 2, SSD1306_WHITE);
    } else if (emotion_ == EMO_HAPPY && ((nowMs / 250) % 2 == 0)) {
      oled.drawPixel(px + 4, py + 4, SSD1306_WHITE);
    }

    int16_t topY = cy - R - 2;
    int16_t lidDepth = (int16_t)roundf(topLid * (2 * R + 2));
    int16_t baseCutY = (cy - R) + lidDepth;

    if (topLid > 0.01f || fabsf(cur_.browAngle) > 0.03f) {
      float slopePx = cur_.browAngle * 11.0f;
      int16_t leftCutY, rightCutY;
      if (!isRight) {
        leftCutY  = baseCutY - (int16_t)roundf(slopePx * 0.55f);
        rightCutY = baseCutY + (int16_t)roundf(slopePx * 0.75f);
      } else {
        leftCutY  = baseCutY + (int16_t)roundf(slopePx * 0.75f);
        rightCutY = baseCutY - (int16_t)roundf(slopePx * 0.55f);
      }
      int16_t x0 = cx - R - 2;
      int16_t x1 = cx + R + 2;
      int32_t r2 = (int32_t)R * (int32_t)R;
      for (int16_t x = x0; x <= x1; x++) {
        float t = (float)(x - x0) / (float)(x1 - x0);
        int16_t cutY = (int16_t)roundf(leftCutY + t * (rightCutY - leftCutY));
        if (cutY > topY) oled.drawFastVLine(x, topY, cutY - topY, SSD1306_BLACK);
        if (topLid > 0.20f && blinkAmt_ < 0.5f) {
          int32_t dx = x - cx;
          int32_t dy = cutY - cy;
          if (dx * dx + dy * dy <= r2) {
            oled.drawPixel(x, cutY, SSD1306_WHITE);
            oled.drawPixel(x, cutY + 1, SSD1306_WHITE);
          }
        }
      }
    }

    if (botLid > 0.02f) {
      if (emotion_ == EMO_HAPPY || scene_ == SCENE_COFFEE || scene_ == SCENE_MUSIC) {
        int16_t cheekCy = cy + R + 16 - (int16_t)roundf(botLid * 26.0f);
        oled.fillCircle(cx, cheekCy, R + 4, SSD1306_BLACK);
      } else {
        int16_t botCutH = (int16_t)roundf(botLid * (2 * R));
        int16_t botCutY = (cy + R + 1) - botCutH;
        oled.fillRect(cx - R - 2, botCutY, 2 * R + 5, botCutH + 3, SSD1306_BLACK);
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

  void drawBlushCheeks(Adafruit_SSD1306& oled, int16_t leftCx, int16_t rightCx, int16_t eyeCy) {
    int16_t by = eyeCy + 19;
    for (int i = 0; i < 3; i++) {
      int16_t x1 = leftCx - 16 + i * 4;
      oled.drawLine(x1, by + 2, x1 + 2, by, SSD1306_WHITE);
      int16_t x2 = rightCx + 6 + i * 4;
      oled.drawLine(x2, by + 2, x2 + 2, by, SSD1306_WHITE);
    }
  }

  void drawTinyHeart(Adafruit_SSD1306& oled, int16_t x, int16_t y) {
    oled.drawPixel(x + 1, y, SSD1306_WHITE);
    oled.drawPixel(x + 3, y, SSD1306_WHITE);
    oled.fillRect (x,     y + 1, 5, 2, SSD1306_WHITE);
    oled.fillRect (x + 1, y + 3, 3, 1, SSD1306_WHITE);
    oled.drawPixel(x + 2, y + 4, SSD1306_WHITE);
  }

  void drawFloatingHearts(Adafruit_SSD1306& oled, uint32_t nowMs) {
    float p1 = fmodf(nowMs * 0.0012f, 1.0f);
    float p2 = fmodf(nowMs * 0.0012f + 0.5f, 1.0f);
    drawTinyHeart(oled, 61 + (int16_t)(sinf(p1 * 6.28f) * 3.0f), 14 - (int16_t)(p1 * 12.0f));
    drawTinyHeart(oled, 61 + (int16_t)(cosf(p2 * 6.28f) * 4.0f), 26 - (int16_t)(p2 * 14.0f));
  }

  void drawSleepyZzz(Adafruit_SSD1306& oled, uint32_t nowMs) {
    float p1 = fmodf(nowMs * 0.0007f, 1.0f);
    float p2 = fmodf(nowMs * 0.0007f + 0.5f, 1.0f);
    oled.setTextSize(1);
    oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(114 + (int16_t)(sinf(p1 * 6.28f) * 2.0f), 14 - (int16_t)(p1 * 10.0f));
    oled.print('z');
    oled.setCursor(59 + (int16_t)(cosf(p2 * 6.28f) * 2.0f), 16 - (int16_t)(p2 * 12.0f));
    oled.print('Z');
  }

  void drawAngerVein(Adafruit_SSD1306& oled, uint32_t nowMs) {
    int16_t ox = 64;
    int16_t oy = 8 + (((nowMs / 180) % 2) ? 1 : 0);
    oled.drawLine(ox - 5, oy - 2, ox - 2, oy - 2, SSD1306_WHITE);
    oled.drawLine(ox - 2, oy - 2, ox - 2, oy - 5, SSD1306_WHITE);
    oled.drawLine(ox + 2, oy - 5, ox + 2, oy - 2, SSD1306_WHITE);
    oled.drawLine(ox + 2, oy - 2, ox + 5, oy - 2, SSD1306_WHITE);
    oled.drawLine(ox - 5, oy + 2, ox - 2, oy + 2, SSD1306_WHITE);
    oled.drawLine(ox - 2, oy + 2, ox - 2, oy + 5, SSD1306_WHITE);
    oled.drawLine(ox + 2, oy + 5, ox + 2, oy + 2, SSD1306_WHITE);
    oled.drawLine(ox + 2, oy + 2, ox + 5, oy + 2, SSD1306_WHITE);
  }

  // --- Cute Activity Scene Props ---
  void drawReadingBook(Adafruit_SSD1306& oled, uint32_t nowMs) {
    // Open pixel book at bottom center with turning page!
    oled.fillRect(36, 42, 56, 20, SSD1306_BLACK);
    oled.drawLine(64, 46, 38, 42, SSD1306_WHITE);
    oled.drawLine(64, 46, 90, 42, SSD1306_WHITE);
    oled.drawLine(38, 42, 38, 59, SSD1306_WHITE);
    oled.drawLine(90, 42, 90, 59, SSD1306_WHITE);
    oled.drawLine(64, 46, 64, 62, SSD1306_WHITE);
    oled.drawLine(38, 59, 64, 62, SSD1306_WHITE);
    oled.drawLine(90, 59, 64, 62, SSD1306_WHITE);
    // Text lines on pages
    for (int i = 0; i < 3; i++) {
      oled.drawLine(43, 47 + i * 4, 59, 49 + i * 4, SSD1306_WHITE);
      oled.drawLine(69, 49 + i * 4, 85, 47 + i * 4, SSD1306_WHITE);
    }
    // Animated flipping page every ~1.6s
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
    // Pumping dumbbells on left & right + sweat drop!
    int16_t dy = (int16_t)roundf(sinf(nowMs * 0.0075f) * 6.0f);
    // Left dumbbell
    int16_t ly = 48 - dy;
    oled.fillRect(4,  ly - 4, 4, 11, SSD1306_WHITE);
    oled.fillRect(8,  ly,     8, 3,  SSD1306_WHITE);
    oled.fillRect(16, ly - 4, 4, 11, SSD1306_WHITE);
    // Right dumbbell
    int16_t ry = 48 - dy;
    oled.fillRect(108, ry - 4, 4, 11, SSD1306_WHITE);
    oled.fillRect(112, ry,     8, 3,  SSD1306_WHITE);
    oled.fillRect(120, ry - 4, 4, 11, SSD1306_WHITE);
    // Sweat drop at temple
    int16_t sy = 6 + ((nowMs / 160) % 5);
    oled.drawPixel(64, sy, SSD1306_WHITE);
    oled.fillRect(63, sy + 1, 3, 2, SSD1306_WHITE);
  }

  void drawCoffeeProps(Adafruit_SSD1306& oled, uint32_t nowMs) {
    // Steaming coffee mug at bottom center
    oled.fillRect(53, 45, 22, 16, SSD1306_BLACK);
    oled.drawRoundRect(54, 46, 18, 15, 2, SSD1306_WHITE);
    oled.drawCircle(73, 53, 4, SSD1306_WHITE);
    oled.fillRect(69, 49, 4, 9, SSD1306_BLACK);
    // Rising wavy steam
    for (int s = 0; s < 3; s++) {
      int16_t sx = 58 + s * 5;
      for (int k = 0; k < 6; k++) {
        int16_t wx = sx + (int16_t)roundf(sinf(nowMs * 0.006f + k * 0.8f + s) * 1.4f);
        oled.drawPixel(wx, 44 - k, SSD1306_WHITE);
      }
    }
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
    // Crescent moon + twinkling stars + Zzz
    oled.fillCircle(12, 10, 5, SSD1306_WHITE);
    oled.fillCircle(14, 9, 4, SSD1306_BLACK);
    if ((nowMs / 400) % 2 == 0) oled.drawPixel(64, 6, SSD1306_WHITE);
    else                        oled.drawPixel(58, 9, SSD1306_WHITE);
    drawSleepyZzz(oled, nowMs);
  }

  void drawMouth(Adafruit_SSD1306& oled, int16_t mx, int16_t my, uint32_t nowMs) {
    if (cur_.mouthOpen > 0.65f) {
      int16_t r = (int16_t)roundf(cur_.mouthWidth);
      oled.drawCircle(mx, my + 4, r, SSD1306_WHITE);
      oled.drawCircle(mx, my + 4, r - 1, SSD1306_WHITE);
      return;
    }
    if (emotion_ == EMO_DIZZY) {
      float t = nowMs * 0.012f;
      for (int16_t dx = -8; dx <= 8; dx++) {
        int16_t y = my + 3 + (int16_t)roundf(sinf(dx * 0.65f + t) * 2.2f);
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
      int16_t x = mx + dx;
      int16_t y = my + yOff;
      if (hasPrev) {
        oled.drawLine(prevX, prevY, x, y, SSD1306_WHITE);
        oled.drawLine(prevX, prevY + 1, x, y + 1, SSD1306_WHITE);
      } else {
        oled.drawPixel(x, y, SSD1306_WHITE);
        oled.drawPixel(x, y + 1, SSD1306_WHITE);
      }
      prevX = x;
      prevY = y;
      hasPrev = true;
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

  float    gazeOffsetX_ = 0.0f;
  float    gazeOffsetY_ = 0.0f;
  uint32_t nextGazeMs_  = 0;

  uint8_t  blinkPhase_         = 0;
  float    blinkAmt_           = 0.0f;
  bool     doubleBlinkPending_ = false;
  uint32_t nextBlinkMs_        = 0;
  uint32_t blinkHoldUntilMs_   = 0;
  float    shakeOffsetX_       = 0.0f;
};
