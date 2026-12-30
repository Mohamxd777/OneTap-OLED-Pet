#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>
#include <stdarg.h>
#include "WorldTypes.h"
#include "WorldStorage.h"
#include "../animals/AnimalSprites.h"
#include "../evolution/EvolutionModule.h"
#include "../personality/PersonalityModule.h"
#include "../progression/ProgressionModule.h"
#include "../boss/BossModule.h"
#include "../input.h"
#include "../sound.h"
#include "../eyes.h"

// ============================================================================
// world/WorldModule.h
// DeskBuddy Evolution Phase 1 — The Living World (5 Connected Interactive Areas)
//
// Reuses existing AnimalSprites.h sprites (ZERO sprite duplication!),
// Evolution stage monuments, Achievement stars, Personality AI memory, and
// physical GPIO4 Touch + GPIO5 Push Button controls (100% offline capable!).
//
// Physical Controls:
//   - Map Hub   : G4 Tap = Next Area | G4 Hold = Enter Area | G5 Short = Menu
//   - Live Area : G4 Tap = Interact w/ Residents (triggers animations & secrets!)
//                 G4 Select-Hold = Travel to next unlocked area
//                 G5 Short or G4 Exit-Hold = Back to World Map Hub
// ============================================================================

namespace WorldMod {

class WorldModule {
public:
  using WorldSecretCb    = void (*)(uint8_t areaIdx, uint8_t totalSecrets, uint32_t nowMs);
  using WorldEventDiscCb = void (*)(uint8_t evtId, uint8_t rarityRaw, uint32_t nowMs);
  using DimClueFn        = uint8_t (*)(uint8_t areaIdx);
  using OpenRiftPortalCb = void (*)();

  void setDiscoveryCallbacks(WorldSecretCb secCb, WorldEventDiscCb evtCb) {
    secretCb_  = secCb;
    evtDiscCb_ = evtCb;
  }

  void setDimensionClueProvider(DimClueFn clueFn, OpenRiftPortalCb portalCb) {
    dimClueFn_   = clueFn;
    openRiftCb_  = portalCb;
  }

  void begin(SoundEngine* sfx,
             EvolutionMod::EvolutionModule* evo,
             PersonalityMod::PersonalityModule* pers,
             ProgressionMod::ProgressionModule* prog,
             BossMod::BossModule* boss) {
    sfx_  = sfx;
    evo_  = evo;
    pers_ = pers;
    prog_ = prog;
    boss_ = boss;
    storage_.load(data_);
    mapCursor_           = data_.currentArea % AREA_COUNT;
    activeEvtId_         = WEVT_NONE;
    activeEvtInteracted_ = false;
    storyMask_           = 0;
    bondLevel_           = 0;
    resonanceRank_       = 0;
    cupsCompleted_       = 0;
    nextEvtMs_           = millis() + 8000UL;
    Serial.printf("[WORLD] Loaded: area='%s' visited=%u/5 secrets=%u/5 evts=%u/%u unlocked=%u/5\n",
                  areaName((WorldAreaId)data_.currentArea),
                  (unsigned)countAreaBits(data_.visitedMask),
                  (unsigned)countAreaBits(data_.discoveryMask),
                  (unsigned)popcount16W(data_.eventDiscoveredMask), (unsigned)WEVT_COUNT,
                  (unsigned)countAreaBits(unlockedMask()));
  }

  void setEventSignals(uint8_t bondLvl, uint8_t resRank, uint16_t cups) {
    bondLevel_     = bondLvl;
    resonanceRank_ = resRank;
    cupsCompleted_ = cups;
  }

  void service(uint32_t nowMs) {
    // 1. Check active temporary World Event expiration (restores original world appearance!)
    // Signed delta guards against stale loop() `nowMs` < fresh `millis()` from HTTP/Serial handlers.
    if (activeEvtId_ < WEVT_COUNT) {
      int32_t durMs = (int32_t)((uint32_t)WORLD_EVENTS[activeEvtId_].durationSec * 1000UL);
      int32_t elMs  = (int32_t)(nowMs - activeEvtStartMs_);
      if (elMs >= durMs) {
        Serial.printf("[WORLD-EVT] Expired: '%s' in %s (area restored)\n",
                      WORLD_EVENTS[activeEvtId_].name, areaName(WORLD_EVENTS[activeEvtId_].area));
        activeEvtId_         = WEVT_NONE;
        activeEvtInteracted_ = false;
        nextEvtMs_           = nowMs + 25000UL;
      }
    } else if ((int32_t)(nowMs - nextEvtMs_) >= 0) {
      rollNewWorldEvent(nowMs, -1);
    }
    storage_.service(nowMs);
  }

  bool flushIfDirty(uint32_t nowMs) { return storage_.flushIfDirty(nowMs); }

  WorldEventContext buildEventContext() const {
    WorldEventContext c;
    c.unlockedAreaMask = unlockedMask();
    c.visitedAreaMask  = data_.visitedMask;
    c.worldSecrets     = countAreaBits(data_.discoveryMask);
    c.storyMask        = storyMask_;
    c.personality      = pers_ ? (uint8_t)pers_->active() : 0;
    c.ascRank          = evo_  ? (uint8_t)evo_->ascension() : 0;
    c.evoPath          = evo_  ? (uint8_t)evo_->path() : 0;
    c.bondLevel        = bondLevel_;
    c.resonanceRank    = resonanceRank_;
    c.bossesCleared    = boss_ ? boss_->snapshot().clearedCount : 0;
    c.cupsCompleted    = cupsCompleted_;
    return c;
  }

  bool rollNewWorldEvent(uint32_t nowMs, int32_t forceId = -1) {
    WorldEventContext c = buildEventContext();
    uint8_t picked = WEVT_NONE;
    if (forceId >= 0 && forceId < (int32_t)WEVT_COUNT) {
      if (!isWorldEventEligible((uint8_t)forceId, c)) return false;
      picked = (uint8_t)forceId;
    } else {
      evtSeed_ = (evtSeed_ * 1103515245UL + 12345UL) ^ nowMs ^ ((uint32_t)data_.eventsExperienced << 8);
      picked = selectWorldEvent(c, data_.eventDiscoveredMask, lastEvtId_, evtSeed_);
    }
    if (picked >= WEVT_COUNT) {
      nextEvtMs_ = nowMs + 30000UL;
      return false;
    }
    activeEvtId_         = picked;
    lastEvtId_           = picked;
    activeEvtStartMs_    = nowMs;
    activeEvtInteracted_ = false;
    // Record in bounded runtime event history ring (zero heap!)
    WorldEventHistoryEntry& h = evtHist_[evtHistHead_];
    h.evtId      = picked;
    h.interacted = false;
    h.atMs       = nowMs;
    evtHistHead_ = (uint8_t)((evtHistHead_ + 1U) % WEVT_HIST_CAP);
    if (evtHistCount_ < WEVT_HIST_CAP) evtHistCount_++;

    Serial.printf("[WORLD-EVT] Active: #%u '%s' [%s/%s] in %s (%us)\n",
                  (unsigned)picked, WORLD_EVENTS[picked].name,
                  worldEventCategoryName(WORLD_EVENTS[picked].category),
                  worldEventRarityName(WORLD_EVENTS[picked].rarity),
                  areaName(WORLD_EVENTS[picked].area),
                  (unsigned)WORLD_EVENTS[picked].durationSec);
    return true;
  }

  void expireActiveEvent(uint32_t nowMs) {
    if (activeEvtId_ < WEVT_COUNT) {
      Serial.printf("[WORLD-EVT] Force-expired: '%s'\n", WORLD_EVENTS[activeEvtId_].name);
      activeEvtId_         = WEVT_NONE;
      activeEvtInteracted_ = false;
      nextEvtMs_           = nowMs + 25000UL;
    }
  }

  uint8_t  activeEventId() const       { return activeEvtId_; }
  uint16_t activeEventRemSec(uint32_t nowMs) const {
    if (activeEvtId_ >= WEVT_COUNT) return 0;
    int32_t durMs = (int32_t)((uint32_t)WORLD_EVENTS[activeEvtId_].durationSec * 1000UL);
    int32_t el    = (int32_t)(nowMs - activeEvtStartMs_);
    if (el < 0) el = 0;
    return (el >= durMs) ? 0 : (uint16_t)(((uint32_t)(durMs - el) + 999UL) / 1000UL);
  }
  uint8_t eventsDiscoveredCount() const { return popcount16W(data_.eventDiscoveredMask); }

  void enterMap() {
    view_      = WVIEW_MAP;
    mapCursor_ = data_.currentArea % AREA_COUNT;
  }

  bool isAreaUnlocked(WorldAreaId id) const {
    if (id == AREA_COZY_MEADOW) return true;
    EvolutionMod::EvolutionStage st = evo_  ? evo_->stage() : EvolutionMod::EVO_BABY;
    uint8_t ach   = prog_ ? prog_->unlockedCount() : 0;
    uint16_t gms  = prog_ ? prog_->rawData().gamesCompleted : 0;
    uint8_t bClr  = boss_ ? boss_->snapshot().clearedCount : 0;

    switch (id) {
      case AREA_PENGUIN_GLACIER: return (ach >= 2) || (st >= EvolutionMod::EVO_BUDDY);
      case AREA_WHISPER_WOODS:   return (ach >= 4) || (st >= EvolutionMod::EVO_BUDDY);
      case AREA_NEON_DJ_PLAZA:   return (bClr >= 1) || (gms >= 5);
      case AREA_STARLIGHT_PEAK:  return (st >= EvolutionMod::EVO_ELITE) || (bClr >= 3);
      default:                   return false;
    }
  }

  uint8_t unlockedMask() const {
    uint8_t m = 0;
    for (uint8_t i = 0; i < AREA_COUNT; i++) {
      if (isAreaUnlocked((WorldAreaId)i)) m |= (1U << i);
    }
    return m;
  }

  bool visitAreaStrict(int32_t rawIdx, uint32_t nowMs) {
    if (!isValidAreaId(rawIdx)) return false;
    WorldAreaId id = (WorldAreaId)rawIdx;
    if (!isAreaUnlocked(id)) return false;

    data_.currentArea = (uint8_t)id;
    data_.visitedMask |= (uint8_t)(1U << (uint8_t)id);
    if (data_.totalVisits < 65535) data_.totalVisits++;
    mapCursor_        = (uint8_t)id;
    view_             = WVIEW_AREA;
    areaEnterMs_      = nowMs;
    areaTaps_         = 0;
    interactUntilMs_  = 0;
    weather_          = (WeatherMood)((nowMs / 15000UL + (uint8_t)id) % 3U);

    storage_.markChanged(data_, nowMs, false);
    if (pers_) pers_->rememberWorldVisit((uint8_t)id, nowMs);
    if (sfx_)  sfx_->play(SFX_MENU_SELECT);
    Serial.printf("[WORLD] Visiting #%u '%s' (weather=%s, visited=%u/5)\n",
                  (unsigned)id, areaName(id), weatherName(weather_),
                  (unsigned)countAreaBits(data_.visitedMask));
    return true;
  }

  // Trigger live character interaction in current area (unlocks hidden secret on 3rd interaction!)
  bool interactCurrentArea(uint32_t nowMs) {
    WorldAreaId id = (WorldAreaId)(data_.currentArea % AREA_COUNT);
    areaTaps_++;
    interactUntilMs_ = nowMs + 1600UL;
    if (data_.totalInteractions < 65535) data_.totalInteractions++;

    // Cycle weather mood subtly every 2 interactions so environment feels alive!
    if ((areaTaps_ % 2U) == 0U) {
      weather_ = (WeatherMood)(((uint8_t)weather_ + 1U) % 3U);
    }

    // Phase 10: Interact with an active Living World Event in this area (exact-once XP!)
    if (activeEvtId_ < WEVT_COUNT && WORLD_EVENTS[activeEvtId_].area == id) {
      const WorldEventDef& ed = WORLD_EVENTS[activeEvtId_];
      uint16_t ebit = (uint16_t)(1U << activeEvtId_);
      evtBannerUntilMs_ = nowMs + 2800UL;
      if (!activeEvtInteracted_) {
        activeEvtInteracted_ = true;
        if (data_.eventsExperienced < 65000U) data_.eventsExperienced++;
        // Mark latest matching history entry as interacted
        if (evtHistCount_ > 0) {
          uint8_t lastSlot = (uint8_t)((evtHistHead_ + WEVT_HIST_CAP - 1U) % WEVT_HIST_CAP);
          if (evtHist_[lastSlot].evtId == activeEvtId_) evtHist_[lastSlot].interacted = true;
        }
      }
      if ((data_.eventDiscoveredMask & ebit) == 0) {
        data_.eventDiscoveredMask |= ebit;
        storage_.markChanged(data_, nowMs, true);
      }
      if ((data_.eventRewardMask & ebit) == 0) {
        data_.eventRewardMask |= ebit; // Exact-once claim BEFORE XP award (anti-farm!)
        storage_.markChanged(data_, nowMs, true);
        if (evo_ && ed.rewardXp > 0) evo_->awardXp(ed.rewardXp, ed.name, nowMs);
        if (evtDiscCb_) evtDiscCb_(activeEvtId_, (uint8_t)ed.rarity, nowMs);
        if (sfx_) sfx_->play(SFX_WIN);
        Serial.printf("[WORLD-EVT] DISCOVERED #%u '%s' [%s] (+%u XP, total=%u/%u)\n",
                      (unsigned)activeEvtId_, ed.name, worldEventRarityName(ed.rarity),
                      (unsigned)ed.rewardXp, (unsigned)popcount16W(data_.eventDiscoveredMask),
                      (unsigned)WEVT_COUNT);
      }
    }

    // Hidden Area Discovery: triggered deterministically on 3rd interaction in an area (100% offline, idempotent!)
    uint8_t bit = (uint8_t)(1U << (uint8_t)id);
    bool newlyDiscovered = false;
    if (areaTaps_ >= 3 && (data_.discoveryMask & bit) == 0) {
      data_.discoveryMask |= bit;
      newlyDiscovered      = true;
      discoveryUntilMs_    = nowMs + 2800UL;
      const WorldAreaDef& def = WORLD_AREAS[(uint8_t)id];
      storage_.markChanged(data_, nowMs, true);
      if (evo_)  evo_->awardXp(def.discoveryXp, "WorldSecret", nowMs);
      if (secretCb_) secretCb_((uint8_t)id, countAreaBits(data_.discoveryMask), nowMs);
      if (pers_) {
        PersonalityMod::PersonalityReaction r = pers_->react(PersonalityMod::PCTX_WORLD_DISCOVERY, nowMs, false);
        pers_->queueHomeReaction(r);
      }
      if (sfx_) sfx_->play(SFX_WIN);
      Serial.printf("[WORLD] DISCOVERED #%u '%s' in '%s' (+%u XP, total=%u/5)\n",
                    (unsigned)id, def.secretName, def.name, (unsigned)def.discoveryXp,
                    (unsigned)countAreaBits(data_.discoveryMask));
    } else {
      // Save interaction counter every 4 interactions to minimize NVS wear
      if ((data_.totalInteractions % 4U) == 0U) storage_.markChanged(data_, nowMs, false);
      if (sfx_) sfx_->play(SFX_HAPPY);
    }
    return newlyDiscovered;
  }

  WorldAreaId currentArea() const { return (WorldAreaId)(data_.currentArea % AREA_COUNT); }
  WorldView   activeView()  const { return view_; }
  WeatherMood weather()     const { return weather_; }
  void        setStoryMask(uint8_t mask) { storyMask_ = mask; }
  uint8_t     storyMask() const { return storyMask_; }

  WorldSnapshot snapshot() const {
    WorldSnapshot s;
    s.currentArea       = currentArea();
    s.unlockedMask      = unlockedMask();
    s.visitedMask       = data_.visitedMask;
    s.discoveryMask     = data_.discoveryMask;
    s.unlockedCount     = countAreaBits(s.unlockedMask);
    s.discoveryCount    = countAreaBits(s.discoveryMask);
    s.totalVisits       = data_.totalVisits;
    s.totalInteractions = data_.totalInteractions;
    s.activeEventId     = activeEvtId_;
    s.eventsDiscovered  = popcount16W(data_.eventDiscoveredMask);
    s.eventDiscMask     = data_.eventDiscoveredMask;
    s.eventsExperienced = data_.eventsExperienced;
    s.dirty             = storage_.isDirty();
    s.nvsWriteCount     = storage_.writeCount();
    return s;
  }

  // Dedicated fixed-buffer JSON for GET /api/world/events (zero heap, verified untruncated!)
  int formatWorldEventsJson(char* buf, size_t cap, uint32_t nowMs) const {
    WorldEventContext ctx = buildEventContext();
    uint16_t eligMask = eligibleWorldEventMask(ctx);
    bool hasAct = (activeEvtId_ < WEVT_COUNT);
    size_t pos = 0;
    auto app = [&](const char* fmt, ...) {
      if (pos >= cap) return;
      va_list ap;
      va_start(ap, fmt);
      int w = vsnprintf(buf + pos, cap - pos, fmt, ap);
      va_end(ap);
      if (w > 0) pos += (size_t)w;
    };

    app("{\"act\":%d,\"actName\":\"%s\",\"actArea\":%d,\"actAreaName\":\"%s\","
        "\"actCat\":\"%s\",\"actRar\":%u,\"actRarName\":\"%s\",\"actRem\":%u,\"actDone\":%s,"
        "\"disc\":%u,\"tot\":%u,\"discMask\":%u,\"eligMask\":%u,\"exp\":%u,\"hist\":[",
        hasAct ? (int)activeEvtId_ : -1,
        hasAct ? WORLD_EVENTS[activeEvtId_].name : "None",
        hasAct ? (int)WORLD_EVENTS[activeEvtId_].area : -1,
        hasAct ? areaName(WORLD_EVENTS[activeEvtId_].area) : "",
        hasAct ? worldEventCategoryName(WORLD_EVENTS[activeEvtId_].category) : "",
        hasAct ? (unsigned)WORLD_EVENTS[activeEvtId_].rarity : 0U,
        hasAct ? worldEventRarityName(WORLD_EVENTS[activeEvtId_].rarity) : "",
        (unsigned)activeEventRemSec(nowMs),
        (hasAct && activeEvtInteracted_) ? "true" : "false",
        (unsigned)popcount16W(data_.eventDiscoveredMask), (unsigned)WEVT_COUNT,
        (unsigned)data_.eventDiscoveredMask, (unsigned)eligMask,
        (unsigned)data_.eventsExperienced);

    for (uint8_t i = 0; i < evtHistCount_; i++) {
      uint8_t slot = (uint8_t)((evtHistHead_ + WEVT_HIST_CAP - 1U - i) % WEVT_HIST_CAP);
      const WorldEventHistoryEntry& h = evtHist_[slot];
      if (h.evtId >= WEVT_COUNT) continue;
      uint32_t ago = (uint32_t)(nowMs - h.atMs) / 1000UL;
      app("%s{\"id\":%u,\"n\":\"%s\",\"a\":\"%s\",\"r\":%u,\"ok\":%u,\"ago\":%lu}",
          (i > 0) ? "," : "", (unsigned)h.evtId, WORLD_EVENTS[h.evtId].name,
          areaName(WORLD_EVENTS[h.evtId].area), (unsigned)WORLD_EVENTS[h.evtId].rarity,
          h.interacted ? 1U : 0U, (unsigned long)ago);
    }
    app("]}");
    return (int)pos;
  }

  // Compact zero-heap fixed-buffer JSON for GET /api/world (verified untruncated!)
  int formatWorldJson(char* buf, size_t cap) const {
    WorldSnapshot s = snapshot();
    const char* trait = pers_ ? PersonalityMod::patternName(pers_->pattern()) : "Balanced";
    uint16_t rareCnt  = pers_ ? pers_->memory().rareCount : 0;
    uint16_t gSes     = pers_ ? pers_->memory().gameSessions : 0;
    uint16_t fSes     = pers_ ? pers_->memory().focusSessions : 0;
    uint16_t cSes     = pers_ ? pers_->memory().cuddleSessions : 0;
    uint8_t  wStrk    = pers_ ? pers_->memory().winStreak : 0;
    uint16_t retCnt   = pers_ ? pers_->memory().returnCount : 0;
    const char* lastG = pers_ ? PersonalityMod::PersonalityModule::shortGameLabel(
                          pers_->memory().lastGameId, (pers_->memory().lastGameFlags & 1U) != 0) : "None";
    const char* lastB = pers_ ? PersonalityMod::PersonalityModule::shortBossLabel(
                          pers_->memory().lastBossId) : "None";
    return snprintf(buf, cap,
      "{\"area\":%u,\"areaName\":\"%s\",\"weather\":\"%s\",\"unlMask\":%u,\"visMask\":%u,\"secMask\":%u,"
      "\"unl\":%u,\"sec\":%u,\"tot\":%u,\"visits\":%u,\"inter\":%u,"
      "\"trait\":\"%s\",\"rare\":%u,\"lastGame\":\"%s\",\"lastBoss\":\"%s\","
      "\"gSes\":%u,\"fSes\":%u,\"cSes\":%u,\"wStrk\":%u,\"ret\":%u}",
      (unsigned)s.currentArea, areaName(s.currentArea), weatherName(weather_),
      (unsigned)s.unlockedMask, (unsigned)s.visitedMask, (unsigned)s.discoveryMask,
      (unsigned)s.unlockedCount, (unsigned)s.discoveryCount, (unsigned)AREA_COUNT,
      (unsigned)s.totalVisits, (unsigned)s.totalInteractions,
      trait, (unsigned)rareCnt, lastG, lastB,
      (unsigned)gSes, (unsigned)fSes, (unsigned)cSes, (unsigned)wStrk, (unsigned)retCnt
    );
  }

  // Main 60 FPS update & render — returns true to exit back to Main Menu
  bool updateAndDraw(Adafruit_SSD1306& oled, const TouchEvents& ev, const ButtonEvents& btn,
                     float dt, uint32_t nowMs) {
    (void)dt;
    if (view_ == WVIEW_MAP) return runMapHub(oled, ev, btn, nowMs);
    runLiveArea(oled, ev, btn, nowMs);
    return false;
  }

  // Animated World Globe icon for Main Menu Carousel (zero heap!)
  static void drawMainMenuIcon(Adafruit_SSD1306& oled, int16_t cx, int16_t cy,
                               uint8_t discoveryCount, uint32_t nowMs) {
    oled.drawCircle(cx, cy, 10, SSD1306_WHITE);
    oled.drawFastHLine(cx - 10, cy, 20, SSD1306_WHITE);
    int16_t rx = 3 + (int16_t)(fabsf(sinf(nowMs * 0.002f)) * 5.0f);
    oled.drawFastVLine(cx, cy - 10, 20, SSD1306_WHITE);
    oled.drawRoundRect(cx - rx, cy - 9, rx * 2, 18, rx, SSD1306_WHITE);
    // Tiny orbiting discovery star when at least 1 secret found!
    if (discoveryCount > 0) {
      float a = nowMs * 0.004f;
      oled.fillCircle(cx + (int16_t)(cosf(a) * 13), cy + (int16_t)(sinf(a) * 13), 1, SSD1306_WHITE);
    }
  }

private:
  // --- 1. CONNECTED 5-NODE WORLD MAP HUB ---
  bool runMapHub(Adafruit_SSD1306& oled, const TouchEvents& ev, const ButtonEvents& btn, uint32_t nowMs) {
    if (ev.exitHold || btn.shortPress) {
      if (sfx_) sfx_->play(SFX_MENU_BACK);
      return true;
    }
    if (ev.tripleTap && openRiftCb_) {
      if (sfx_) sfx_->play(SFX_SURPRISED);
      openRiftCb_();
      return false;
    }
    if (ev.tap) {
      mapCursor_ = (mapCursor_ + 1) % AREA_COUNT;
      if (sfx_) sfx_->play(SFX_MENU_TICK);
    }
    if (ev.selectHold) {
      if (isAreaUnlocked((WorldAreaId)mapCursor_)) {
        visitAreaStrict(mapCursor_, nowMs);
      } else {
        if (sfx_) sfx_->play(SFX_ANNOYED);
      }
    }

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(2, 1);  oled.print(F("LIVING WORLD"));
    oled.setCursor(86, 1); oled.printf("S:%u/5", (unsigned)countAreaBits(data_.discoveryMask));
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    // Connected 5-node map path across the top half (y=15..32)
    static const int16_t NX[AREA_COUNT] = { 16, 40, 64, 88, 112 };
    static const int16_t NY[AREA_COUNT] = { 24, 18, 26, 18, 23  };
    for (uint8_t i = 0; i + 1 < AREA_COUNT; i++) {
      oled.drawLine(NX[i], NY[i], NX[i + 1], NY[i + 1], SSD1306_WHITE);
    }
    for (uint8_t i = 0; i < AREA_COUNT; i++) {
      bool unl = isAreaUnlocked((WorldAreaId)i);
      bool sec = (data_.discoveryMask & (1U << i)) != 0;
      bool sel = (i == mapCursor_);
      if (sel) {
        int16_t pr = ((nowMs / 250) % 2 == 0) ? 6 : 5;
        oled.drawCircle(NX[i], NY[i], pr, SSD1306_WHITE);
      }
      if (unl) oled.fillCircle(NX[i], NY[i], sec ? 3 : 2, SSD1306_WHITE);
      else     oled.drawRect(NX[i] - 2, NY[i] - 2, 5, 5, SSD1306_WHITE);
      // Pulsing Event Beacon above area node hosting an active World Event!
      if (activeEvtId_ < WEVT_COUNT && (uint8_t)WORLD_EVENTS[activeEvtId_].area == i && ((nowMs / 260) & 1) == 0) {
        oled.drawPixel(NX[i], NY[i] - 8, SSD1306_WHITE);
        oled.drawPixel(NX[i] - 1, NY[i] - 7, SSD1306_WHITE);
        oled.drawPixel(NX[i] + 1, NY[i] - 7, SSD1306_WHITE);
      }
      // Subtle dimensional rift anomaly spark under host area nodes (never spoils exact rule!)
      if (dimClueFn_) {
        uint8_t cl = dimClueFn_(i);
        if (cl >= 2 && ((nowMs / 320 + i) & 1) == 0) {
          oled.drawPixel(NX[i], NY[i] + 6, SSD1306_WHITE);
          if (cl >= 3) {
            oled.drawPixel(NX[i] - 2, NY[i] + 6, SSD1306_WHITE);
            oled.drawPixel(NX[i] + 2, NY[i] + 6, SSD1306_WHITE);
          }
        }
      }
    }

    // Selected Area Info Card
    const WorldAreaDef& def = WORLD_AREAS[mapCursor_];
    bool unl = isAreaUnlocked((WorldAreaId)mapCursor_);
    bool sec = (data_.discoveryMask & (1U << mapCursor_)) != 0;
    bool hasEvtHere = (activeEvtId_ < WEVT_COUNT && (uint8_t)WORLD_EVENTS[activeEvtId_].area == mapCursor_);
    oled.drawFastHLine(0, 33, 128, SSD1306_WHITE);
    oled.setCursor(2, 36);
    oled.printf("%u.%s", (unsigned)(mapCursor_ + 1), def.name);
    oled.setCursor(2, 45);
    if (!unl)            oled.printf("Lock: %s", def.unlockHint);
    else if (hasEvtHere) oled.printf("!%s", WORLD_EVENTS[activeEvtId_].name);
    else if (sec)        oled.printf("* %s!", def.secretName);
    else                 oled.print(F("Secret: Tap 3x inside"));

    oled.setCursor(2, 56);
    oled.print(unl ? F("G4:Next HOLD:Visit") : F("G4:Next G5:Menu"));
    oled.display();
    return false;
  }

  // --- 2. LIVE 60 FPS INTERACTIVE LIVING AREA ---
  void runLiveArea(Adafruit_SSD1306& oled, const TouchEvents& ev, const ButtonEvents& btn, uint32_t nowMs) {
    if (ev.exitHold || btn.shortPress) {
      if (sfx_) sfx_->play(SFX_MENU_BACK);
      view_ = WVIEW_MAP;
      return;
    }
    if (ev.tap) {
      interactCurrentArea(nowMs);
    }
    if (ev.selectHold) {
      // Seamless connected travel to next unlocked area!
      for (uint8_t step = 1; step <= AREA_COUNT; step++) {
        uint8_t nxt = (data_.currentArea + step) % AREA_COUNT;
        if (isAreaUnlocked((WorldAreaId)nxt)) {
          visitAreaStrict(nxt, nowMs);
          break;
        }
      }
      return;
    }

    WorldAreaId id     = currentArea();
    bool        acting = ((int32_t)(interactUntilMs_ - nowMs) > 0);
    bool        secHas = (data_.discoveryMask & (1U << (uint8_t)id)) != 0;
    uint8_t     evoSt  = evo_ ? (uint8_t)evo_->stage() : 0;
    uint8_t     achCnt = prog_ ? prog_->unlockedCount() : 0;
    bool        animF  = ((nowMs / 240) & 1) == 0;
    int16_t     hop    = acting ? ((int16_t)(fabsf(sinf(nowMs * 0.025f)) * 5.0f)) : 0;

    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);

    bool hasEvtHere = (activeEvtId_ < WEVT_COUNT && WORLD_EVENTS[activeEvtId_].area == id);

    // Compact Area Header (shows live event notice cleanly without crowding!)
    if ((nowMs - areaEnterMs_ < 2000UL) || acting || ((int32_t)(discoveryUntilMs_ - nowMs) > 0) ||
        ((int32_t)(evtBannerUntilMs_ - nowMs) > 0) || hasEvtHere) {
      oled.setCursor(2, 1);
      if ((int32_t)(discoveryUntilMs_ - nowMs) > 0) {
        oled.printf("FOUND: %s!", WORLD_AREAS[(uint8_t)id].secretName);
      } else if (hasEvtHere) {
        oled.printf("!%s", WORLD_EVENTS[activeEvtId_].name);
      } else {
        oled.printf("%s [%s]", areaName(id), weatherName(weather_));
      }
      oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);
    }

    // Subtle environmental anomaly glint inside Living World host areas when a Secret Dimension hums
    if (dimClueFn_) {
      uint8_t cl = dimClueFn_((uint8_t)id);
      if (cl >= 1 && ((nowMs / (cl >= 2 ? 260 : 520)) & 1) == 0) {
        oled.drawPixel(118, 16, SSD1306_WHITE);
        oled.drawPixel(120, 18, SSD1306_WHITE);
        if (cl >= 2) {
          oled.drawCircle(119, 17, 3, SSD1306_WHITE);
        }
      }
    }

    // Ground horizon
    oled.drawFastHLine(0, 54, 128, SSD1306_WHITE);

    // Environmental Weather Layer (Calm / Breezy / Mystic)
    if (weather_ == WEATHER_BREEZY) {
      for (uint8_t w = 0; w < 4; w++) {
        int16_t wx = (int16_t)((nowMs / 22 + w * 33) % 128);
        int16_t wy = 16 + w * 9;
        oled.drawFastHLine(wx, wy, 7, SSD1306_WHITE);
      }
    } else if (weather_ == WEATHER_MYSTIC) {
      for (uint8_t s = 0; s < 8; s++) {
        int16_t sx = (int16_t)((s * 19 + (nowMs / (35 + s * 5))) % 126);
        int16_t sy = (int16_t)((12 + (nowMs / 45 + s * 11) % 40));
        oled.drawPixel(sx, sy, SSD1306_WHITE);
      }
    }

    // Area-Specific Living Residents, Character Interactions & Story World Evolution!
    bool storyEvolved = ((storyMask_ & (1U << (uint8_t)id)) != 0);
    if (id == AREA_COZY_MEADOW) {
      // DeskBuddy + Cat & Puppy playing together in Cozy Meadow!
      EyeEngine::drawMiniEyes(oled, 64, 24 - hop / 2, nowMs, acting);
      if (storyEvolved) { // Story Ch.1 World Evolution: gentle meadow sparkflies
        if (((nowMs / 280) & 1) == 0) oled.drawPixel(14, 18, SSD1306_WHITE);
        else                          oled.drawPixel(112, 20, SSD1306_WHITE);
      }
      if (evoSt >= 2) { // Elite Crown floating over home meadow!
        oled.drawLine(58, 14, 61, 10, SSD1306_WHITE);
        oled.drawLine(61, 10, 64, 13, SSD1306_WHITE);
        oled.drawLine(64, 13, 67, 10, SSD1306_WHITE);
        oled.drawLine(67, 10, 70, 14, SSD1306_WHITE);
      }
      int16_t cx = 18 + (int16_t)(sinf(nowMs * 0.0018f) * 8.0f);
      int16_t dx = 92 + (int16_t)(cosf(nowMs * 0.0022f) * 8.0f);
      AnimalMod::drawSpriteP(oled, cx, 42 - hop, animF ? AnimalMod::SPR_CAT_A : AnimalMod::SPR_CAT_B, 14, 12, false);
      AnimalMod::drawSpriteP(oled, dx, 42 - hop, animF ? AnimalMod::SPR_DOG_A : AnimalMod::SPR_DOG_B, 15, 12, true);
      if (secHas || acting) { // Golden Butterfly fluttering between them!
        int16_t bx = 64 + (int16_t)(sinf(nowMs * 0.006f) * 20.0f);
        int16_t by = 36 + (int16_t)(cosf(nowMs * 0.009f) * 4.0f);
        oled.drawPixel(bx - 2, by - (animF ? 1 : 0), SSD1306_WHITE);
        oled.drawPixel(bx, by, SSD1306_WHITE);
        oled.drawPixel(bx + 2, by - (animF ? 1 : 0), SSD1306_WHITE);
      }
    } else if (id == AREA_PENGUIN_GLACIER) {
      // Ice peaks + Polar Aurora (when discovered) + 2 Penguins interacting w/ DeskBuddy!
      oled.drawTriangle(4, 54, 18, 30, 32, 54, SSD1306_WHITE);
      oled.drawTriangle(96, 54, 112, 28, 126, 54, SSD1306_WHITE);
      if (secHas || acting || storyEvolved) {
        for (int16_t ax = 16; ax < 112; ax += 4) {
          int16_t ay = 15 + (int16_t)(sinf(ax * 0.09f + nowMs * 0.004f) * 3.0f);
          oled.drawFastVLine(ax, ay, 3, SSD1306_WHITE);
        }
      }
      EyeEngine::drawMiniEyes(oled, 64, 29, nowMs, acting);
      AnimalMod::drawSpriteP(oled, 34, 40 - hop, acting ? AnimalMod::SPR_PENGUIN_WAVE : (animF ? AnimalMod::SPR_PENGUIN_WALK_A : AnimalMod::SPR_PENGUIN_WALK_B), 12, 14, false);
      AnimalMod::drawSpriteP(oled, 80, 40 - hop, acting ? AnimalMod::SPR_PENGUIN_SLIP : (animF ? AnimalMod::SPR_PENGUIN_WALK_B : AnimalMod::SPR_PENGUIN_WALK_A), 12, 14, true);
    } else if (id == AREA_WHISPER_WOODS) {
      // Pine silhouettes + Owl on branch + Fox + Bear waving!
      oled.drawFastHLine(0, 23, 30, SSD1306_WHITE);
      if (storyEvolved) { // Story Ch.3 World Evolution: glowing woodland lantern under branch!
        oled.drawFastVLine(27, 23, 4, SSD1306_WHITE);
        oled.drawRect(25, 27, 5, 5, SSD1306_WHITE);
        if ((nowMs / 240) & 1) oled.drawPixel(27, 29, SSD1306_WHITE);
      }
      AnimalMod::drawSpriteP(oled, 10, 11, (acting || animF) ? AnimalMod::SPR_OWL_OPEN : AnimalMod::SPR_OWL_BLINK, 12, 12, false);
      int16_t fx = 36 + (int16_t)(sinf(nowMs * 0.002f) * 14.0f);
      AnimalMod::drawSpriteP(oled, fx, 42 - hop, animF ? AnimalMod::SPR_FOX_A : AnimalMod::SPR_FOX_B, 14, 12, false);
      AnimalMod::drawSpriteP(oled, 96, 41 - hop, acting ? AnimalMod::SPR_BEAR_WAVE : AnimalMod::SPR_BEAR_A, 14, 13, true);
      if (secHas || acting) { // Firefly Grove glow
        for (uint8_t f = 0; f < 5; f++) {
          int16_t gx = 28 + (int16_t)((f * 21 + (nowMs / 50)) % 76);
          int16_t gy = 25 + (int16_t)(sinf(nowMs * 0.005f + f) * 8.0f);
          oled.fillCircle(gx, gy, ((nowMs / 200 + f) % 2), SSD1306_WHITE);
        }
      }
    } else if (id == AREA_NEON_DJ_PLAZA) {
      // Cyber skyline + pulsing EQ stage + DJ Penguin & Bunny grooving!
      for (uint8_t b = 0; b < 8; b++) {
        int16_t bh = 4 + (int16_t)(fabsf(sinf(nowMs * 0.008f + b * 0.7f)) * (acting ? 14.0f : 9.0f));
        oled.fillRect(6 + b * 15, 54 - bh, 8, bh, SSD1306_WHITE);
      }
      EyeEngine::drawMiniEyes(oled, 64, 22 - hop / 2, nowMs, true);
      AnimalMod::drawSpriteP(oled, 24, 34 - hop, acting ? AnimalMod::SPR_PENGUIN_WAVE : AnimalMod::SPR_PENGUIN_WALK_A, 12, 14, false);
      AnimalMod::drawSpriteP(oled, 92, 34 - hop, animF ? AnimalMod::SPR_RABBIT_HOP : AnimalMod::SPR_RABBIT_SIT, 12, 14, true);
      if (secHas || acting || storyEvolved) { // Secret / Story Ch.4 Stage Spotlight Beams!
        oled.drawLine(0, 12, 64 + (int16_t)(sinf(nowMs * 0.01f) * 30), 53, SSD1306_WHITE);
        oled.drawLine(127, 12, 64 - (int16_t)(sinf(nowMs * 0.01f) * 30), 53, SSD1306_WHITE);
      }
    } else {
      // Starlight Peak Observatory: Achievement stars + Crowned Monument + Penguin & Owl stargazing!
      uint8_t stars = min<uint8_t>(achCnt, 12);
      for (uint8_t s = 0; s < stars; s++) {
        int16_t sx = 10 + (s * 10);
        int16_t sy = 14 + ((s * 7) % 14);
        if (((nowMs / 260 + s) % 3) != 0) oled.drawPixel(sx, sy, SSD1306_WHITE);
      }
      // Shooting Comet Wish when discovered or interacting!
      if (secHas || acting) {
        int16_t cx = (int16_t)((nowMs / 18) % 128);
        oled.drawLine(cx, 16, cx - 10, 20, SSD1306_WHITE);
        oled.fillCircle(cx, 16, 1, SSD1306_WHITE);
      }
      // Central Evolution Monument
      oled.drawRoundRect(54, 32, 20, 22, 3, SSD1306_WHITE);
      EyeEngine::drawMiniEyes(oled, 64, 41, nowMs, acting);
      if (evoSt >= 2 || storyEvolved) {
        oled.fillTriangle(57, 32, 60, 26, 63, 32, SSD1306_WHITE);
        oled.fillTriangle(61, 32, 64, 24, 67, 32, SSD1306_WHITE);
        oled.fillTriangle(65, 32, 68, 26, 71, 32, SSD1306_WHITE);
      }
      if (storyEvolved) { // Story Ch.5 World Evolution: twin orbiting constellation halo!
        float a = nowMs * 0.003f;
        oled.fillCircle(64 + (int16_t)(cosf(a) * 18.0f), 26 + (int16_t)(sinf(a) * 5.0f), 1, SSD1306_WHITE);
        oled.fillCircle(64 - (int16_t)(cosf(a) * 18.0f), 26 - (int16_t)(sinf(a) * 5.0f), 1, SSD1306_WHITE);
      }
      AnimalMod::drawSpriteP(oled, 22, 40 - hop, AnimalMod::SPR_PENGUIN_WAVE, 12, 14, false);
      AnimalMod::drawSpriteP(oled, 94, 42 - hop, animF ? AnimalMod::SPR_OWL_OPEN : AnimalMod::SPR_OWL_BLINK, 12, 12, true);
    }

    // Temporary Phase 10 Dynamic Event Visual Overlay (automatically clears on expiration!)
    if (hasEvtHere) {
      drawWorldEventOverlay(oled, activeEvtId_, nowMs);
    }

    // Interaction heart / emote spark
    if (acting) {
      oled.setCursor(58, 12);
      oled.print(F("<3"));
    }

    oled.setCursor(2, 56);
    oled.print(hasEvtHere ? F("G4:Event HOLD:Next G5") : F("G4:Play HOLD:Next G5:Map"));
    oled.display();
  }

  static void drawWorldEventOverlay(Adafruit_SSD1306& oled, uint8_t evtId, uint32_t nowMs) {
    float t = nowMs * 0.004f;
    switch (evtId) {
      case 0: // Firefly Gathering
      case 8: // Hidden Grove Trail
        for (uint8_t i = 0; i < 6; i++) {
          int16_t fx = (int16_t)((12 + i * 21 + (int16_t)(sinf(t + i) * 8.0f)) & 127);
          int16_t fy = 18 + (int16_t)(cosf(t * 1.3f + i * 1.7f) * 12.0f) + 8;
          oled.fillCircle(fx, constrain(fy, 13, 50), ((nowMs / 190 + i) & 1), SSD1306_WHITE);
        }
        break;
      case 1: // Petal Bloom
        for (uint8_t i = 0; i < 6; i++) {
          int16_t px = (int16_t)((i * 23 + (nowMs / 45)) % 126);
          int16_t py = 12 + (int16_t)((i * 11 + (nowMs / 35)) % 40);
          oled.drawLine(px, py, px + 2, py + 1, SSD1306_WHITE);
        }
        break;
      case 3: // Polar Aurora Wave
        for (int16_t x = 8; x < 120; x += 6) {
          int16_t y = 14 + (int16_t)(sinf(x * 0.08f + t) * 4.0f);
          oled.drawFastVLine(x, y, 5, SSD1306_WHITE);
        }
        break;
      case 5: // Frozen Relic Glint
        if (((nowMs / 200) & 1) == 0) {
          oled.drawFastHLine(60, 48, 9, SSD1306_WHITE);
          oled.drawFastVLine(64, 44, 9, SSD1306_WHITE);
        }
        break;
      case 6: // Mystic Lantern
        oled.drawCircle(64 + (int16_t)(sinf(t) * 6.0f), 20, 4, SSD1306_WHITE);
        oled.fillCircle(64 + (int16_t)(sinf(t) * 6.0f), 20, 1, SSD1306_WHITE);
        break;
      case 9:  // Neon Laser Show
      case 10: // Rhythm Overdrive
      case 11: // Bass Encore Drop
        oled.drawLine(4, 11, 64 + (int16_t)(sinf(t * 2.2f) * 48.0f), 53, SSD1306_WHITE);
        oled.drawLine(123, 11, 64 - (int16_t)(sinf(t * 2.2f) * 48.0f), 53, SSD1306_WHITE);
        break;
      case 12: // Meteor Shower
        for (uint8_t i = 0; i < 3; i++) {
          int16_t mx = (int16_t)(((nowMs / 15) + i * 44) % 140) - 8;
          int16_t my = 12 + i * 8 + (mx / 7);
          if (my < 48) oled.drawLine(mx, my, mx - 8, my - 3, SSD1306_WHITE);
        }
        break;
      case 13: // Twin Constellation
      case 14: // Celestial Convergence
        oled.drawLine(24, 16, 48, 22, SSD1306_WHITE);
        oled.drawLine(48, 22, 80, 22, SSD1306_WHITE);
        oled.drawLine(80, 22, 104, 16, SSD1306_WHITE);
        oled.fillCircle(24, 16, 1, SSD1306_WHITE);
        oled.fillCircle(48, 22, 1, SSD1306_WHITE);
        oled.fillCircle(80, 22, 1, SSD1306_WHITE);
        oled.fillCircle(104, 16, 1, SSD1306_WHITE);
        break;
      default: // Character encounters (2, 4, 7): joyful twin sparkles
        if (((nowMs / 240) & 1) == 0) {
          oled.drawPixel(18, 16, SSD1306_WHITE);
          oled.drawPixel(110, 16, SSD1306_WHITE);
        }
        break;
    }
  }

  SoundEngine*                       sfx_  = nullptr;
  EvolutionMod::EvolutionModule*     evo_  = nullptr;
  PersonalityMod::PersonalityModule* pers_ = nullptr;
  ProgressionMod::ProgressionModule* prog_ = nullptr;
  BossMod::BossModule*               boss_ = nullptr;
  WorldSecretCb                      secretCb_   = nullptr;
  WorldEventDiscCb                   evtDiscCb_  = nullptr;
  DimClueFn                          dimClueFn_  = nullptr;
  OpenRiftPortalCb                   openRiftCb_ = nullptr;
  WorldStorage                       storage_;
  WorldBlob                          data_;

  WorldView   view_                = WVIEW_MAP;
  uint8_t     mapCursor_           = 0;
  uint8_t     storyMask_           = 1;
  uint8_t     bondLevel_           = 0;
  uint8_t     resonanceRank_       = 0;
  uint16_t    cupsCompleted_       = 0;
  WeatherMood weather_             = WEATHER_CALM;
  uint8_t     areaTaps_            = 0;
  uint32_t    areaEnterMs_         = 0;
  uint32_t    interactUntilMs_     = 0;
  uint32_t    discoveryUntilMs_    = 0;
  uint32_t    evtBannerUntilMs_    = 0;
  uint8_t     activeEvtId_         = WEVT_NONE;
  uint8_t     lastEvtId_           = WEVT_NONE;
  bool        activeEvtInteracted_ = false;
  uint32_t    activeEvtStartMs_    = 0;
  uint32_t    nextEvtMs_           = 8000UL;
  uint32_t    evtSeed_             = 0x5A3C19U;
  WorldEventHistoryEntry evtHist_[WEVT_HIST_CAP];
  uint8_t     evtHistHead_         = 0;
  uint8_t     evtHistCount_        = 0;
};

} // namespace WorldMod
