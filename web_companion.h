#pragma once
#include <Arduino.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <WiFi.h>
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
#include "contracts/ContractModule.h"
#include "constellation/ConstellationModule.h"
#include "highlights/HighlightModule.h"
#include "recovery/RecoveryModule.h"
#include "studio/Studio.h"
#include "webui/WebUiAssets.h"
#include "eyes.h"

// ============================================================================
// Built-in Local Web Companion (http://miniagent.local)
//
// Lean PROGMEM-resident local control panel sharing port 80 with the wifi/
// captive portal. Zero external lyrics fetching, zero TLS, zero render-loop
// heap allocations.
//
// Endpoints:
//   - GET /              [Local Control, 1P/2P Games, DJ/Tempo & Battery WebUI]
//   - GET /api/status    [Local State, Lyrics DJ, Wi-Fi, BLE, Battery & Heap JSON]
//   - GET /api/sample    [Built-in Lyrics DJ Presets: 0=Arabic, 1=English, 2=Inst]
//   - GET /api/tune      [Transition Style / Speed / Sync Offset Tuning]
//   - GET /api/mode      [pet | lyrics | music | clock | battery | games]
//   - GET /api/emo       [All 14 Expressive Faces: e=0..13]
//   - GET /api/scene     [All 20 Cute Scenes: s=1..20]
//   - GET /api/tool      [Fun & Tools: starfield | matrix | breathe | jukebox]
//   - GET /api/game      [Launch 1P (m=1p&i=0..8) or 2P (m=2p&i=0..3) Games]
//   - GET /api/showcase  [Main Screen: a=next | toggle | lock]
//   - GET /api/tempo     [Beat/Tempo Presets: bpm=90|118|140|165]
//   - GET /api/fav       [One-Tap Favorites/Presets: i=0..3]
//   - GET /api/power     [Quick Sleep / Low-Power: sleep=toggle|on|off]
//   - GET /api/battery   [Local UI Preview: p=charge|full|low|normal|live]
//   - GET /api/wifi/retry[Trigger Priority Wi-Fi Scan & Failover]
//   - GET /wifi, /api/wifi/* [Modular Wi-Fi Captive Portal & Controls]
// ============================================================================

// WebUI HTML+CSS+JS+Sprites reside in webui/WebUiAssets.h (gzipped PROGMEM, 0 B SRAM).
class WebCompanion {
public:
  static constexpr size_t STATUS_JSON_BUF_SIZE      = 832;
  static constexpr size_t PROGRESSION_JSON_BUF_SIZE = 2816;
  static constexpr size_t CUSTOM_JSON_BUF_SIZE      = 896;
  static constexpr size_t BOSS_JSON_BUF_SIZE        = 512;
  static constexpr size_t WORLD_JSON_BUF_SIZE       = 576;
  static constexpr size_t WORLD_EVT_JSON_BUF_SIZE   = 768;
  static constexpr size_t ARCADE_JSON_BUF_SIZE      = 640;
  static constexpr size_t LEGACY_JSON_BUF_SIZE      = 1088;
  static constexpr size_t GHOST_JSON_BUF_SIZE       = 1152;
  static constexpr size_t BACKUP_JSON_BUF_SIZE      = 640;
  static constexpr size_t EVO_JSON_BUF_SIZE         = 512;
  static constexpr size_t LIFE_JSON_BUF_SIZE        = 768;
  static constexpr size_t DIAG_JSON_BUF_SIZE        = 896;
  static constexpr size_t DESK_JSON_BUF_SIZE        = 384;

  using LifeContextCb      = LifeMod::LifeContext (*)(uint32_t nowMs);
  using DeskProfileCb      = bool (*)(int32_t profileId);
  using DeskStateCb        = void (*)(bool& dimOut, bool& autoMoodOut);

  using ModeCallback       = void (*)(const char* mode);
  using EmoCallback        = void (*)(uint8_t emo);
  using SceneCallback      = void (*)(uint8_t scene);
  using AnimalCallback      = const char* (*)(uint8_t animalIdx);
  using BossStartCallback   = const char* (*)(uint8_t bossIdx);
  using WorldVisitCallback  = const char* (*)(uint8_t areaIdx);
  using ArcadeStartCallback = const char* (*)(uint8_t fmt);
  using GameCtrlCallback    = const char* (*)(const char* action, bool& okOut);
  using RemoteGuardCallback = const char* (*)(bool allowDuringGame);
  using ToolCallback        = void (*)(const char* tool);
  using GameCallback       = const char* (*)(bool is2P, uint8_t id);
  using ShowcaseCallback   = const char* (*)(const char* action);
  using TempoCallback      = void (*)(uint16_t bpm);
  using FavCallback        = const char* (*)(uint8_t idx);
  using SleepCallback      = const char* (*)(const char* mode);
  using BoolQueryCallback  = bool (*)();
  using StatusTextCallback = const char* (*)();
  using Uint16QueryCb      = uint16_t (*)();
  using Uint8QueryCb       = uint8_t (*)();
  using HighScoreQueryCb   = int (*)(uint8_t);

  struct Hooks {
    ModeCallback       onMode        = nullptr;
    EmoCallback        onEmo         = nullptr;
    SceneCallback      onScene       = nullptr;
    AnimalCallback      onAnimal           = nullptr;
    BossStartCallback   onBossStart        = nullptr;
    WorldVisitCallback  onWorldVisit       = nullptr;
    ArcadeStartCallback onArcadeStart      = nullptr;
    GameCtrlCallback    onGameCtrl         = nullptr;
    RemoteGuardCallback checkRemoteAllowed = nullptr;
    ToolCallback        onTool             = nullptr;
    GameCallback       onGame        = nullptr;
    ShowcaseCallback   onShowcase    = nullptr;
    TempoCallback      onTempo       = nullptr;
    FavCallback        onFav         = nullptr;
    SleepCallback      onSleep       = nullptr;
    BoolQueryCallback  isBleOnline   = nullptr;
    StatusTextCallback getActiveAnim   = nullptr;
    StatusTextCallback getGameMode     = nullptr;
    StatusTextCallback getPingPongMode = nullptr;
    BoolQueryCallback  isAutoCycle     = nullptr;
    BoolQueryCallback  isLocked      = nullptr;
    BoolQueryCallback  isQuickSleep  = nullptr;
    BoolQueryCallback  isGamePaused  = nullptr;
    Uint16QueryCb      getTempoBpm   = nullptr;
    Uint8QueryCb       getEmo        = nullptr;
    Uint8QueryCb       getScene      = nullptr;
    Uint8QueryCb       getAnimal     = nullptr;
    Uint8QueryCb       getMainKind   = nullptr;
    HighScoreQueryCb   getHighScore  = nullptr;
  };

  void setLegacy(LegacyMod::LegacyModule* legacy) { legacy_ = legacy; }
  void setGhost(GhostMod::GhostModule* ghost)     { ghost_  = ghost; }
  void setBackup(BackupMod::BackupModule* backup) { backup_ = backup; }
  void setLife(LifeMod::LifeModule* life, LifeContextCb ctxCb) { life_ = life; lifeCtxCb_ = ctxCb; }
  void setDiagnostics(DiagMod::DiagnosticsModule* dg) { diag_ = dg; }
  void setSmartDesk(SmartDeskMod::SmartDeskModule* sd, DeskProfileCb pCb, DeskStateCb sCb) {
    desk_ = sd; deskProfileCb_ = pCb; deskStateCb_ = sCb;
  }

  struct Phase23Backends {
    TimelineMod::TimelineModule*           timeline      = nullptr;
    DimensionMod::DimensionModule*         dims          = nullptr;
    ContractMod::ContractModule*           contracts     = nullptr;
    ConstellationMod::ConstellationModule* constellation = nullptr;
    HighlightMod::HighlightModule*         highlights    = nullptr;
    RecoveryMod::RecoveryModule*           recovery      = nullptr;
    StudioMod::PixelWorkshopModule*        pixelShop     = nullptr;
    StudioMod::MusicStudioModule*          musicStudio   = nullptr;
    StudioMod::MailboxCalendarModule*      mailCal       = nullptr;
    StudioMod::KnowledgePairingModule*     knowPair      = nullptr;
    StudioMod::DeskSequenceModule*         deskSeq       = nullptr;
    RecoveryMod::RecoveryModule::RestoreSafeCfgCb restoreCfgCb = nullptr;
    void (*runRecoveryCheckCb)()           = nullptr;
    bool (*isGameplayActiveCb)()           = nullptr;
    bool (*isAudioBusyCb)()                = nullptr;
    bool (*isAudioMutedCb)()               = nullptr;
    void (*onShowPixelOnPetCb)()           = nullptr;
  };

  void setPhase23Backends(const Phase23Backends& b) { p23_ = b; }

  int formatLegacyJson(char* buf, size_t cap) const {
    if (!legacy_) return snprintf(buf, cap, "{}");
    return legacy_->formatLegacyJson(buf, cap);
  }

  int formatGhostJson(char* buf, size_t cap) const {
    if (!ghost_) return snprintf(buf, cap, "{}");
    return ghost_->formatGhostJson(buf, cap);
  }

  int formatBackupStatusJson(char* buf, size_t cap) const {
    if (!backup_) return snprintf(buf, cap, "{}");
    return backup_->formatStatusJson(buf, cap, millis());
  }

  int formatEvolutionJson(char* buf, size_t cap) const {
    if (!evolution_) return snprintf(buf, cap, "{}");
    return evolution_->formatEvolutionJson(buf, cap);
  }

  int formatLifeJson(char* buf, size_t cap) const {
    if (!life_) return snprintf(buf, cap, "{}");
    return life_->formatLifeJson(buf, cap, millis());
  }

  void begin(Lyrics::LyricsModule* lyrics, WifiMod::WifiManager* wifi,
             BatteryMod::BatteryModule* battery, EvolutionMod::EvolutionModule* evolution,
             PersonalityMod::PersonalityModule* personality,
             ProgressionMod::ProgressionModule* progression,
             CustomMod::CustomizationModule* custom,
             BossMod::BossModule* boss,
             WorldMod::WorldModule* world,
             ArcadeMod::ArcadeModule* arcade, const Hooks& hooks) {
    if (started_) return; // Guard: never recreate HTTP server or register duplicate routes!
    lyrics_      = lyrics;
    wifi_        = wifi;
    battery_     = battery;
    evolution_   = evolution;
    personality_ = personality;
    progression_ = progression;
    custom_      = custom;
    boss_        = boss;
    world_       = world;
    arcade_      = arcade;
    hooks_       = hooks;

    if (wifi_) wifi_->registerWebRoutes(server_);

    server_.on("/", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      if (wifi_ && wifi_->isPortalOpen() && !wifi_->isOnline()) {
        server_.send_P(200, "text/html; charset=utf-8", WifiMod::WIFI_PORTAL_HTML);
      } else {
        char etag[24];
        snprintf(etag, sizeof(etag), "\"db-%u\"", (unsigned)WEB_UI_GZ_LEN);
        if (server_.hasHeader("If-None-Match") && server_.header("If-None-Match") == etag) {
          server_.sendHeader("ETag", etag);
          server_.sendHeader("Cache-Control", "public, max-age=300");
          server_.send(304, "text/plain", "");
          return;
        }
        server_.sendHeader("Content-Encoding", "gzip");
        server_.sendHeader("ETag", etag);
        server_.sendHeader("Cache-Control", "public, max-age=300");
        server_.send_P(200, "text/html; charset=utf-8",
                       reinterpret_cast<const char*>(WEB_UI_GZ), WEB_UI_GZ_LEN);
      }
    });

    // Compact fixed-buffer local status JSON (zero heap churn, overflow-checked!)
    server_.on("/api/status", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      char buf[STATUS_JSON_BUF_SIZE];
      formatStatusJson(buf, sizeof(buf));
      server_.send(200, "application/json", buf);
    });

    // Dedicated compact Achievements & Daily Missions endpoint (avoids bloating /api/status)
    server_.on("/api/progression", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      char buf[PROGRESSION_JSON_BUF_SIZE];
      formatProgressionJson(buf, sizeof(buf));
      server_.send(200, "application/json", buf);
    });

    // Dedicated Customization state & validated setter endpoints
    server_.on("/api/custom", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      char buf[CUSTOM_JSON_BUF_SIZE];
      formatCustomJson(buf, sizeof(buf));
      server_.send(200, "application/json", buf);
    });

    server_.on("/api/custom/set", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      if (rejectIfBusy(false)) return;
      if (!custom_) { server_.send(500, "text/plain", "ERR"); return; }
      uint32_t now = millis();
      int32_t v = -1;
      bool ok = false;
      const char* msg = "Updated";
      if (server_.hasArg("thm")) {
        ok = parseStrictNonNegInt(server_.arg("thm"), v) && custom_->setThemeStrict(v, now);
        msg = ok ? CustomMod::themeName(custom_->theme()) : "Theme invalid or locked";
      } else if (server_.hasArg("acc")) {
        ok = parseStrictNonNegInt(server_.arg("acc"), v) && custom_->setAccessoryStrict(v, now);
        msg = ok ? CustomMod::accessoryName(custom_->accessory()) : "Accessory invalid or locked";
      } else if (server_.hasArg("eye")) {
        ok = parseStrictNonNegInt(server_.arg("eye"), v) && custom_->setEyeStyleStrict(v, now);
        msg = ok ? CustomMod::eyeStyleName(custom_->eyeStyle()) : "Eye style invalid or locked";
      } else if (server_.hasArg("ani")) {
        ok = parseStrictNonNegInt(server_.arg("ani"), v) && (v == 0 || v == 1) && custom_->setAnimalsEnabled(v == 1, now);
        msg = ok ? (custom_->animalsEnabled() ? "Animals: ON" : "Animals: OFF") : "Invalid ani (0|1)";
      } else if (server_.hasArg("sec")) {
        ok = parseStrictNonNegInt(server_.arg("sec"), v) && (v == 0 || v == 1) && custom_->setSecretEventsEnabled(v == 1, now);
        msg = ok ? (custom_->secretEventsEnabled() ? "Secrets: ON" : "Secrets: OFF") : "Invalid sec (0|1)";
      } else if (server_.hasArg("cat")) {
        ok = parseStrictNonNegInt(server_.arg("cat"), v) && custom_->setIdleCategoryStrict(v, now);
        msg = ok ? CustomMod::idleCategoryName(custom_->idleCategory()) : "Invalid idle category";
      } else if (server_.hasArg("frq")) {
        ok = parseStrictNonNegInt(server_.arg("frq"), v) && custom_->setAnimFreqStrict(v, now);
        msg = ok ? CustomMod::animFreqName(custom_->animFreq()) : "Invalid frequency";
      } else if (server_.hasArg("pre")) {
        ok = parseStrictNonNegInt(server_.arg("pre"), v) && custom_->applyPresetStrict(v, now);
        msg = ok ? CustomMod::identityPresetName(custom_->presetId()) : "Identity preset invalid or locked";
      } else if (server_.hasArg("expr")) {
        ok = parseStrictNonNegInt(server_.arg("expr"), v) && custom_->setExpressionStrict(v, now);
        msg = ok ? CustomMod::expressionName(custom_->preferredExpression()) : "Expression invalid or locked";
      } else if (server_.hasArg("grt")) {
        ok = parseStrictNonNegInt(server_.arg("grt"), v) && custom_->setGreetingStrict(v, now);
        msg = ok ? CustomMod::greetingStyleName(custom_->greetingStyle()) : "Greeting style invalid or locked";
      } else if (server_.hasArg("int")) {
        ok = parseStrictNonNegInt(server_.arg("int"), v) && custom_->setIntensityStrict(v, now);
        msg = ok ? CustomMod::reactionIntensityName(custom_->reactionIntensity()) : "Invalid reaction intensity";
      } else if (server_.hasArg("fx")) {
        ok = parseStrictNonNegInt(server_.arg("fx"), v) && custom_->setAmbientStrict(v, now);
        msg = ok ? CustomMod::ambientEffectName(custom_->ambientEffect()) : "Ambient effect invalid or locked";
      } else if (server_.hasArg("fav")) {
        ok = parseStrictNonNegInt(server_.arg("fav"), v) && custom_->setFavoriteIdleStrict(v, now);
        msg = ok ? CustomMod::favoriteIdleName(custom_->favoriteIdle()) : "Invalid favorite idle";
      } else {
        server_.send(400, "text/plain", "Missing param");
        return;
      }
      server_.send(ok ? 200 : 400, "text/plain", msg);
    });

    // Optional Arcade Championship, Modifiers & Secret Room endpoints (Device-First guarded!)
    server_.on("/api/arcade", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      char buf[ARCADE_JSON_BUF_SIZE];
      formatArcadeJson(buf, sizeof(buf));
      server_.send(200, "application/json", buf);
    });

    // Dedicated Phase 5 Living Legacy (Bond, Museum & Story Chapters) read-only endpoint
    server_.on("/api/legacy", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      char buf[LEGACY_JSON_BUF_SIZE];
      formatLegacyJson(buf, sizeof(buf));
      server_.send(200, "application/json", buf);
    });

    // Dedicated Phase 9 Autonomous Life endpoints (Device-First guarded!)
    server_.on("/api/life", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      char buf[LIFE_JSON_BUF_SIZE];
      formatLifeJson(buf, sizeof(buf));
      server_.send(200, "application/json", buf);
    });

    server_.on("/api/life/cfg", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      if (rejectIfBusy(false)) return;
      if (!life_) { server_.send(500, "text/plain", "ERR"); return; }
      if (server_.hasArg("m")) {
        int32_t m = -1;
        if (!parseStrictNonNegInt(server_.arg("m"), m) || !life_->setModeStrict(m, millis())) {
          server_.send(400, "text/plain", "Invalid life mode (0=Paused, 1=Calm, 2=Lively)");
          return;
        }
        server_.send(200, "text/plain", String("Autonomous Life -> ") + LifeMod::lifeModeName(life_->mode()));
        return;
      }
      if (server_.hasArg("q")) {
        int32_t q = -1;
        if (!parseStrictNonNegInt(server_.arg("q"), q) || (q != 0 && q != 1)) {
          server_.send(400, "text/plain", "Invalid quiet flag (0|1)");
          return;
        }
        life_->setQuietAudio(q == 1);
        server_.send(200, "text/plain", q == 1 ? "Autonomous Audio: Quiet" : "Autonomous Audio: Soft Chirps");
        return;
      }
      server_.send(400, "text/plain", "Use m=0..2 or q=0|1");
    });

    server_.on("/api/life/nudge", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      if (rejectIfBusy(false)) return;
      if (!life_ || !lifeCtxCb_) { server_.send(500, "text/plain", "ERR"); return; }
      uint32_t now = millis();
      if (!life_->triggerSafeNudge(lifeCtxCb_(now), now, -1)) {
        server_.send(409, "text/plain", "Autonomous Life guarded (paused, busy, or low battery)");
        return;
      }
      server_.send(200, "text/plain", String("Autonomous Act -> ") + LifeMod::autoEventName(life_->activeKind()));
    });

    // Dedicated Phase 8 Evolution Ascension & Path endpoints (Device-First guarded!)
    server_.on("/api/evolution", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      char buf[EVO_JSON_BUF_SIZE];
      formatEvolutionJson(buf, sizeof(buf));
      server_.send(200, "application/json", buf);
    });

    server_.on("/api/evo/path", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      if (rejectIfBusy(false)) return;
      if (!evolution_) { server_.send(500, "text/plain", "ERR"); return; }
      int32_t pid = -1;
      if (!parseStrictNonNegInt(server_.arg("p"), pid) || !EvolutionMod::isValidPath(pid)) {
        server_.send(400, "text/plain", "Invalid path (valid: 0..4)");
        return;
      }
      if (!evolution_->setPathStrict(pid, millis())) {
        server_.send(400, "text/plain", evolution_->isPathUnlocked()
          ? "Path switch cooldown active (wait 10s)"
          : "Reach Elite Bot / Awakened Form to unlock Paths");
        return;
      }
      if (legacy_) legacy_->refreshNow(millis());
      server_.send(200, "text/plain", String("Evolution Path -> ") + EvolutionMod::pathName(evolution_->path()));
    });

    // Dedicated Phase 6 Personal Ghost Rival read-only endpoint
    server_.on("/api/ghost", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      char buf[GHOST_JSON_BUF_SIZE];
      formatGhostJson(buf, sizeof(buf));
      server_.send(200, "application/json", buf);
    });

    // Dedicated Phase 12 Hardware Health & Diagnostics endpoints (read-only + safe self-test)
    server_.on("/api/diag", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      char buf[DIAG_JSON_BUF_SIZE];
      formatDiagJson(buf, sizeof(buf));
      server_.send(200, "application/json", buf);
    });

    server_.on("/api/diag/run", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      if (rejectIfBusy(false)) return;
      if (!diag_) { server_.send(500, "text/plain", "ERR"); return; }
      diag_->runSafeSelfTestSuite(millis(), false);
      server_.send(200, "text/plain", String("Self-Tests -> ") + DiagMod::healthStatusName(diag_->snapshot().overall));
    });

    // Dedicated Phase 13 Smart Desk Integration endpoints (Device-First guarded!)
    server_.on("/api/desk", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      char buf[DESK_JSON_BUF_SIZE];
      formatDeskJson(buf, sizeof(buf));
      server_.send(200, "application/json", buf);
    });

    server_.on("/api/desk/profile", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      if (rejectIfBusy(false)) return;
      if (!desk_ || !deskProfileCb_) { server_.send(500, "text/plain", "ERR"); return; }
      int32_t pid = -1;
      if (!parseStrictNonNegInt(server_.arg("p"), pid) || !deskProfileCb_(pid)) {
        server_.send(400, "text/plain", "Invalid desk profile (0=Work, 1=Study, 2=Gaming, 3=Relax)");
        return;
      }
      server_.send(200, "text/plain", String("Smart Desk -> ") + SmartDeskMod::deskProfileName(desk_->activeProfile()));
    });

    server_.on("/api/desk/media", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      if (rejectIfBusy(false)) return;
      if (!desk_) { server_.send(500, "text/plain", "ERR"); return; }
      int32_t aid = -1;
      if (!parseStrictNonNegInt(server_.arg("a"), aid) || aid < 0 || aid >= (int32_t)SmartDeskMod::DMEDIA_COUNT) {
        server_.send(400, "text/plain", "Invalid media action (0..5)");
        return;
      }
      bool sent = desk_->sendMediaAction((SmartDeskMod::DeskMediaAction)aid, millis());
      server_.send(200, "text/plain", String(SmartDeskMod::deskMediaLabel((SmartDeskMod::DeskMediaAction)aid)) +
                   (sent ? " [BT Sent]" : " [BT Not Paired]"));
    });

    // Dedicated Phase 7 Save & Restore Center endpoints
    // SECURITY: NEVER exposes an HTTP endpoint to apply/confirm restore (requires physical GPIO4 hold on OLED!)
    server_.on("/api/backup/status", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      char buf[BACKUP_JSON_BUF_SIZE];
      formatBackupStatusJson(buf, sizeof(buf));
      server_.send(200, "application/json", buf);
    });

    server_.on("/api/backup/export", HTTP_GET, [this]() {
      if (!backup_) { server_.send(500, "text/plain", "ERR"); return; }
      backup_->streamExportToHttp(server_, millis());
    });

    server_.on("/api/backup/stage", HTTP_POST, [this]() {
      server_.sendHeader("Connection", "close");
      if (rejectIfBusy(false)) return;
      if (!backup_) { server_.send(500, "text/plain", "ERR"); return; }
      String body = server_.arg("plain");
      bool ok = backup_->stageBackupJson(body.c_str(), body.length(), millis());
      char buf[BACKUP_JSON_BUF_SIZE];
      formatBackupStatusJson(buf, sizeof(buf));
      server_.send(ok ? 200 : 400, "application/json", buf);
    });

    server_.on("/api/backup/cancel", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      if (!backup_) { server_.send(500, "text/plain", "ERR"); return; }
      backup_->cancelRestore("Cancelled from WebUI");
      char buf[BACKUP_JSON_BUF_SIZE];
      formatBackupStatusJson(buf, sizeof(buf));
      server_.send(200, "application/json", buf);
    });

    server_.on("/api/arcade/mod", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      if (rejectIfBusy(false)) return;
      if (!arcade_) { server_.send(500, "text/plain", "ERR"); return; }
      int32_t m = -1;
      if (!parseStrictNonNegInt(server_.arg("m"), m) || !arcade_->setModifierStrict(m, millis())) {
        server_.send(400, "text/plain", "Invalid modifier (valid: 0..6)");
        return;
      }
      server_.send(200, "text/plain", String("Modifier -> ") + ArcadeMod::modifierName((ArcadeMod::GameModifier)m));
    });

    server_.on("/api/arcade/start", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      if (rejectIfBusy(false)) return;
      if (!arcade_) { server_.send(500, "text/plain", "ERR"); return; }
      int32_t f = -1;
      if (!parseStrictNonNegInt(server_.arg("f"), f) || f < 1 || f > 4) {
        server_.send(400, "text/plain", "Invalid format (1=3R, 2=5R, 3=2P, 4=BossRush)");
        return;
      }
      const char* msg = hooks_.onArcadeStart ? hooks_.onArcadeStart((uint8_t)f) : "Started";
      server_.send(200, "text/plain", msg);
    });

    // Optional Living World & Personality AI read/visit endpoints (Device-First guarded!)
    server_.on("/api/world", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      char buf[WORLD_JSON_BUF_SIZE];
      formatWorldJson(buf, sizeof(buf));
      server_.send(200, "application/json", buf);
    });

    // Dedicated Phase 10 Dynamic World Events endpoints (Device-First guarded!)
    server_.on("/api/world/events", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      char buf[WORLD_EVT_JSON_BUF_SIZE];
      formatWorldEventsJson(buf, sizeof(buf));
      server_.send(200, "application/json", buf);
    });

    server_.on("/api/world/event/roll", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      if (rejectIfBusy(false)) return;
      if (!world_) { server_.send(500, "text/plain", "ERR"); return; }
      if (!world_->rollNewWorldEvent(millis(), -1)) {
        server_.send(409, "text/plain", "No eligible world event right now");
        return;
      }
      uint8_t id = world_->activeEventId();
      server_.send(200, "text/plain", String("World Event -> ") + WorldMod::WORLD_EVENTS[id].name +
                   " (" + WorldMod::areaName(WorldMod::WORLD_EVENTS[id].area) + ")");
    });

    server_.on("/api/world/visit", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      if (rejectIfBusy(false)) return;
      if (!world_) { server_.send(500, "text/plain", "ERR"); return; }
      String raw = server_.arg("a");
      raw.trim();
      int32_t idx = -1;
      if (!parseStrictNonNegInt(raw, idx) || !WorldMod::isValidAreaId(idx)) {
        server_.send(400, "text/plain", "Invalid world area (valid: 0..4)");
        return;
      }
      if (!world_->isAreaUnlocked((WorldMod::WorldAreaId)idx)) {
        server_.send(400, "text/plain", "Area locked! Progress on device to unlock.");
        return;
      }
      const char* msg = hooks_.onWorldVisit ? hooks_.onWorldVisit((uint8_t)idx) : WorldMod::areaName((WorldMod::WorldAreaId)idx);
      server_.send(200, "text/plain", String("Living World -> ") + msg);
    });

    // Dedicated Boss Battles state & strict validated launch endpoints
    server_.on("/api/boss", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      char buf[BOSS_JSON_BUF_SIZE];
      formatBossJson(buf, sizeof(buf));
      server_.send(200, "application/json", buf);
    });

    server_.on("/api/boss/start", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      if (rejectIfBusy(false)) return;
      if (!boss_) { server_.send(500, "text/plain", "ERR"); return; }
      String raw = server_.arg("i");
      raw.trim();
      int32_t idx = -1;
      if (!parseStrictNonNegInt(raw, idx) || !BossMod::isValidBossId(idx)) {
        server_.send(400, "text/plain", "Invalid boss index (valid: 0..2)");
        return;
      }
      if (!boss_->isBossUnlocked((BossMod::BossId)idx)) {
        server_.send(400, "text/plain", "Boss locked! Defeat previous boss or evolve.");
        return;
      }
      const char* msg = hooks_.onBossStart ? hooks_.onBossStart((uint8_t)idx) : BossMod::bossName((BossMod::BossId)idx);
      server_.send(200, "text/plain", String("Boss Battle -> ") + msg);
    });

    // Optional companion in-game control (Pause / Resume / Restart / Exit) — respects physical input priority!
    server_.on("/api/game/ctrl", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      if (rejectIfBusy(true)) return;
      String a = server_.arg("a");
      a.trim(); a.toLowerCase();
      bool ok = false;
      const char* msg = hooks_.onGameCtrl ? hooks_.onGameCtrl(a.c_str(), ok) : "Unsupported";
      server_.send(ok ? 200 : 409, "text/plain", msg);
    });

    server_.on("/api/animal", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      if (rejectIfBusy(false)) return;
      String raw = server_.arg("i");
      raw.trim();
      int32_t idx = -1;
      if (!parseStrictNonNegInt(raw, idx) || !AnimalMod::isValidAnimalScene(idx)) {
        server_.send(400, "text/plain", "Invalid animal index (valid: 0..7)");
        return;
      }
      const char* name = hooks_.onAnimal ? hooks_.onAnimal((uint8_t)idx) : AnimalMod::animalSceneName((AnimalMod::AnimalSceneId)idx);
      if (server_.hasArg("j")) {
        char jb[160];
        snprintf(jb, sizeof(jb),
                 "{\"ok\":true,\"msg\":\"Animal Scene -> %s\",\"mainKind\":2,\"emo\":%u,\"scene\":%u,\"ani\":%u,\"activeAnim\":\"%s\"}",
                 name, (unsigned)(hooks_.getEmo ? hooks_.getEmo() : 0),
                 (unsigned)(hooks_.getScene ? hooks_.getScene() : 0), (unsigned)idx, name);
        server_.send(200, "application/json", jb);
        return;
      }
      server_.send(200, "text/plain", String("Animal Scene -> ") + name);
    });

    // Strict 0..7 Playlist Selection & Safe Wrap-Around Navigation
    server_.on("/api/sample", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      if (rejectIfBusy(false)) return;
      if (!lyrics_) { server_.send(500, "text/plain", "ERR"); return; }

      bool loaded = false;
      if (server_.hasArg("nav")) {
        String nav = server_.arg("nav");
        nav.toLowerCase();
        if      (nav == "next") loaded = lyrics_->nextSampleTrack();
        else if (nav == "prev") loaded = lyrics_->prevSampleTrack();
        else if (nav == "rand") loaded = lyrics_->randomSampleTrack();
        else { server_.send(400, "text/plain", "Invalid nav (use next|prev|rand)"); return; }
      } else {
        String rawIdx = server_.arg("i");
        rawIdx.trim();
        int32_t parsed = -1;
        if (!parseStrictNonNegInt(rawIdx, parsed) || !Lyrics::isValidPlaylistIndex(parsed)) {
          server_.send(400, "text/plain", "Invalid track index (valid: 0..7)");
          return;
        }
        loaded = lyrics_->loadSampleTrackStrict(parsed);
      }

      if (loaded) {
        if (hooks_.onTempo) hooks_.onTempo(lyrics_->tempoBpm());
        if (hooks_.onMode)  hooks_.onMode("lyrics");
        server_.send(200, "text/plain", String("DJ Track: ") + lyrics_->metadata().title + " - " + lyrics_->metadata().artist);
      } else {
        if (hooks_.onMode) hooks_.onMode("pet");
        server_.send(200, "text/plain", "Empty cue fallback -> Pet Mode");
      }
    });

    server_.on("/api/tune", HTTP_GET, [this]() {
      if (!lyrics_) { server_.send(500, "text/plain", "ERR"); return; }
      if (server_.hasArg("style"))  lyrics_->setTransitionStyle((Lyrics::TransitionStyle)server_.arg("style").toInt());
      if (server_.hasArg("speed"))  lyrics_->setTransitionDurationMs((uint16_t)server_.arg("speed").toInt());
      if (server_.hasArg("offset")) lyrics_->setSyncOffsetMs(lyrics_->config().syncOffsetMs + server_.arg("offset").toInt());
      server_.send(200, "text/plain", String("Style=") + lyrics_->transitionStyleName() +
                   " Dur=" + String(lyrics_->config().transitionDurationMs) + "ms");
    });

    server_.on("/api/mode", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      if (rejectIfBusy(false)) return;
      String m = server_.arg("m");
      if (hooks_.onMode) hooks_.onMode(m.c_str());
      server_.send(200, "text/plain", "Mode -> " + m);
    });

    server_.on("/api/emo", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      if (rejectIfBusy(false)) return;
      uint8_t e = (uint8_t)server_.arg("e").toInt();
      if (hooks_.onEmo) hooks_.onEmo(e);
      const char* nm = emotionName((Emotion)(e % EMO_COUNT));
      if (server_.hasArg("j")) {
        char jb[160];
        snprintf(jb, sizeof(jb),
                 "{\"ok\":true,\"msg\":\"Face -> %s\",\"mainKind\":0,\"emo\":%u,\"scene\":0,\"ani\":%u,\"activeAnim\":\"%s\"}",
                 nm, (unsigned)(e % EMO_COUNT), (unsigned)(hooks_.getAnimal ? hooks_.getAnimal() : 0), nm);
        server_.send(200, "application/json", jb);
        return;
      }
      server_.send(200, "text/plain", String("Face -> ") + nm);
    });

    server_.on("/api/scene", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      if (rejectIfBusy(false)) return;
      uint8_t s = (uint8_t)server_.arg("s").toInt();
      if (hooks_.onScene) hooks_.onScene(s);
      const char* nm = sceneName((ActivityScene)(s % SCENE_COUNT));
      if (server_.hasArg("j")) {
        char jb[160];
        snprintf(jb, sizeof(jb),
                 "{\"ok\":true,\"msg\":\"Scene -> %s\",\"mainKind\":1,\"emo\":%u,\"scene\":%u,\"ani\":%u,\"activeAnim\":\"%s\"}",
                 nm, (unsigned)(hooks_.getEmo ? hooks_.getEmo() : 0), (unsigned)(s % SCENE_COUNT),
                 (unsigned)(hooks_.getAnimal ? hooks_.getAnimal() : 0), nm);
        server_.send(200, "application/json", jb);
        return;
      }
      server_.send(200, "text/plain", String("Scene -> ") + nm);
    });

    server_.on("/api/tool", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      if (rejectIfBusy(false)) return;
      String t = server_.arg("t");
      if (hooks_.onTool) hooks_.onTool(t.c_str());
      server_.send(200, "text/plain", "Tool -> " + t);
    });

    server_.on("/api/game", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      if (rejectIfBusy(false)) return;
      bool is2P = (server_.arg("m") == "2p");
      uint8_t id = (uint8_t)server_.arg("i").toInt();
      const char* msg = hooks_.onGame ? hooks_.onGame(is2P, id) : "OK";
      server_.send(200, "text/plain", msg);
    });

    server_.on("/api/showcase", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      if (rejectIfBusy(false)) return;
      String a = server_.arg("a");
      const char* msg = hooks_.onShowcase ? hooks_.onShowcase(a.c_str()) : "OK";
      server_.send(200, "text/plain", msg);
    });

    server_.on("/api/tempo", HTTP_GET, [this]() {
      uint16_t bpm = (uint16_t)server_.arg("bpm").toInt();
      if (bpm < 70 || bpm > 190) bpm = 118;
      if (hooks_.onTempo) hooks_.onTempo(bpm);
      server_.send(200, "text/plain", String("Tempo -> ") + String(bpm) + " BPM");
    });

    server_.on("/api/fav", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      if (rejectIfBusy(false)) return;
      uint8_t idx = (uint8_t)server_.arg("i").toInt();
      const char* msg = hooks_.onFav ? hooks_.onFav(idx) : "OK";
      server_.send(200, "text/plain", msg);
    });

    server_.on("/api/power", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      if (rejectIfBusy(false)) return;
      String s = server_.arg("sleep");
      const char* msg = hooks_.onSleep ? hooks_.onSleep(s.c_str()) : "OK";
      server_.send(200, "text/plain", msg);
    });

    server_.on("/api/personality", HTTP_GET, [this]() {
      server_.sendHeader("Connection", "close");
      if (rejectIfBusy(false)) return;
      if (!personality_) { server_.send(500, "text/plain", "ERR"); return; }
      String raw = server_.arg("p");
      raw.trim();
      int32_t parsed = -1;
      if (!parseStrictNonNegInt(raw, parsed) || !PersonalityMod::isValidPersonality(parsed)) {
        server_.send(400, "text/plain", "Invalid personality (valid: 0..3)");
        return;
      }
      personality_->setPersonalityStrict(parsed, millis());
      PersonalityMod::PersonalityType act = personality_->active();
      server_.send(200, "text/plain", String("Personality -> ") + PersonalityMod::personalityName(act));
    });

    server_.on("/api/wifi/retry", HTTP_GET, [this]() {
      if (wifi_) wifi_->startPriorityScanAndConnect();
      server_.send(200, "text/plain", "Wi-Fi priority failover scan started");
    });

    server_.on("/api/battery", HTTP_GET, [this]() {
      if (!battery_) { server_.send(500, "text/plain", "ERR"); return; }
      String p = server_.arg("p");
      p.toLowerCase();
      if      (p == "charge") { battery_->setMockState(BatteryMod::BATT_CHARGING);    if (hooks_.onMode) hooks_.onMode("battery"); }
      else if (p == "full")   { battery_->setMockState(BatteryMod::BATT_FULL);        if (hooks_.onMode) hooks_.onMode("battery"); }
      else if (p == "low")    { battery_->setMockState(BatteryMod::BATT_LOW_WARNING); if (hooks_.onMode) hooks_.onMode("battery"); }
      else if (p == "normal") { battery_->setMockState(BatteryMod::BATT_NORMAL);      if (hooks_.onMode) hooks_.onMode("battery"); }
      else                    { battery_->clearMock();                                if (hooks_.onMode) hooks_.onMode("battery"); }
      server_.send(200, "text/plain", String("Battery Preview -> ") + BatteryMod::stateName(battery_->state()));
    });

    server_.onNotFound([this]() {
      if (handlePhase23Api()) return;
      if (wifi_ && wifi_->isPortalOpen()) {
        server_.sendHeader("Location", "http://192.168.4.1/wifi", true);
        server_.send(302, "text/plain", "");
      } else {
        server_.send(404, "text/plain", "Not found");
      }
    });

    const char* hdrKeys[1] = { "If-None-Match" };
    server_.collectHeaders(hdrKeys, 1);
    server_.enableDelay(false); // Eliminate TCP Nagle + 1ms handleClient delay on ESP32-C3!
    server_.begin();
    started_ = true;
  }

  // Ultra-fast client service (called post-OLED frame so HTTP never stalls 25ms!)
  void handleClientFast() {
    if (started_) server_.handleClient();
  }

  // Non-blocking main loop poll (services local HTTP server & clean mDNS recovery)
  void update() {
    if (!started_) return;

    bool online = (wifi_ && wifi_->isOnline());
    IPAddress curIp = online ? WiFi.localIP() : IPAddress(0, 0, 0, 0);

    // Pause mDNS cleanly on Wi-Fi disconnect or IP change (never recreate WebServer!)
    if (mdnsStarted_ && (!online || curIp == IPAddress(0, 0, 0, 0) || curIp != lastMdnsIp_)) {
      MDNS.end();
      mdnsStarted_       = false;
      lastMdnsIp_        = IPAddress(0, 0, 0, 0);
      mdnsOnlineSinceMs_ = 0;
      Serial.println(F("[WEB] Wi-Fi offline/IP changed -> mDNS paused (HTTP server preserved)"));
    }

    // Start or recover mDNS smoothly after link-up stabilizes (400ms settle)
    if (online && !mdnsStarted_ && curIp != IPAddress(0, 0, 0, 0)) {
      uint32_t now = millis();
      if (mdnsOnlineSinceMs_ == 0) {
        mdnsOnlineSinceMs_ = now;
      } else if (now - mdnsOnlineSinceMs_ >= 400UL) {
        if (MDNS.begin("miniagent")) {
          MDNS.addService("http", "tcp", 80);
          mdnsStarted_ = true;
          lastMdnsIp_  = curIp;
          mdnsRecoveryCount_++;
          Serial.printf("[WEB] Companion ready at http://miniagent.local (IP=%s, init=#%u, heap=%lu, maxBlk=%lu)\n",
                        wifi_->cachedIp(), (unsigned)mdnsRecoveryCount_,
                        (unsigned long)ESP.getFreeHeap(), (unsigned long)ESP.getMaxAllocHeap());
        } else {
          // Retry softly in 3 seconds if mDNS responder was temporarily busy
          mdnsOnlineSinceMs_ = now + 2600UL;
        }
      }
    } else if (!online) {
      mdnsOnlineSinceMs_ = 0;
    }

    server_.handleClient();
  }

  bool     isMdnsRunning() const     { return mdnsStarted_; }
  uint16_t mdnsRecoveryCount() const { return mdnsRecoveryCount_; }

  // Deterministic fixed-buffer /api/status formatter (returns chars needed, tracks max observed)
  int formatStatusJson(char* buf, size_t cap) {
    const char* lTitle  = lyrics_ ? lyrics_->metadata().title : "";
    const char* lArtist = lyrics_ ? lyrics_->metadata().artist : "";
    const char* lStyle  = lyrics_ ? lyrics_->transitionStyleName() : "Morph";
    uint8_t     lCues   = lyrics_ ? lyrics_->cueCount() : 0;
    uint8_t     lIdx    = lyrics_ ? lyrics_->currentSampleIndex() : 0;
    uint8_t     lCnt    = lyrics_ ? lyrics_->playlistCount() : Lyrics::SAMPLE_PLAYLIST_COUNT;
    bool        lAct    = lyrics_ && lyrics_->shouldActivate();
    const char* aAnim   = hooks_.getActiveAnim   ? hooks_.getActiveAnim()   : "Pet";
    const char* gMode   = hooks_.getGameMode     ? hooks_.getGameMode()     : "NONE";
    const char* ppMode  = hooks_.getPingPongMode ? hooks_.getPingPongMode() : "OFF";
    bool        autoC   = hooks_.isAutoCycle     ? hooks_.isAutoCycle()     : true;
    bool        locked  = hooks_.isLocked        ? hooks_.isLocked()        : false;
    bool        qSleep  = hooks_.isQuickSleep    ? hooks_.isQuickSleep()    : false;
    bool        gPaused = hooks_.isGamePaused    ? hooks_.isGamePaused()    : false;
    bool        bleOn   = hooks_.isBleOnline     ? hooks_.isBleOnline()     : false;
    uint16_t    bpm     = hooks_.getTempoBpm     ? hooks_.getTempoBpm()     : 118;

    EvolutionMod::EvolutionSnapshot evo = evolution_ ? evolution_->snapshot() : EvolutionMod::EvolutionSnapshot{};
    PersonalityMod::PersonalityType pAct = personality_ ? personality_->active() : PersonalityMod::PERS_PLAYFUL;
    uint8_t achDone = progression_ ? progression_->unlockedCount() : 0;
    uint8_t msnDone = progression_ ? progression_->missionsCompletedCount() : 0;
    uint8_t bossClr = boss_ ? boss_->snapshot().clearedCount : 0;
    uint8_t thmId   = custom_ ? (uint8_t)custom_->theme() : 0;
    uint8_t accId   = custom_ ? (uint8_t)custom_->accessory() : 0;
    uint8_t eyeId   = custom_ ? (uint8_t)custom_->eyeStyle() : 0;
    uint8_t emoId   = hooks_.getEmo      ? hooks_.getEmo()      : 0;
    uint8_t scId    = hooks_.getScene    ? hooks_.getScene()    : 0;
    uint8_t aniId   = hooks_.getAnimal   ? hooks_.getAnimal()   : 0;
    uint8_t mKind   = hooks_.getMainKind ? hooks_.getMainKind() : 0;
    WifiMod::WifiStatusInfo wi = wifi_ ? wifi_->getInfo() : WifiMod::WifiStatusInfo{};
    const BatteryMod::BatteryTelemetry bt = battery_ ? battery_->telemetry() : BatteryMod::BatteryTelemetry{};
    const char* bSrc = bt.mockActive ? "PREVIEW" : (bt.sensorValid ? "LIVE" : "USB");

    int n = snprintf(buf, cap,
      "{\"activeAnim\":\"%s\",\"gameMode\":\"%s\",\"pingPongMode\":\"%s\",\"paused\":%s,"
      "\"autoCycle\":%s,\"locked\":%s,\"quickSleep\":%s,\"tempoBpm\":%u,"
      "\"presetIdx\":%u,\"playlistCount\":%u,\"title\":\"%s\",\"artist\":\"%s\",\"cues\":%u,\"lyricsActive\":%s,\"style\":\"%s\","
      "\"evoStage\":\"%s\",\"evoStg\":%u,\"evoLvl\":%u,\"evoXp\":%lu,\"evoNext\":%lu,\"evoPct\":%u,"
      "\"pers\":%u,\"persName\":\"%s\",\"ach\":%u,\"achTot\":%u,\"msn\":%u,\"boss\":%u,"
      "\"thm\":%u,\"acc\":%u,\"eye\":%u,\"emo\":%u,\"scene\":%u,\"ani\":%u,\"mainKind\":%u,"
      "\"wifiState\":\"%s\",\"wifiSsid\":\"%s\",\"wifiIp\":\"%s\",\"rssi\":%d,"
      "\"bleConnected\":%s,"
      "\"batteryState\":\"%s\",\"batteryVolts\":%.2f,\"batteryBars\":%u,\"batterySource\":\"%s\","
      "\"freeHeap\":%lu,\"maxBlk\":%lu}",
      aAnim, gMode, ppMode, gPaused ? "true" : "false",
      autoC ? "true" : "false", locked ? "true" : "false", qSleep ? "true" : "false", (unsigned)bpm,
      (unsigned)lIdx, (unsigned)lCnt, lTitle, lArtist, (unsigned)lCues, lAct ? "true" : "false", lStyle,
      EvolutionMod::stageName(evo.stage), (unsigned)evo.stage, (unsigned)evo.level,
      (unsigned long)evo.xpIntoLevel, (unsigned long)evo.xpForNextLevel, (unsigned)evo.progressPct,
      (unsigned)pAct, PersonalityMod::personalityName(pAct), (unsigned)achDone, (unsigned)ProgressionMod::ACH_COUNT,
      (unsigned)msnDone, (unsigned)bossClr,
      (unsigned)thmId, (unsigned)accId, (unsigned)eyeId, (unsigned)emoId, (unsigned)scId, (unsigned)aniId, (unsigned)mKind,
      WifiMod::stateName(wi.state), wi.activeSsid, wi.ipStr, (int)wi.rssi,
      bleOn ? "true" : "false",
      BatteryMod::stateName(bt.state), (double)bt.filteredVolts, (unsigned)bt.segments, bSrc,
      (unsigned long)ESP.getFreeHeap(), (unsigned long)ESP.getMaxAllocHeap()
    );
    if (n > 0 && (size_t)n > maxJsonLen_) maxJsonLen_ = (size_t)n;
    return n;
  }

  int formatProgressionJson(char* buf, size_t cap) const {
    if (!progression_) {
      return snprintf(buf, cap, "{\"day\":0,\"achDone\":0,\"msnDone\":0,\"ach\":[],\"msn\":[]}");
    }
    return progression_->formatProgressionJson(buf, cap);
  }

  int formatCustomJson(char* buf, size_t cap) const {
    if (!custom_) return snprintf(buf, cap, "{}");
    return custom_->formatCustomizationJson(buf, cap);
  }

  int formatBossJson(char* buf, size_t cap) const {
    if (!boss_) return snprintf(buf, cap, "{}");
    return boss_->formatBossJson(buf, cap);
  }

  int formatWorldJson(char* buf, size_t cap) const {
    if (!world_) return snprintf(buf, cap, "{}");
    return world_->formatWorldJson(buf, cap);
  }

  int formatWorldEventsJson(char* buf, size_t cap) const {
    if (!world_) return snprintf(buf, cap, "{}");
    return world_->formatWorldEventsJson(buf, cap, millis());
  }

  int formatArcadeJson(char* buf, size_t cap) const {
    if (!arcade_) return snprintf(buf, cap, "{}");
    return arcade_->formatArcadeJson(buf, cap, hooks_.getHighScore);
  }

  int formatDiagJson(char* buf, size_t cap) const {
    if (!diag_) return snprintf(buf, cap, "{}");
    return diag_->formatDiagnosticsJson(buf, cap);
  }

  int formatDeskJson(char* buf, size_t cap) const {
    if (!desk_) return snprintf(buf, cap, "{}");
    bool d = false, a = true;
    if (deskStateCb_) deskStateCb_(d, a);
    return desk_->formatSmartDeskJson(buf, cap, d, a);
  }

  size_t maxObservedJsonLen() const { return maxJsonLen_; }

private:
  bool rejectIfBusy(bool allowDuringGame) {
    if (!hooks_.checkRemoteAllowed) return false;
    const char* reason = hooks_.checkRemoteAllowed(allowDuringGame);
    if (reason && reason[0]) {
      server_.send(409, "text/plain", reason);
      return true;
    }
    return false;
  }

  static bool parseStrictNonNegInt(const String& s, int32_t& out) {
    if (s.length() == 0 || s.length() > 6) return false;
    int32_t v = 0;
    for (size_t i = 0; i < s.length(); i++) {
      char c = s[i];
      if (c < '0' || c > '9') return false;
      v = v * 10 + (c - '0');
    }
    out = v;
    return true;
  }

  static int hexNibble(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
    if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
    return -1;
  }

  static uint16_t decodeHexBytes(const String& hex, uint8_t* out, uint16_t maxOut) {
    size_t n = hex.length();
    if (n == 0 || (n & 1U) != 0 || (n / 2U) > maxOut) return 0;
    for (size_t i = 0; i < n; i += 2) {
      int hi = hexNibble(hex[i]), lo = hexNibble(hex[i + 1]);
      if (hi < 0 || lo < 0) return 0;
      out[i / 2] = (uint8_t)((hi << 4) | lo);
    }
    return (uint16_t)(n / 2);
  }

  // Single zero-heap dispatcher for all Phase 15-25 routes (avoids dozens of WebServer::on heap allocations)
  __attribute__((noinline)) bool handlePhase23Api() {
    const String& uri = server_.uri();
    const HTTPMethod m = server_.method();
    const bool isGet  = (m == HTTP_GET);
    const bool isPost = (m == HTTP_POST);

    // Phase 25: Real QR Pairing landing route (GET /pair?t=<token>&lbl=<optional>)
    if (isGet && uri == "/pair") {
      server_.sendHeader("Connection", "close");
      if (!p23_.knowPair) { server_.send(503, "text/plain", "Pairing unavailable"); return true; }
      String tok = server_.arg("t");
      tok.trim();
      String lbl = server_.hasArg("lbl") ? server_.arg("lbl") : "QRPhone";
      uint32_t sid = 0;
      bool ok = (tok.length() > 0) && p23_.knowPair->pairWithToken(tok.c_str(), lbl.c_str(), millis(), &sid);
      char hbuf[512];
      snprintf(hbuf, sizeof(hbuf),
        "<!doctype html><meta name=viewport content='width=device-width,initial-scale=1'>"
        "<body style='font-family:system-ui;background:#090e17;color:#e6f7ff;padding:24px;max-width:420px;margin:auto'>"
        "<h2 style='color:%s'>%s</h2><p>%s</p>"
        "<p><a href='/' style='display:inline-block;padding:10px 16px;background:#00d4ff;color:#05101a;"
        "border-radius:10px;text-decoration:none;font-weight:700'>Open DeskBuddy Companion</a></p></body>",
        ok ? "#4ade80" : "#fb7185",
        ok ? "DeskBuddy Paired!" : "Pairing Link Invalid or Expired",
        ok ? "Your browser is now linked to DeskBuddy (session confirmed)."
           : "This one-time pairing token is invalid, expired, or was already used. Generate a new QR code on DeskBuddy.");
      server_.send(ok ? 200 : 400, "text/html; charset=utf-8", hbuf);
      return true;
    }

    if (!uri.startsWith("/api/")) return false;
    char buf[1024];

    // --- Phase 15: Memory Timeline & Digital Postcards ---
    if (isGet && uri == "/api/timeline") {
      server_.sendHeader("Connection", "close");
      if (!p23_.timeline) { server_.send(503, "application/json", "{\"err\":\"unavail\"}"); return true; }
      int32_t flt = 0, off = 0, lim = 8;
      if (server_.hasArg("flt")) parseStrictNonNegInt(server_.arg("flt"), flt);
      if (server_.hasArg("off")) parseStrictNonNegInt(server_.arg("off"), off);
      if (server_.hasArg("lim")) parseStrictNonNegInt(server_.arg("lim"), lim);
      if (flt >= (int32_t)TimelineMod::FILTER_COUNT) flt = 0;
      p23_.timeline->formatTimelineJson(buf, sizeof(buf), (TimelineMod::MemoryFilter)flt, (uint8_t)off, (uint8_t)lim, true);
      server_.send(200, "application/json", buf);
      return true;
    }
    if (isGet && uri == "/api/postcards") {
      server_.sendHeader("Connection", "close");
      if (!p23_.timeline) { server_.send(503, "application/json", "{\"err\":\"unavail\"}"); return true; }
      int32_t off = 0, lim = 6;
      if (server_.hasArg("off")) parseStrictNonNegInt(server_.arg("off"), off);
      if (server_.hasArg("lim")) parseStrictNonNegInt(server_.arg("lim"), lim);
      p23_.timeline->formatPostcardsJson(buf, 896, (uint8_t)off, (uint8_t)lim);
      server_.send(200, "application/json", buf);
      return true;
    }

    // --- Phase 16: Secret Dimensions ---
    if (isGet && uri == "/api/dimensions") {
      server_.sendHeader("Connection", "close");
      if (!p23_.dims) { server_.send(503, "application/json", "{\"err\":\"unavail\"}"); return true; }
      p23_.dims->formatDimensionsJson(buf, sizeof(buf));
      server_.send(200, "application/json", buf);
      return true;
    }
    if (isPost && uri == "/api/dimensions/act") {
      server_.sendHeader("Connection", "close");
      if (!p23_.dims) { server_.send(503, "application/json", "{\"ok\":false}"); return true; }
      String op = server_.arg("op");
      int32_t id = -1, pt = 0;
      parseStrictNonNegInt(server_.arg("id"), id);
      parseStrictNonNegInt(server_.arg("pt"), pt);
      bool ok = false;
      if      (op == "enter")   ok = p23_.dims->enterDimension(id, millis());
      else if (op == "point")   ok = p23_.dims->inspectDiscoveryPoint(id, (uint8_t)pt, millis());
      else if (op == "special") ok = p23_.dims->performSpecialInteraction(id, millis());
      server_.send(ok ? 200 : 400, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false,\"err\":\"locked_or_invalid\"}");
      return true;
    }

    // --- Phase 17: Alternate Forms & 12 Accessories ---
    if (isGet && uri == "/api/forms") {
      server_.sendHeader("Connection", "close");
      if (!custom_) { server_.send(503, "application/json", "{\"err\":\"unavail\"}"); return true; }
      custom_->formatFormsJson(buf, sizeof(buf));
      server_.send(200, "application/json", buf);
      return true;
    }
    if (isPost && uri == "/api/forms/set") {
      server_.sendHeader("Connection", "close");
      if (!custom_) { server_.send(503, "application/json", "{\"ok\":false}"); return true; }
      if (rejectIfBusy(false)) return true;
      bool ok = false;
      if (server_.hasArg("revert")) {
        ok = custom_->revertForm(millis());
      } else if (server_.hasArg("var")) {
        int32_t v = 0; parseStrictNonNegInt(server_.arg("var"), v);
        custom_->setRareAccessoryVariant(v != 0, millis());
        ok = true;
      } else if (server_.hasArg("f")) {
        int32_t fid = -1; parseStrictNonNegInt(server_.arg("f"), fid);
        ok = custom_->setFormStrict(fid, millis());
      }
      server_.send(ok ? 200 : 400, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false,\"err\":\"locked_or_invalid\"}");
      return true;
    }

    // --- Phase 18: Arcade Challenge Contracts ---
    if (isGet && uri == "/api/contracts") {
      server_.sendHeader("Connection", "close");
      if (!p23_.contracts) { server_.send(503, "application/json", "{\"err\":\"unavail\"}"); return true; }
      p23_.contracts->formatContractsJson(buf, 896);
      server_.send(200, "application/json", buf);
      return true;
    }
    if (isPost && uri == "/api/contracts/refresh") {
      server_.sendHeader("Connection", "close");
      if (!p23_.contracts) { server_.send(503, "application/json", "{\"ok\":false}"); return true; }
      bool ok = p23_.contracts->refreshBoard(millis(), false);
      server_.send(ok ? 200 : 400, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false,\"err\":\"all_active\"}");
      return true;
    }

    // --- Phase 19: Constellation System ---
    if (isGet && uri == "/api/constellation") {
      server_.sendHeader("Connection", "close");
      if (!p23_.constellation) { server_.send(503, "application/json", "{\"err\":\"unavail\"}"); return true; }
      int32_t off = 0, lim = 6;
      if (server_.hasArg("off")) parseStrictNonNegInt(server_.arg("off"), off);
      if (server_.hasArg("lim")) parseStrictNonNegInt(server_.arg("lim"), lim);
      p23_.constellation->formatConstellationJson(buf, 896, (uint8_t)off, (uint8_t)lim);
      server_.send(200, "application/json", buf);
      return true;
    }
    if (isPost && uri == "/api/constellation/branch") {
      server_.sendHeader("Connection", "close");
      if (!p23_.constellation) { server_.send(503, "application/json", "{\"ok\":false}"); return true; }
      int32_t p = -1, v = -1;
      parseStrictNonNegInt(server_.arg("p"), p);
      parseStrictNonNegInt(server_.arg("v"), v);
      bool ok = (p >= 0 && v >= 0) && p23_.constellation->selectBranch((uint8_t)p, (uint8_t)v, millis());
      server_.send(ok ? 200 : 400, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false,\"err\":\"locked_or_invalid\"}");
      return true;
    }
    if (isPost && uri == "/api/constellation/reset") {
      server_.sendHeader("Connection", "close");
      if (!p23_.constellation) { server_.send(503, "application/json", "{\"ok\":false}"); return true; }
      bool ok = p23_.constellation->resetBuild(millis(), false);
      server_.send(ok ? 200 : 400, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false,\"err\":\"cooldown_or_empty\"}");
      return true;
    }

    // --- Phase 20: Highlight Replay ---
    if (isGet && uri == "/api/highlights") {
      server_.sendHeader("Connection", "close");
      if (!p23_.highlights) { server_.send(503, "application/json", "{\"err\":\"unavail\"}"); return true; }
      int8_t tf = -1;
      if (server_.hasArg("t") && server_.arg("t") != "-1") {
        int32_t v = 0; if (parseStrictNonNegInt(server_.arg("t"), v) && v < 8) tf = (int8_t)v;
      }
      int32_t off = 0, lim = 4;
      if (server_.hasArg("off")) parseStrictNonNegInt(server_.arg("off"), off);
      if (server_.hasArg("lim")) parseStrictNonNegInt(server_.arg("lim"), lim);
      p23_.highlights->formatHighlightsJson(buf, 896, tf, (uint8_t)off, (uint8_t)lim);
      server_.send(200, "application/json", buf);
      return true;
    }
    if (isGet && uri == "/api/highlights/item") {
      server_.sendHeader("Connection", "close");
      if (!p23_.highlights) { server_.send(503, "application/json", "{\"ok\":false}"); return true; }
      int32_t id = 0; parseStrictNonNegInt(server_.arg("id"), id);
      p23_.highlights->formatHighlightItemJson(buf, 384, (uint32_t)id);
      server_.send(200, "application/json", buf);
      return true;
    }

    // --- Phase 21: Recovery & Safe Mode ---
    if (isGet && uri == "/api/recovery/status") {
      server_.sendHeader("Connection", "close");
      if (!p23_.recovery) { server_.send(503, "application/json", "{\"err\":\"unavail\"}"); return true; }
      p23_.recovery->formatStatusJson(buf, 512, millis());
      server_.send(200, "application/json", buf);
      return true;
    }
    if (isGet && uri == "/api/recovery/diagnostics") {
      server_.sendHeader("Connection", "close");
      if (!p23_.recovery) { server_.send(503, "application/json", "{\"err\":\"unavail\"}"); return true; }
      if (server_.hasArg("run") && p23_.runRecoveryCheckCb) p23_.runRecoveryCheckCb();
      p23_.recovery->formatDiagnosticsJson(buf, 896);
      server_.send(200, "application/json", buf);
      return true;
    }
    if (isPost && uri == "/api/recovery/stage") {
      server_.sendHeader("Connection", "close");
      if (!p23_.recovery) { server_.send(503, "application/json", "{\"ok\":false}"); return true; }
      String op = server_.arg("op");
      RecoveryMod::RecoveryOpKind k = RecoveryMod::ROP_NONE;
      if      (op == "cfg")    k = RecoveryMod::ROP_RESTORE_SAFE_CFG;
      else if (op == "safe")   k = RecoveryMod::ROP_ENTER_SAFE_MODE;
      else if (op == "normal") k = RecoveryMod::ROP_RESTART_NORMAL;
      uint32_t tok = p23_.recovery->stageOperation(k, millis());
      snprintf(buf, 128, "{\"ok\":%s,\"op\":\"%s\",\"token\":%lu,\"ttlSec\":30}",
               tok ? "true" : "false", RecoveryMod::opKindName(k), (unsigned long)tok);
      server_.send(tok ? 200 : 400, "application/json", buf);
      return true;
    }
    if (isPost && uri == "/api/recovery/confirm") {
      server_.sendHeader("Connection", "close");
      if (!p23_.recovery) { server_.send(503, "application/json", "{\"ok\":false}"); return true; }
      int32_t tok = 0; parseStrictNonNegInt(server_.arg("tok"), tok);
      bool ok = p23_.recovery->confirmOperation((uint32_t)tok, millis(), p23_.restoreCfgCb);
      server_.send(ok ? 200 : 400, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false,\"err\":\"bad_or_expired_token\"}");
      return true;
    }
    if (isPost && uri == "/api/recovery/cancel") {
      server_.sendHeader("Connection", "close");
      if (p23_.recovery) p23_.recovery->cancelPending();
      server_.send(200, "application/json", "{\"ok\":true}");
      return true;
    }

    // --- Phase 22A: Pixel Workshop ---
    if (isGet && uri == "/api/pixel/status") {
      server_.sendHeader("Connection", "close");
      if (!p23_.pixelShop) { server_.send(503, "application/json", "{\"err\":\"unavail\"}"); return true; }
      p23_.pixelShop->formatStatusJson(buf, 512);
      server_.send(200, "application/json", buf);
      return true;
    }
    if (isPost && uri == "/api/pixel/start") {
      server_.sendHeader("Connection", "close");
      if (!p23_.pixelShop) { server_.send(503, "application/json", "{\"ok\":false}"); return true; }
      int32_t slot = 0, prof = 0, w = 128, h = 64, bytes = 1024;
      parseStrictNonNegInt(server_.arg("slot"), slot);
      parseStrictNonNegInt(server_.arg("prof"), prof);
      parseStrictNonNegInt(server_.arg("w"), w);
      parseStrictNonNegInt(server_.arg("h"), h);
      parseStrictNonNegInt(server_.arg("bytes"), bytes);
      uint32_t crc = (uint32_t)strtoul(server_.arg("crc").c_str(), nullptr, 16);
      StudioMod::PixelTransferMeta pm{};
      pm.slot = (uint8_t)slot; pm.profileId = (uint8_t)prof;
      pm.width = (uint16_t)w; pm.height = (uint16_t)h; pm.totalBytes = (uint16_t)bytes;
      pm.expectedCrc = crc;
      StudioMod::sanitizeShortName(pm.name, StudioMod::PX_NAME_MAX, server_.arg("name").c_str(), "Artwork");
      uint32_t xid = 0;
      auto err = p23_.pixelShop->startTransfer(pm, millis(), &xid);
      snprintf(buf, 128, "{\"ok\":%s,\"xferId\":%lu,\"err\":\"%s\"}",
               (err == StudioMod::PX_OK) ? "true" : "false", (unsigned long)xid, StudioMod::pixelErrorName(err));
      server_.send((err == StudioMod::PX_OK) ? 200 : ((err == StudioMod::PX_ERR_BUSY) ? 409 : 400), "application/json", buf);
      return true;
    }
    if (isPost && uri == "/api/pixel/chunk") {
      server_.sendHeader("Connection", "close");
      if (!p23_.pixelShop) { server_.send(503, "application/json", "{\"ok\":false}"); return true; }
      int32_t xid = 0, idx = 0;
      parseStrictNonNegInt(server_.arg("xferId"), xid);
      parseStrictNonNegInt(server_.arg("idx"), idx);
      uint8_t raw[StudioMod::PX_CHUNK_BYTES];
      uint16_t rlen = decodeHexBytes(server_.arg("hex"), raw, StudioMod::PX_CHUNK_BYTES);
      auto err = (rlen == 0) ? StudioMod::PX_ERR_CHUNK_SIZE
                             : p23_.pixelShop->writeChunk((uint32_t)xid, (uint8_t)idx, raw, rlen, millis());
      snprintf(buf, 96, "{\"ok\":%s,\"err\":\"%s\"}",
               (err == StudioMod::PX_OK) ? "true" : "false", StudioMod::pixelErrorName(err));
      server_.send((err == StudioMod::PX_OK) ? 200 : 400, "application/json", buf);
      return true;
    }
    if (isPost && uri == "/api/pixel/complete") {
      server_.sendHeader("Connection", "close");
      if (!p23_.pixelShop) { server_.send(503, "application/json", "{\"ok\":false}"); return true; }
      int32_t xid = 0; parseStrictNonNegInt(server_.arg("xferId"), xid);
      auto err = p23_.pixelShop->completeTransfer((uint32_t)xid, millis());
      snprintf(buf, 96, "{\"ok\":%s,\"err\":\"%s\"}",
               (err == StudioMod::PX_OK) ? "true" : "false", StudioMod::pixelErrorName(err));
      server_.send((err == StudioMod::PX_OK) ? 200 : 400, "application/json", buf);
      return true;
    }
    if (isPost && uri == "/api/pixel/act") {
      server_.sendHeader("Connection", "close");
      if (!p23_.pixelShop) { server_.send(503, "application/json", "{\"ok\":false}"); return true; }
      String op = server_.arg("op");
      int32_t slot = 0; parseStrictNonNegInt(server_.arg("slot"), slot);
      if (op == "cancel") { p23_.pixelShop->cancelTransfer("api"); server_.send(200, "application/json", "{\"ok\":true}"); return true; }
      if (op == "dismiss") { p23_.pixelShop->dismissDisplay(); server_.send(200, "application/json", "{\"ok\":true}"); return true; }
      if (op == "delete") {
        auto err = p23_.pixelShop->deleteSlot((uint8_t)slot);
        server_.send((err == StudioMod::PX_OK) ? 200 : 400, "application/json", (err == StudioMod::PX_OK) ? "{\"ok\":true}" : "{\"ok\":false}");
        return true;
      }
      if (op == "show") {
        if (rejectIfBusy(false)) return true;
        if (p23_.onShowPixelOnPetCb) p23_.onShowPixelOnPetCb();
        auto err = p23_.pixelShop->showSlot((uint8_t)slot, true);
        server_.send((err == StudioMod::PX_OK) ? 200 : 400, "application/json", (err == StudioMod::PX_OK) ? "{\"ok\":true}" : "{\"ok\":false}");
        return true;
      }
      server_.send(400, "application/json", "{\"ok\":false,\"err\":\"bad_op\"}");
      return true;
    }

    // --- Phase 22B: Music Studio ---
    if (isGet && uri == "/api/musicstudio/status") {
      server_.sendHeader("Connection", "close");
      if (!p23_.musicStudio) { server_.send(503, "application/json", "{\"err\":\"unavail\"}"); return true; }
      p23_.musicStudio->formatStatusJson(buf, 512);
      server_.send(200, "application/json", buf);
      return true;
    }
    if (isPost && uri == "/api/musicstudio/act") {
      server_.sendHeader("Connection", "close");
      if (!p23_.musicStudio) { server_.send(503, "application/json", "{\"ok\":false}"); return true; }
      String op = server_.arg("op");
      bool gAct = p23_.isGameplayActiveCb ? p23_.isGameplayActiveCb() : false;
      bool sAct = p23_.isAudioBusyCb ? p23_.isAudioBusyCb() : false;
      bool mut  = p23_.isAudioMutedCb ? p23_.isAudioMutedCb() : false;
      if (op == "stop") { p23_.musicStudio->stop(true); server_.send(200, "application/json", "{\"ok\":true}"); return true; }
      if (op == "play") {
        int32_t idx = 0; bool isCust = server_.hasArg("custom");
        parseStrictNonNegInt(isCust ? server_.arg("custom") : server_.arg("preset"), idx);
        bool ok = isCust ? p23_.musicStudio->playCustom((uint8_t)idx, gAct, sAct, mut, millis())
                         : p23_.musicStudio->playPreset((uint8_t)idx, gAct, sAct, mut, millis());
        server_.send(ok ? 200 : 409, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false,\"err\":\"busy_or_invalid\"}");
        return true;
      }
      if (op == "delete") {
        int32_t s = 0; parseStrictNonNegInt(server_.arg("slot"), s);
        bool ok = p23_.musicStudio->deleteCustom((uint8_t)s);
        server_.send(ok ? 200 : 400, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}");
        return true;
      }
      if (op == "save") {
        int32_t s = 0, bpm = 120;
        parseStrictNonNegInt(server_.arg("slot"), s);
        parseStrictNonNegInt(server_.arg("bpm"), bpm);
        StudioMod::MelodyTrack tr{};
        StudioMod::sanitizeShortName(tr.name, sizeof(tr.name), server_.arg("name").c_str(), "Custom");
        tr.tempoBpm = (uint16_t)bpm;
        String seq = server_.arg("seq");
        int pos = 0;
        while (pos < (int)seq.length() && tr.noteCount < StudioMod::MELODY_MAX_NOTES) {
          int comma = seq.indexOf(',', pos);
          String tok = (comma < 0) ? seq.substring(pos) : seq.substring(pos, comma);
          int c1 = tok.indexOf(':'), c2 = tok.indexOf(':', c1 + 1);
          if (c1 > 0 && c2 > c1) {
            tr.notes[tr.noteCount++] = {
              (uint16_t)tok.substring(0, c1).toInt(),
              (uint8_t)tok.substring(c1 + 1, c2).toInt(),
              (uint8_t)tok.substring(c2 + 1).toInt()
            };
          }
          if (comma < 0) break;
          pos = comma + 1;
        }
        bool ok = p23_.musicStudio->saveCustom((uint8_t)s, tr);
        server_.send(ok ? 200 : 400, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false,\"err\":\"invalid_melody\"}");
        return true;
      }
      server_.send(400, "application/json", "{\"ok\":false}");
      return true;
    }

    // --- Phase 22C & 22D (Phase 25 Enhanced): Companion Mailbox & Mini Calendar ---
    if (isGet && uri == "/api/mailbox") {
      server_.sendHeader("Connection", "close");
      if (!p23_.mailCal) { server_.send(503, "application/json", "{\"err\":\"unavail\"}"); return true; }
      int32_t off = 0, lim = 8;
      if (server_.hasArg("off")) parseStrictNonNegInt(server_.arg("off"), off);
      if (server_.hasArg("lim")) parseStrictNonNegInt(server_.arg("lim"), lim);
      p23_.mailCal->formatMailboxJson(buf, sizeof(buf), (uint8_t)off, (uint8_t)lim);
      server_.send(200, "application/json", buf);
      return true;
    }
    if (isPost && uri == "/api/mailbox/act") {
      server_.sendHeader("Connection", "close");
      if (!p23_.mailCal) { server_.send(503, "application/json", "{\"ok\":false}"); return true; }
      String op = server_.arg("op");
      bool ok = false; uint32_t id = 0;
      if (op == "send") {
        uint32_t sch = (uint32_t)server_.arg("sch").toInt();
        ok = p23_.mailCal->addMessage(server_.arg("from").c_str(), server_.arg("txt").c_str(), sch, millis(), &id);
      } else if (op == "ack" || op == "read") {
        int32_t mid = 0; parseStrictNonNegInt(server_.arg("id"), mid);
        ok = p23_.mailCal->setReadState((uint32_t)mid, true, true);
      } else if (op == "unread") {
        int32_t mid = 0; parseStrictNonNegInt(server_.arg("id"), mid);
        ok = p23_.mailCal->setReadState((uint32_t)mid, false, false);
      } else if (op == "delete") {
        int32_t mid = 0; parseStrictNonNegInt(server_.arg("id"), mid);
        ok = p23_.mailCal->deleteMessage((uint32_t)mid);
      }
      snprintf(buf, 96, "{\"ok\":%s,\"id\":%lu,\"unread\":%u}",
               ok ? "true" : "false", (unsigned long)id, (unsigned)p23_.mailCal->unreadCount());
      server_.send(ok ? 200 : 400, "application/json", buf);
      return true;
    }
    if (isGet && uri == "/api/calendar") {
      server_.sendHeader("Connection", "close");
      if (!p23_.mailCal) { server_.send(503, "application/json", "{\"err\":\"unavail\"}"); return true; }
      int32_t off = 0, lim = 10;
      if (server_.hasArg("off")) parseStrictNonNegInt(server_.arg("off"), off);
      if (server_.hasArg("lim")) parseStrictNonNegInt(server_.arg("lim"), lim);
      p23_.mailCal->formatCalendarJson(buf, sizeof(buf), (uint8_t)off, (uint8_t)lim);
      server_.send(200, "application/json", buf);
      return true;
    }
    if (isPost && uri == "/api/calendar/act") {
      server_.sendHeader("Connection", "close");
      if (!p23_.mailCal) { server_.send(503, "application/json", "{\"ok\":false}"); return true; }
      String op = server_.arg("op");
      bool ok = false; uint32_t id = 0;
      if (op == "add" || op == "edit") {
        int32_t y = 0, mo = 0, d = 0, rem = 1, hr = 255, mn = 0, cid = 0;
        parseStrictNonNegInt(server_.arg("y"), y);
        parseStrictNonNegInt(server_.arg("m"), mo);
        parseStrictNonNegInt(server_.arg("d"), d);
        if (server_.hasArg("rem")) parseStrictNonNegInt(server_.arg("rem"), rem);
        if (server_.hasArg("hr") && server_.arg("hr").length() > 0) parseStrictNonNegInt(server_.arg("hr"), hr);
        if (server_.hasArg("mn") && server_.arg("mn").length() > 0) parseStrictNonNegInt(server_.arg("mn"), mn);
        if (op == "add") {
          ok = p23_.mailCal->addEvent((uint16_t)y, (uint8_t)mo, (uint8_t)d,
                                      server_.arg("t").c_str(), server_.arg("ds").c_str(),
                                      rem != 0, &id, (uint8_t)hr, (uint8_t)mn);
        } else {
          parseStrictNonNegInt(server_.arg("id"), cid);
          id = (uint32_t)cid;
          ok = p23_.mailCal->editEvent((uint32_t)cid, (uint16_t)y, (uint8_t)mo, (uint8_t)d,
                                       server_.arg("t").c_str(), server_.arg("ds").c_str(),
                                       rem != 0, (uint8_t)hr, (uint8_t)mn);
        }
      } else if (op == "complete") {
        int32_t cid = 0, dn = 1;
        parseStrictNonNegInt(server_.arg("id"), cid);
        if (server_.hasArg("done")) parseStrictNonNegInt(server_.arg("done"), dn);
        ok = p23_.mailCal->setCompleted((uint32_t)cid, dn != 0);
      } else if (op == "delete") {
        int32_t cid = 0; parseStrictNonNegInt(server_.arg("id"), cid);
        ok = p23_.mailCal->deleteEvent((uint32_t)cid);
      }
      snprintf(buf, 64, "{\"ok\":%s,\"id\":%lu}", ok ? "true" : "false", (unsigned long)id);
      server_.send(ok ? 200 : 400, "application/json", buf);
      return true;
    }

    // --- Phase 22E & 22F: Knowledge Cards & QR Companion Pairing ---
    if (isGet && uri == "/api/knowledge") {
      server_.sendHeader("Connection", "close");
      if (!p23_.knowPair) { server_.send(503, "application/json", "{\"ok\":false}"); return true; }
      int32_t cid = -1;
      if (server_.hasArg("id")) {
        parseStrictNonNegInt(server_.arg("id"), cid);
      } else {
        int8_t cat = -1;
        if (server_.hasArg("cat") && server_.arg("cat") != "-1") {
          int32_t v = 0; if (parseStrictNonNegInt(server_.arg("cat"), v) && v < 6) cat = (int8_t)v;
        }
        cid = (int32_t)p23_.knowPair->nextRandomCard(cat);
      }
      p23_.knowPair->formatCardJson(buf, 320, cid);
      server_.send(StudioMod::isValidKnowledgeCard(cid) ? 200 : 400, "application/json", buf);
      return true;
    }
    if (isGet && uri == "/api/pair/status") {
      server_.sendHeader("Connection", "close");
      if (!p23_.knowPair) { server_.send(503, "application/json", "{\"err\":\"unavail\"}"); return true; }
      const char* ip = wifi_ ? wifi_->getInfo().ipStr : "";
      int n = p23_.knowPair->formatPairingJson(buf, 512, ip, millis());
      if (n > 1 && buf[n - 1] == '}' && wifi_) {
        snprintf(buf + n - 1, sizeof(buf) - (size_t)(n - 1),
                 ",\"apActive\":%s,\"apSsid\":\"MiniAgent-Setup\",\"apIp\":\"192.168.4.1\","
                 "\"provState\":\"%s\",\"provSsid\":\"%s\",\"provReason\":%u}",
                 wifi_->isPortalOpen() ? "true" : "false",
                 WifiMod::WifiManager::provStateName(wifi_->provState()),
                 wifi_->provSsid(), (unsigned)wifi_->provFailReason());
      }
      server_.send(200, "application/json", buf);
      return true;
    }
    if (isPost && uri == "/api/pair/act") {
      server_.sendHeader("Connection", "close");
      if (!p23_.knowPair) { server_.send(503, "application/json", "{\"ok\":false}"); return true; }
      String op = server_.arg("op");
      if (op == "gen") {
        p23_.knowPair->generateToken(millis());
        const char* ip = wifi_ ? wifi_->getInfo().ipStr : "";
        p23_.knowPair->formatPairingJson(buf, 512, ip, millis());
        server_.send(200, "application/json", buf); return true;
      }
      if (op == "revoke") {
        p23_.knowPair->revoke(server_.arg("all") == "1");
        server_.send(200, "application/json", "{\"ok\":true}"); return true;
      }
      if (op == "verify") {
        uint32_t sid = 0;
        bool ok = p23_.knowPair->pairWithToken(server_.arg("t").c_str(), server_.arg("lbl").c_str(), millis(), &sid);
        snprintf(buf, 64, "{\"ok\":%s,\"sid\":%lu}", ok ? "true" : "false", (unsigned long)sid);
        server_.send(ok ? 200 : 400, "application/json", buf); return true;
      }
      server_.send(400, "application/json", "{\"ok\":false}");
      return true;
    }

    // --- Phase 22G (Phase 25 Enhanced): Desk Command Sequences (strict HTTP 409 Conflict!) ---
    if (isGet && uri == "/api/sequences/status") {
      server_.sendHeader("Connection", "close");
      if (!p23_.deskSeq) { server_.send(503, "application/json", "{\"err\":\"unavail\"}"); return true; }
      p23_.deskSeq->formatStatusJson(buf, sizeof(buf));
      server_.send(200, "application/json", buf);
      return true;
    }
    if (isPost && uri == "/api/sequences/act") {
      server_.sendHeader("Connection", "close");
      if (!p23_.deskSeq) { server_.send(503, "application/json", "{\"ok\":false}"); return true; }
      String op = server_.arg("op");
      int32_t s = 0; parseStrictNonNegInt(server_.arg("slot"), s);
      if (op == "delete") {
        bool ok = p23_.deskSeq->deleteSequence((uint8_t)s);
        server_.send(ok ? 200 : 400, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}");
        return true;
      }
      if (op == "run") {
        const char* why = nullptr;
        auto st = p23_.deskSeq->executeSlot((uint8_t)s, &why);
        const auto& rep = p23_.deskSeq->lastReport();
        const char* cKind = "";
        if (st == StudioMod::SEQ_ERR_CONFLICT_409) {
          cKind = (why && strstr(why, "Game") != nullptr) ? "blocked_gameplay" : "blocked_input";
        }
        snprintf(buf, 224,
                 "{\"ok\":%s,\"status\":\"%s\",\"stepsDone\":%u,\"stepsTot\":%u,\"failStep\":%u,"
                 "\"conflictKind\":\"%s\",\"err\":\"%s\"}",
                 (st == StudioMod::SEQ_OK) ? "true" : "false",
                 StudioMod::seqExecStatusName(st),
                 (unsigned)rep.stepsDone, (unsigned)rep.stepsTotal, (unsigned)rep.failedStep,
                 cKind, (why && why[0]) ? why : StudioMod::seqExecStatusName(st));
        int httpCode = (st == StudioMod::SEQ_OK) ? 200
                     : ((st == StudioMod::SEQ_ERR_CONFLICT_409 || st == StudioMod::SEQ_ERR_DUPLICATE) ? 409 : 400);
        server_.send(httpCode, "application/json", buf);
        return true;
      }
      if (op == "save") {
        StudioMod::DeskSequence sq{};
        StudioMod::sanitizeShortName(sq.name, StudioMod::SEQ_NAME_MAX, server_.arg("name").c_str(), "Routine");
        String steps = server_.arg("steps");
        int pos = 0;
        while (pos < (int)steps.length() && sq.stepCount < StudioMod::SEQ_MAX_STEPS) {
          int comma = steps.indexOf(',', pos);
          String tok = (comma < 0) ? steps.substring(pos) : steps.substring(pos, comma);
          int col = tok.indexOf(':');
          if (col > 0) {
            sq.steps[sq.stepCount++] = {
              (uint8_t)tok.substring(0, col).toInt(),
              (uint8_t)tok.substring(col + 1).toInt()
            };
          }
          if (comma < 0) break;
          pos = comma + 1;
        }
        auto st = p23_.deskSeq->saveSequence((uint8_t)s, sq);
        snprintf(buf, 96, "{\"ok\":%s,\"err\":\"%s\"}",
                 (st == StudioMod::SEQ_OK) ? "true" : "false", StudioMod::seqExecStatusName(st));
        server_.send((st == StudioMod::SEQ_OK) ? 200 : 400, "application/json", buf);
        return true;
      }
      server_.send(400, "application/json", "{\"ok\":false}");
      return true;
    }

    return false;
  }

  Phase23Backends                p23_;

  WebServer                      server_{80};
  Lyrics::LyricsModule*          lyrics_      = nullptr;
  WifiMod::WifiManager*          wifi_        = nullptr;
  BatteryMod::BatteryModule*     battery_     = nullptr;
  EvolutionMod::EvolutionModule*     evolution_   = nullptr;
  PersonalityMod::PersonalityModule* personality_ = nullptr;
  ProgressionMod::ProgressionModule* progression_ = nullptr;
  CustomMod::CustomizationModule*    custom_      = nullptr;
  BossMod::BossModule*               boss_        = nullptr;
  WorldMod::WorldModule*             world_       = nullptr;
  ArcadeMod::ArcadeModule*           arcade_      = nullptr;
  LegacyMod::LegacyModule*           legacy_      = nullptr;
  GhostMod::GhostModule*             ghost_       = nullptr;
  BackupMod::BackupModule*           backup_      = nullptr;
  LifeMod::LifeModule*               life_        = nullptr;
  LifeContextCb                      lifeCtxCb_   = nullptr;
  DiagMod::DiagnosticsModule*        diag_        = nullptr;
  SmartDeskMod::SmartDeskModule*     desk_        = nullptr;
  DeskProfileCb                      deskProfileCb_ = nullptr;
  DeskStateCb                        deskStateCb_   = nullptr;
  Hooks                              hooks_;
  bool                           started_           = false;
  bool                           mdnsStarted_       = false;
  IPAddress                      lastMdnsIp_{0, 0, 0, 0};
  uint32_t                       mdnsOnlineSinceMs_ = 0;
  uint16_t                       mdnsRecoveryCount_ = 0;
  size_t                         maxJsonLen_        = 0;
};
