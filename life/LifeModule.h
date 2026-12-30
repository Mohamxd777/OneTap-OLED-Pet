#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>
#include <stdarg.h>
#include <string.h>
#include "LifeTypes.h"
#include "../eyes.h"
#include "../sound.h"
#include "../evolution/EvolutionModule.h"
#include "../personality/PersonalityModule.h"
#include "../progression/ProgressionModule.h"
#include "../world/WorldModule.h"
#include "../arcade/ArcadeModule.h"
#include "../boss/BossModule.h"
#include "../legacy/LegacyModule.h"
#include "../ghost/GhostModule.h"

// ============================================================================
// life/LifeModule.h
// DeskBuddy Phase 9 — Non-Intrusive Autonomous Life Engine.
//
// Guarantees:
//   - Zero heap allocations inside update() / renderOverlay() (60 FPS safe!).
//   - Rollover-safe uint32_t timestamps; zero blocking delay().
//   - Physical input ALWAYS has immediate priority (onUserInterrupt cancels
//     any active autonomous overlay cleanly on the very first touch/press).
//   - Never opens menus, never starts games, never interrupts active screens,
//     never spams buzzer, and throttles cleanly under low battery.
//   - Minimal isolated NVS ("life_cfg") writes ONLY when user changes prefs.
// ============================================================================

namespace LifeMod {

class LifeModule {
public:
  static constexpr const char* NVS_NAMESPACE   = "life_cfg";
  static constexpr uint32_t    MIN_IDLE_MS     = 8000UL;   // Wait >=8s after physical input
  static constexpr uint32_t    ACT_DURATION_MS = 4200UL;   // Concise autonomous act duration
  static constexpr uint32_t    CHIRP_MIN_CD_MS = 60000UL;  // Never overuse buzzer!
  static constexpr uint32_t    BOND_NUDGE_CD   = 600000UL; // Anti-farm 10-min cap

  struct Refs {
    EyeEngine*                         eyes   = nullptr;
    SoundEngine*                       sound  = nullptr;
    EvolutionMod::EvolutionModule*     evo    = nullptr;
    PersonalityMod::PersonalityModule* pers   = nullptr;
    ProgressionMod::ProgressionModule* prog   = nullptr;
    WorldMod::WorldModule*             world  = nullptr;
    ArcadeMod::ArcadeModule*           arcade = nullptr;
    BossMod::BossModule*               boss   = nullptr;
    LegacyMod::LegacyModule*           legacy = nullptr;
    GhostMod::GhostModule*             ghost  = nullptr;
  };

  void begin(const Refs& refs) {
    refs_ = refs;
    Preferences p;
    if (p.begin(NVS_NAMESPACE, true)) {
      mode_       = (LifeMode)min<uint8_t>(p.getUChar("mode", (uint8_t)LIFE_LIVELY), (uint8_t)LIFE_LIVELY);
      quietAudio_ = p.getBool("quiet", false);
      p.end();
    }
    state_       = (mode_ == LIFE_OFF) ? LSTATE_PAUSED : LSTATE_CALM_IDLE;
    nextActMs_   = millis() + 14000UL;
    Serial.printf("[LIFE] Autonomous Life ready (mode=%s quiet=%d)\n",
                  lifeModeName(mode_), quietAudio_ ? 1 : 0);
  }

  // Immediate yield to physical GPIO4/GPIO5 input!
  void onUserInterrupt(uint32_t nowMs) {
    if (active_) {
      active_ = false;
      activeDetail_[0] = '\0';
    }
    lastUserMs_ = nowMs;
    if (mode_ != LIFE_OFF) {
      state_ = LSTATE_COOLDOWN;
      nextActMs_ = nowMs + 14000UL;
    }
  }

  // User preference setters (ONLY place NVS is written — minimal flash wear!)
  bool setModeStrict(int32_t rawMode, uint32_t nowMs) {
    if (!isValidLifeMode(rawMode)) return false;
    LifeMode next = (LifeMode)rawMode;
    if (next == mode_) return true;
    mode_ = next;
    savePrefs();
    if (mode_ == LIFE_OFF) {
      active_ = false;
      state_  = LSTATE_PAUSED;
    } else {
      state_     = LSTATE_CALM_IDLE;
      nextActMs_ = nowMs + 12000UL;
    }
    Serial.printf("[LIFE] Mode -> %s\n", lifeModeName(mode_));
    return true;
  }

  void cycleMode(uint32_t nowMs) {
    uint8_t nxt = ((uint8_t)mode_ + 1U) % (uint8_t)LIFE_MODE_COUNT;
    setModeStrict(nxt, nowMs);
  }

  void setQuietAudio(bool q) {
    if (quietAudio_ == q) return;
    quietAudio_ = q;
    savePrefs();
    Serial.printf("[LIFE] QuietAudio -> %s\n", quietAudio_ ? "ON" : "OFF");
  }

  LifeMode  mode() const         { return mode_; }
  bool      quietAudio() const   { return quietAudio_; }
  LifeState state() const        { return state_; }
  bool      isActiveAct() const  { return active_; }
  AutoEventKind activeKind() const { return activeKind_; }
  const char* activeDetail() const { return activeDetail_; }
  uint16_t  totalActs() const    { return totalActs_; }
  uint16_t  seenMask() const     { return seenMask_; }

  // Non-blocking periodic state machine tick (called in main loop)
  void update(const LifeContext& ctx, uint32_t nowMs) {
    lastCtx_ = ctx;
    LifeState guard = evaluateGuardState(mode_, ctx);

    if (guard == LSTATE_PAUSED || guard == LSTATE_BUSY_GUARD ||
        (guard == LSTATE_LOW_POWER && ctx.criticalBattery)) {
      active_ = false;
      state_  = guard;
      return;
    }

    if (active_) {
      if (elapsedMs(nowMs, actStartMs_) >= ACT_DURATION_MS) {
        active_    = false;
        state_     = ctx.lowBattery ? LSTATE_LOW_POWER : LSTATE_COOLDOWN;
        nextActMs_ = nowMs + computeCooldownMs(mode_, ctx);
      }
      return;
    }

    // Respect minimum quiet window after last physical interaction
    if (ctx.idleDurationMs < MIN_IDLE_MS) {
      state_ = LSTATE_COOLDOWN;
      return;
    }

    // Rollover-safe wait until scheduled next autonomous moment
    if ((int32_t)(nowMs - nextActMs_) < 0) {
      state_ = ctx.lowBattery ? LSTATE_LOW_POWER : LSTATE_CALM_IDLE;
      return;
    }

    // Select & launch a context-aware autonomous behavior!
    stepCounter_++;
    AutoEventKind chosen = chooseAutonomousEvent(ctx, lastEvt_, stepCounter_);
    startEvent(chosen, ctx, nowMs);
  }

  // Safe non-intrusive trigger (for CLI / WebUI test — still respects ALL safety guards!)
  bool triggerSafeNudge(const LifeContext& ctx, uint32_t nowMs, int32_t forceKind = -1) {
    lastCtx_ = ctx;
    LifeState guard = evaluateGuardState(mode_, ctx);
    if (guard == LSTATE_PAUSED || guard == LSTATE_BUSY_GUARD || ctx.criticalBattery) {
      return false;
    }
    stepCounter_++;
    AutoEventKind k = (forceKind >= 0 && forceKind < (int32_t)AEVT_COUNT)
      ? (AutoEventKind)forceKind
      : chooseAutonomousEvent(ctx, lastEvt_, stepCounter_);
    startEvent(k, ctx, nowMs);
    return true;
  }

  // Lightweight 60 FPS zero-heap visual overlay on Home Pet Mode (never steals screen!)
  void renderOverlay(Adafruit_SSD1306& oled, uint32_t nowMs, bool allowCaption) const {
    if (!active_) return;
    float t = (float)elapsedMs(nowMs, actStartMs_) * 0.001f;

    switch (activeKind_) {
      case AEVT_PLAY_OBJECT: {
        // Cute bouncing pixel toy ball arcing across bottom!
        int16_t bx = 18 + (int16_t)(fmodf(t * 28.0f, 92.0f));
        int16_t by = 54 - (int16_t)(fabsf(sinf(t * 6.5f)) * 11.0f);
        oled.fillCircle(bx, by, 2, SSD1306_WHITE);
        oled.drawPixel(bx - 1, by - 1, SSD1306_BLACK);
        break;
      }
      case AEVT_ENV_SPARK:
      case AEVT_WORLD_GAZE: {
        // Floating firefly / snowflake / starlight spark orbiting gently
        int16_t fx = 64 + (int16_t)(cosf(t * 2.6f) * 44.0f);
        int16_t fy = 12 + (int16_t)(sinf(t * 3.8f) * 6.0f);
        oled.drawPixel(fx, fy, SSD1306_WHITE);
        if (((nowMs / 180) & 1) == 0) {
          oled.drawPixel(fx - 1, fy, SSD1306_WHITE);
          oled.drawPixel(fx + 1, fy, SSD1306_WHITE);
          oled.drawPixel(fx, fy - 1, SSD1306_WHITE);
          oled.drawPixel(fx, fy + 1, SSD1306_WHITE);
        }
        break;
      }
      case AEVT_BOND_WHISPER: {
        // Gentle rising mini heart beside cheeks
        int16_t hy = 22 - (int16_t)(fmodf(t * 8.0f, 14.0f));
        int16_t hx = 62 + (int16_t)(sinf(t * 5.0f) * 3.0f);
        oled.drawPixel(hx + 1, hy, SSD1306_WHITE);
        oled.drawPixel(hx + 3, hy, SSD1306_WHITE);
        oled.fillRect(hx, hy + 1, 5, 2, SSD1306_WHITE);
        oled.drawPixel(hx + 2, hy + 3, SSD1306_WHITE);
        break;
      }
      case AEVT_PATH_RESONANCE:
      case AEVT_ARCADE_HYPE: {
        // Crisp twin corner shimmer sparkles
        if (((nowMs / 210) & 1) == 0) {
          oled.drawFastHLine(59, 6, 5, SSD1306_WHITE);
          oled.drawFastVLine(61, 4, 5, SSD1306_WHITE);
        } else {
          oled.drawFastHLine(65, 9, 3, SSD1306_WHITE);
          oled.drawFastVLine(66, 8, 3, SSD1306_WHITE);
        }
        break;
      }
      case AEVT_LOOK_AROUND:
      case AEVT_MEMORY_ECHO:
      case AEVT_RARE_GREETING:
        // Subtle 2-dot thought pulse at top center
        if (((nowMs / 300) & 1) == 0) {
          oled.drawPixel(61, 7, SSD1306_WHITE);
          oled.drawPixel(65, 5, SSD1306_WHITE);
        }
        break;
      default:
        break;
    }

    // Concise readable bottom caption (skipped if toast/caption is already active)
    if (allowCaption && activeDetail_[0]) {
      oled.fillRect(0, 54, 128, 10, SSD1306_BLACK);
      oled.drawFastHLine(0, 54, 128, SSD1306_WHITE);
      oled.setTextSize(1);
      oled.setTextColor(SSD1306_WHITE);
      size_t len = strlen(activeDetail_);
      int16_t tx = (len < 21) ? (int16_t)((128 - (int)len * 6) / 2) : 2;
      oled.setCursor(max<int16_t>(2, tx), 56);
      oled.print(activeDetail_);
    }
  }

  // Fixed-buffer JSON for GET /api/life (zero heap, overflow-checked!)
  int formatLifeJson(char* buf, size_t cap, uint32_t nowMs) const {
    uint32_t remSec = 0;
    if (!active_ && mode_ != LIFE_OFF && (int32_t)(nextActMs_ - nowMs) > 0) {
      remSec = (uint32_t)(nextActMs_ - nowMs + 999UL) / 1000UL;
    }
    size_t pos = 0;
    auto app = [&](const char* fmt, ...) {
      if (pos >= cap) return;
      va_list ap;
      va_start(ap, fmt);
      int w = vsnprintf(buf + pos, cap - pos, fmt, ap);
      va_end(ap);
      if (w > 0) pos += (size_t)w;
    };

    app("{\"mode\":%u,\"modeName\":\"%s\",\"quiet\":%s,\"state\":\"%s\","
        "\"active\":%s,\"evt\":\"%s\",\"detail\":\"%s\",\"nextSec\":%lu,"
        "\"total\":%u,\"seenMask\":%u,\"lowBatt\":%s,\"hist\":[",
        (unsigned)mode_, lifeModeName(mode_), quietAudio_ ? "true" : "false",
        lifeStateName(state_), active_ ? "true" : "false",
        active_ ? autoEventName(activeKind_) : "None",
        active_ ? activeDetail_ : "",
        (unsigned long)remSec, (unsigned)totalActs_, (unsigned)seenMask_,
        lastCtx_.lowBattery ? "true" : "false");

    for (uint8_t i = 0; i < histCount_; i++) {
      // Most recent first!
      uint8_t idx = (uint8_t)((histHead_ + LIFE_HISTORY_CAP - 1U - i) % LIFE_HISTORY_CAP);
      const LifeEventRecord& r = hist_[idx];
      uint32_t agoSec = elapsedMs(nowMs, r.atMs) / 1000UL;
      app("%s{\"k\":%u,\"n\":\"%s\",\"d\":\"%s\",\"ago\":%lu}",
          (i > 0) ? "," : "", (unsigned)r.kind, autoEventName(r.kind),
          r.detail, (unsigned long)agoSec);
    }
    app("]}");
    return (int)pos;
  }

private:
  void savePrefs() {
    Preferences p;
    if (p.begin(NVS_NAMESPACE, false)) {
      p.putUChar("mode", (uint8_t)mode_);
      p.putBool("quiet", quietAudio_);
      p.end();
    }
  }

  void composeDetail(AutoEventKind k, const LifeContext& ctx, char* out, size_t cap) {
    switch (k) {
      case AEVT_WORLD_GAZE: {
        const char* an = WorldMod::areaName((WorldMod::WorldAreaId)(ctx.worldArea % WorldMod::AREA_COUNT));
        snprintf(out, cap, "Gazing: %s", an);
        break;
      }
      case AEVT_MEMORY_ECHO: {
        // Rotate strictly across REAL unlocked device memories (never fabricated!)
        memCursor_ = (memCursor_ + 1U) % 4U;
        if (memCursor_ == 0 && ctx.exhibitsUnlocked > 0) {
          snprintf(out, cap, "Museum: %u/18 Relics", (unsigned)ctx.exhibitsUnlocked);
        } else if (memCursor_ == 1 && ctx.tiersUnlocked > 0) {
          snprintf(out, cap, "Mastery: %u/56 Tiers", (unsigned)ctx.tiersUnlocked);
        } else if (memCursor_ == 2 && ctx.cupsCompleted > 0) {
          snprintf(out, cap, "Cups Won: %u", (unsigned)ctx.cupsCompleted);
        } else if (ctx.storyMask > 1) {
          uint8_t ch = 1;
          for (uint8_t i = 0; i < 5; i++) if (ctx.storyMask & (1U << i)) ch = i + 1;
          snprintf(out, cap, "Story Ch.%u Memory", (unsigned)ch);
        } else {
          snprintf(out, cap, "Ready to explore!");
        }
        break;
      }
      case AEVT_PATH_RESONANCE: {
        if (ctx.evoPath > 0) {
          snprintf(out, cap, "%s Path Aura", EvolutionMod::pathName((EvolutionMod::EvolutionPath)ctx.evoPath));
        } else {
          snprintf(out, cap, "%s", EvolutionMod::ascensionName((EvolutionMod::AscensionRank)ctx.ascRank));
        }
        break;
      }
      case AEVT_BOND_WHISPER: {
        if (ctx.resonanceRank > 0) {
          snprintf(out, cap, "Bond: %s", LegacyMod::resonanceName((LegacyMod::ResonanceRank)ctx.resonanceRank));
        } else {
          snprintf(out, cap, "Bond: %s", LegacyMod::bondLevelName((LegacyMod::BondLevel)ctx.bondLevel));
        }
        break;
      }
      case AEVT_ARCADE_HYPE: {
        if (ctx.ghostWins > 0)        snprintf(out, cap, "Ghost Wins: %u!", (unsigned)ctx.ghostWins);
        else if (ctx.bossesCleared>0) snprintf(out, cap, "Bosses: %u/3 Clear", (unsigned)ctx.bossesCleared);
        else                          snprintf(out, cap, "Arcade Ready!");
        break;
      }
      case AEVT_PLAY_OBJECT:
        snprintf(out, cap, "Playing pixel ball");
        break;
      case AEVT_ENV_SPARK:
        snprintf(out, cap, (ctx.worldArea == 1) ? "Catching snowflakes" : "Chasing sparkfly");
        break;
      case AEVT_RARE_GREETING:
        snprintf(out, cap, ctx.lateNight ? "Cozy night buddy" : "Glad you're here!");
        break;
      case AEVT_LOOK_AROUND:
        snprintf(out, cap, "Looking around...");
        break;
      default:
        snprintf(out, cap, "Calm & cozy");
        break;
    }
  }

  void startEvent(AutoEventKind k, const LifeContext& ctx, uint32_t nowMs) {
    active_     = true;
    activeKind_ = k;
    lastEvt_    = k;
    actStartMs_ = nowMs;
    state_      = LSTATE_ACTIVE_ACT;
    if (totalActs_ < 65000U) totalActs_++;

    bool firstTimeSeen = ((seenMask_ & (1U << (uint8_t)k)) == 0);
    seenMask_ |= (uint16_t)(1U << (uint8_t)k);

    composeDetail(k, ctx, activeDetail_, sizeof(activeDetail_));

    // Apply subtle, non-intrusive expression nudge on EyeEngine (never switches state/menu!)
    if (refs_.eyes && !ctx.lowBattery) {
      if      (k == AEVT_BOND_WHISPER)   refs_.eyes->setEmotion(EMO_HAPPY);
      else if (k == AEVT_PATH_RESONANCE) refs_.eyes->setEmotion(EMO_STARRY);
      else if (k == AEVT_ARCADE_HYPE)    refs_.eyes->setEmotion(EMO_COOL);
      else if (k == AEVT_PLAY_OBJECT)    refs_.eyes->setEmotion(EMO_WINK);
      else if (k == AEVT_CALM_SETTLE)    refs_.eyes->setEmotion(ctx.personality == 2 ? EMO_SLEEPY : EMO_NORMAL);
    }

    // Strict buzzer restraint: silent in Calm/Quiet/LowBattery/LateNight & >=60s cooldown!
    if (refs_.sound && mode_ == LIFE_LIVELY && !quietAudio_ && !ctx.lowBattery && !ctx.lateNight) {
      if ((k == AEVT_BOND_WHISPER || k == AEVT_PATH_RESONANCE) &&
          (lastChirpMs_ == 0 || elapsedMs(nowMs, lastChirpMs_) >= CHIRP_MIN_CD_MS)) {
        refs_.sound->play(SFX_HAPPY);
        lastChirpMs_ = nowMs;
      }
    }

    // Anti-farm bounded companionship nudge only on first-time distinct event kind + 10-min cap
    if (firstTimeSeen && refs_.legacy &&
        (lastBondNudgeMs_ == 0 || elapsedMs(nowMs, lastBondNudgeMs_) >= BOND_NUDGE_CD)) {
      if (refs_.legacy->recordQualityInteraction(nowMs, false)) {
        lastBondNudgeMs_ = nowMs;
      }
    }

    // Record into fixed-size bounded circular history ring (zero heap!)
    LifeEventRecord& rec = hist_[histHead_];
    rec.kind = k;
    rec.pers = ctx.personality;
    rec.atMs = nowMs;
    strncpy(rec.detail, activeDetail_, sizeof(rec.detail) - 1);
    rec.detail[sizeof(rec.detail) - 1] = '\0';
    histHead_ = (uint8_t)((histHead_ + 1U) % LIFE_HISTORY_CAP);
    if (histCount_ < LIFE_HISTORY_CAP) histCount_++;

    Serial.printf("[LIFE] Act #%u: %s | '%s' (pers=%u lowB=%d)\n",
                  (unsigned)totalActs_, autoEventName(k), activeDetail_,
                  (unsigned)ctx.personality, ctx.lowBattery ? 1 : 0);
  }

  Refs            refs_;
  LifeMode        mode_            = LIFE_LIVELY;
  bool            quietAudio_      = false;
  LifeState       state_           = LSTATE_CALM_IDLE;
  bool            active_          = false;
  AutoEventKind   activeKind_      = AEVT_CALM_SETTLE;
  AutoEventKind   lastEvt_         = AEVT_CALM_SETTLE;
  char            activeDetail_[30]= "";
  uint32_t        actStartMs_      = 0;
  uint32_t        nextActMs_       = 14000UL;
  uint32_t        lastUserMs_      = 0;
  uint32_t        lastChirpMs_     = 0;
  uint32_t        lastBondNudgeMs_ = 0;
  uint32_t        stepCounter_     = 0;
  uint16_t        totalActs_       = 0;
  uint16_t        seenMask_        = 0;
  uint8_t         memCursor_       = 0;
  LifeContext     lastCtx_;
  LifeEventRecord hist_[LIFE_HISTORY_CAP];
  uint8_t         histHead_        = 0;
  uint8_t         histCount_       = 0;
};

} // namespace LifeMod
