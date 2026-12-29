#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>
#include "CustomizationTypes.h"
#include "../animals/AnimalSprites.h"
#include "../animals/AnimalScenes.h"
#include "../personality/PersonalityTypes.h"

// ============================================================================
// customization/SecretEvents.h
// DeskBuddy v1.0 Phase 4 — Rare Local Secret Surprise Event Engine.
//
// Guarantees:
//   - 100% local (zero internet/cloud, zero unreliable system-clock dependence).
//   - Uses deterministic Xorshift32 PRNG seeded from monotonic uptime + MAC.
//   - Strictly guarded: ONLY triggers on Home Pet Mode when idle (never interrupts
//     active games, Lyrics DJ, Pomodoro, menus, or critical battery state).
//   - Cooldown-enforced (never repetitive, never two events simultaneously).
//   - Dismissible on tap/button or completes naturally after 5.5–7.5 s.
// ============================================================================

namespace CustomMod {

class SecretEventEngine {
public:
  using TriggerCb = void (*)(SecretEventId id);

  void begin(uint32_t seed) {
    rngState_       = (seed != 0) ? seed : 0x5A17D35BUL;
    active_         = SECRET_NONE;
    activeStartMs_  = 0;
    activeDurMs_    = 0;
    cooldownUntilMs_= millis() + 35000UL; // Grace period after boot
  }

  void setTriggerCallback(TriggerCb cb) { onTrigger_ = cb; }

  bool isActive() const { return active_ != SECRET_NONE; }
  SecretEventId activeEvent() const { return active_; }
  uint32_t cooldownRemainingMs(uint32_t nowMs) const {
    return (nowMs < cooldownUntilMs_) ? (cooldownUntilMs_ - nowMs) : 0;
  }

  void dismiss(uint32_t nowMs) {
    if (active_ == SECRET_NONE) return;
    Serial.printf("[SECRET] Dismissed '%s'\n", secretEventName(active_));
    active_ = SECRET_NONE;
    if (cooldownUntilMs_ < nowMs + 25000UL) cooldownUntilMs_ = nowMs + 25000UL;
  }

  // Non-blocking periodic evaluation (call ONLY when safeOnHome == true!)
  void update(uint32_t nowMs, bool safeOnHome, bool enabled, bool animalsEnabled,
              AnimFreq freq, PersonalityMod::PersonalityType pers) {
    // End active event naturally or immediately if user left Home
    if (active_ != SECRET_NONE) {
      if (!safeOnHome || (uint32_t)(nowMs - activeStartMs_) >= activeDurMs_) {
        active_ = SECRET_NONE;
      }
      return;
    }

    if (!safeOnHome || !enabled) return;
    if (nowMs < cooldownUntilMs_) return;

    // Evaluate roll once every 3 seconds when cooldown has elapsed
    if ((uint32_t)(nowMs - lastRollMs_) < 3000UL) return;
    lastRollMs_ = nowMs;

    // Personality & Frequency shape rarity (uncommon, yet genuinely discoverable!)
    uint8_t chancePct = (freq == FREQ_HIGH) ? 26 : ((freq == FREQ_LOW) ? 7 : 14);
    if (pers == PersonalityMod::PERS_PLAYFUL)     chancePct += 7;
    else if (pers == PersonalityMod::PERS_FOCUSED)chancePct = (chancePct > 5) ? (chancePct / 2) : 3;
    else if (pers == PersonalityMod::PERS_SLEEPY) chancePct = (chancePct > 4) ? (chancePct - 3) : 4;

    if ((nextRand() % 100U) < chancePct) {
      SecretEventId pick = chooseEvent(animalsEnabled, pers);
      startEvent(pick, nowMs, freq, pers);
    }
  }

  // Explicit test trigger (respects cooldown unless forceBypassCooldown == true!)
  bool triggerSpecific(SecretEventId id, uint32_t nowMs, bool safeOnHome,
                       AnimFreq freq, PersonalityMod::PersonalityType pers,
                       bool forceBypassCooldown = false) {
    if (!safeOnHome) {
      Serial.println(F("[SECRET] Blocked: not safe (active app/menu/game running)"));
      return false;
    }
    if (active_ != SECRET_NONE) {
      Serial.println(F("[SECRET] Blocked: another secret event is already active"));
      return false;
    }
    if (!forceBypassCooldown && nowMs < cooldownUntilMs_) {
      Serial.printf("[SECRET] Blocked: cooldown active (%lu ms left)\n",
                    (unsigned long)(cooldownUntilMs_ - nowMs));
      return false;
    }
    if ((uint8_t)id < 1 || (uint8_t)id > SECRET_EVENT_COUNT) {
      id = SECRET_PENGUIN_VISIT;
    }
    startEvent(id, nowMs, freq, pers);
    return true;
  }

  // Zero-heap 60 FPS overlay renderer on Home screen
  void renderOverlay(Adafruit_SSD1306& oled, uint32_t nowMs) const {
    if (active_ == SECRET_NONE) return;
    float elapsed = (float)(nowMs - activeStartMs_) * 0.001f;
    float dur     = (float)activeDurMs_ * 0.001f;
    float p       = (dur > 0.1f) ? constrain(elapsed / dur, 0.0f, 1.0f) : 0.0f;

    switch (active_) {
      case SECRET_PENGUIN_VISIT: {
        // Penguin waddles in from left, pauses to wave at DeskBuddy, then belly-slides off!
        if (p < 0.30f) {
          int16_t x = (int16_t)(-12.0f + (p / 0.30f) * 32.0f);
          bool a = ((nowMs / 180) & 1) == 0;
          AnimalMod::drawSpriteP(oled, x, 48, a ? AnimalMod::SPR_PENGUIN_WALK_A : AnimalMod::SPR_PENGUIN_WALK_B, 12, 14, false);
        } else if (p < 0.72f) {
          int16_t hop = ((nowMs / 240) & 1) ? -2 : 0;
          AnimalMod::drawSpriteP(oled, 20, 48 + hop, AnimalMod::SPR_PENGUIN_WAVE, 12, 14, false);
          oled.setTextSize(1); oled.setTextColor(SSD1306_WHITE);
          oled.setCursor(34, 47); oled.print(F("hi!"));
        } else {
          int16_t x = (int16_t)(20.0f + ((p - 0.72f) / 0.28f) * 116.0f);
          AnimalMod::drawSpriteP(oled, x, 52, AnimalMod::SPR_PENGUIN_SLIDE, 16, 10, false);
        }
        break;
      }

      case SECRET_TINY_SIDEKICK: {
        // Tiny bunny, cat, or duck hops up on the bottom-right corner beside DeskBuddy!
        int16_t bounce = (int16_t)(-fabsf(sinf(elapsed * 5.0f)) * 5.0f);
        int16_t enter  = (p < 0.15f) ? (int16_t)((1.0f - p / 0.15f) * 20.0f) : 0;
        AnimalMod::AnimalShow::drawMiniVisitor(oled, sidekickKind_, 108 + enter, 48 + bounce, true, nowMs);
        break;
      }

      case SECRET_WINTER_FLURRY: {
        // Sparkling snowstorm flurry sweeping smoothly across the Home screen!
        for (uint8_t i = 0; i < 16; i++) {
          int16_t sx = (int16_t)(127 - (((int)(elapsed * (35 + (i % 4) * 12)) + i * 19) % 128));
          int16_t sy = (int16_t)(((int)(elapsed * (22 + (i % 3) * 10)) + i * 13) % 64);
          if ((i % 5) == 0) AnimalMod::drawSpriteP(oled, sx, sy, AnimalMod::SPR_SNOWFLAKE, 5, 5, false);
          else              oled.fillRect(sx, sy, 2, 2, SSD1306_WHITE);
        }
        break;
      }

      case SECRET_FUNNY_HAT: {
        // Playful mini party cone hat + pom-pom bobbing on top of DeskBuddy!
        int16_t bob = (int16_t)roundf(sinf(elapsed * 7.0f) * 1.5f);
        oled.fillTriangle(54, 14 + bob, 74, 14 + bob, 64, 1 + bob, SSD1306_BLACK);
        oled.drawTriangle(54, 14 + bob, 74, 14 + bob, 64, 1 + bob, SSD1306_WHITE);
        oled.drawFastHLine(58, 10 + bob, 12, SSD1306_WHITE);
        oled.fillCircle(64, 1 + bob, 2, SSD1306_WHITE);
        if ((nowMs / 250) & 1) {
          oled.drawPixel(50, 6, SSD1306_WHITE);
          oled.drawPixel(78, 5, SSD1306_WHITE);
        }
        break;
      }

      case SECRET_PENGUIN_SLIP: {
        // Penguin zooms in, slips comically mid-screen with sparkles, recovers & hops off!
        if (p < 0.35f) {
          int16_t x = (int16_t)(-12.0f + (p / 0.35f) * 66.0f);
          bool a = ((nowMs / 130) & 1) == 0;
          AnimalMod::drawSpriteP(oled, x, 48, a ? AnimalMod::SPR_PENGUIN_WALK_A : AnimalMod::SPR_PENGUIN_WALK_B, 12, 14, false);
        } else if (p < 0.72f) {
          int16_t slide = (int16_t)(54.0f + ((p - 0.35f) / 0.37f) * 14.0f);
          AnimalMod::drawSpriteP(oled, slide, 50, AnimalMod::SPR_PENGUIN_SLIP, 14, 12, false);
          if ((nowMs / 150) & 1) {
            oled.drawPixel(slide + 2, 46, SSD1306_WHITE);
            oled.drawPixel(slide + 9, 45, SSD1306_WHITE);
          }
        } else {
          int16_t x = (int16_t)(68.0f + ((p - 0.72f) / 0.28f) * 68.0f);
          AnimalMod::drawSpriteP(oled, x, 48, AnimalMod::SPR_PENGUIN_WAVE, 12, 14, false);
        }
        break;
      }

      case SECRET_ANIMAL_PARADE: {
        // Rare 3-animal parade (Penguin + Bunny + Duck marching across the bottom!)
        int16_t leadX = (int16_t)(-12.0f + p * 176.0f);
        if (leadX > -14 && leadX < 130)      AnimalMod::AnimalShow::drawMiniVisitor(oled, 0, leadX,      49, false, nowMs);
        if (leadX - 20 > -14 && leadX < 150) AnimalMod::AnimalShow::drawMiniVisitor(oled, 3, leadX - 20, 49, false, nowMs);
        if (leadX - 40 > -14 && leadX < 170) AnimalMod::AnimalShow::drawMiniVisitor(oled, 4, leadX - 40, 51, false, nowMs);
        break;
      }

      default: break;
    }
  }

private:
  uint32_t nextRand() {
    uint32_t x = rngState_;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rngState_ = x;
    return x;
  }

  SecretEventId chooseEvent(bool animalsEnabled, PersonalityMod::PersonalityType pers) {
    if (!animalsEnabled) {
      return ((nextRand() & 1U) == 0) ? SECRET_WINTER_FLURRY : SECRET_FUNNY_HAT;
    }
    // Personality subtly weights surprise flavor
    if (pers == PersonalityMod::PERS_SLEEPY && (nextRand() % 3U) == 0) {
      return SECRET_WINTER_FLURRY;
    }
    if (pers == PersonalityMod::PERS_PLAYFUL && (nextRand() % 3U) == 0) {
      return ((nextRand() & 1U) == 0) ? SECRET_PENGUIN_SLIP : SECRET_ANIMAL_PARADE;
    }
    return (SecretEventId)(1U + (nextRand() % SECRET_EVENT_COUNT));
  }

  void startEvent(SecretEventId id, uint32_t nowMs, AnimFreq freq,
                  PersonalityMod::PersonalityType pers) {
    active_        = id;
    activeStartMs_ = nowMs;
    activeDurMs_   = (id == SECRET_ANIMAL_PARADE || id == SECRET_PENGUIN_SLIP) ? 7000UL : 5800UL;
    sidekickKind_  = (uint8_t)(1U + (nextRand() % 5U));

    // Cooldown scaled by Frequency + Personality (45s..150s)
    uint32_t baseCd = (freq == FREQ_HIGH) ? 45000UL : ((freq == FREQ_LOW) ? 120000UL : 75000UL);
    if (pers == PersonalityMod::PERS_FOCUSED) baseCd += 45000UL;
    else if (pers == PersonalityMod::PERS_PLAYFUL && baseCd > 15000UL) baseCd -= 12000UL;
    cooldownUntilMs_ = nowMs + activeDurMs_ + baseCd;

    Serial.printf("[SECRET] Triggered '%s' (dur=%lu ms, nextCd=%lu s)\n",
                  secretEventName(id), (unsigned long)activeDurMs_, (unsigned long)(baseCd / 1000UL));
    if (onTrigger_) onTrigger_(id);
  }

  TriggerCb     onTrigger_       = nullptr;
  uint32_t      rngState_        = 0x5A17D35BUL;
  SecretEventId active_          = SECRET_NONE;
  uint32_t      activeStartMs_   = 0;
  uint32_t      activeDurMs_     = 0;
  uint32_t      cooldownUntilMs_ = 0;
  uint32_t      lastRollMs_      = 0;
  uint8_t       sidekickKind_    = 1;
};

} // namespace CustomMod
