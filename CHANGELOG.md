# Changelog

All notable changes to **OneTap OLED Pet (DeskBuddy)** are documented in this file.

## [2.0.0] - 2026-12-30

**DeskBuddy Evolution Complete (`Phases 15–23`) — Website-First Systems, OLED Load Reduction, Recovery & Safe Mode, LittleFS Creative Studio & Companion Services, and Full WebUI Integration.**

### Added
- **Phase 15 — Memory Timeline & Digital Postcards (`timeline/`):**
  - Bounded 32-slot chronological memory store (permanent milestone preservation + smart rotating eviction) and 12 collectible Digital Postcards stored in isolated `"time_v1"` NVS (checksummed, debounced), wired to existing Evolution, Bond, Boss, World, Arcade, and Achievement callbacks.
- **Phase 16 — Secret Dimensions (`dimensions/`):**
  - 4 hidden realms (*Astral Vault*, *Crystal Echo*, *Clockwork Rift*, *Starforge Sanctum*) in `"dim_v1"` NVS with spoiler-safe `???` masking, 3 discovery points per realm, special realm interactions, and authentic multi-system unlock conditions.
- **Phase 17 — Alternate Forms & Accessories Expansion (`customization/FormsTypes.h`, `FormsStorage.h`):**
  - 6 Alternate Character Forms (*Classic Form*, *Guardian Sentinel*, *Astral Explorer*, *Apex Champion*, *Starlight Dreamer*, *Chrono Phantom*) + 6 new rare unlockable accessories (expanding the original 6 to **12 total accessories**) with rare-variant toggle and `"form_v1"` NVS persistence.
- **Phase 18 — Arcade Challenge Contracts (`contracts/`):**
  - 3-slot dynamic Challenge Contract board across 5 real gameplay objectives (`cnt_v1` NVS) driven directly by existing game-completion callbacks without duplicating game or tournament managers.
- **Phase 19 — Constellation System (`constellation/`):**
  - 12-star connected-milestone DAG (`cst_v1` NVS) with compile/runtime cycle verification, reversible Action/Spirit build branches, and *Apex Polaris* mastery capstone.
- **Phase 20 — Lightweight Highlight Replay & OLED Load Reduction (`highlights/`, `My_mini_agent.ino`):**
  - 16-slot priority-retained 28-byte POD highlight store (`hl_v1` NVS) across 8 real event types for browser HTML5 Canvas replay.
  - **OLED Load Reduction:** Removed heavy dedicated OLED dashboards (`LegacyUI`, `TimelineUI`, `DimensionUI`, `ConstellationUI`, `renderHomeStarlight()`) so Website-First systems never degrade 60 FPS OLED responsiveness.
- **Phase 21 — Recovery & Safe Mode (`recovery/`):**
  - Deliberate `GPIO4 + GPIO5` (≥ 1200 ms) boot Safe Mode entry, automatic 3-boot failure loop guard with 15 s healthy uptime disarm, nonessential module isolation, 8 structured 4-state diagnostic checks (`PASS`/`WARNING`/`FAILURE`/`NOT_CHECKED`), and mandatory two-step confirmation tokens for safe-config recovery (strictly protecting all user progression).
- **Phase 22 — Creative Studio & Companion Services (`studio/`, LittleFS on 896 KB `spiffs` partition):**
  - Mounted `LittleFS` cleanly on the unused `896 KB` `spiffs` partition (`0x310000`) **after** BLE + Wi-Fi initialization (zero large binary images ever stored in 20 KB NVS!).
  - **Pixel Workshop:** `ssd1306_128x64_mono1` 1,024-byte chunked transfer (`8 × 128 B`) with incremental FNV-1a CRC verification and 4 atomic LittleFS artwork slots.
  - **Music Studio:** 7 built-in presets + 4 custom 24-note buzzer melodies (`GPIO3`, non-blocking, active-gameplay & mute safe).
  - **Companion Mailbox & Mini Calendar:** 8-slot inbox + 10-event calendar in LittleFS with reliable-clock guard (honest unsynced status, zero fabricated reminders).
  - **24 Offline Knowledge Cards** (`PROGMEM`, 6 categories) & **Ephemeral QR Companion Pairing** (hardware-RNG 8-char tokens, 5-min TTL, zero Wi-Fi credentials).
  - **Desk Command Sequences:** 4 multi-step local routines enforcing strict HTTP `409 Conflict` under physical input or active gameplay.
- **Phase 23 — Final WebUI Integration, Zero-Heap API Router & Release Prep (`webui/p23.css`, `webui/p23.js`, `webui/index.html`, `webui/build_webui.py`, `web_companion.h`):**
  - Integrated all 12 Website-First systems cleanly inside the immutable 6-section homepage (`#sec-device` → `#sec-character` → `#sec-animations` → `#sec-arcade` → `#sec-studio` → Remaining Features): Arcade Contracts, Alt Forms & 12 Acc, Secret Dimensions + Living Legacy, Interactive SVG Constellation Map + mobile list, Memory Timeline & 12 Digital Postcards, Browser Highlight Replay stage, 7-tab Creative Studio Hub (Pixel Workshop with PNG/JPG/WebP upload, 2:1 mouse+touch cropper, Floyd-Steinberg dither & local browser library; 512×320 PNG Photo Booth; Music Studio; Mailbox; Calendar & Knowledge Cards; Pure-JS QR Pairing; Desk Sequences), and Recovery & Safe Mode controls.
  - Consolidated all 28 Phase 15–22 HTTP routes into a single zero-heap `handlePhase23Api()` dispatcher in `web_companion.h` (reclaiming `+11.5 KB` free heap, `+11.8 KB` contiguous block, `+28.9 KB` min-free watermark, and `12.8 KB` Flash).
  - Expanded CI Regression Lab to **58 invariants** (`scripts/check_invariants.py`) and **18 C++17 logic suites** (`tests/test_logic.cpp`).

### Verified Metrics (`ESP32-C3 SuperMini`, Core `4.0.0`, `huge_app`, `COM12`)
- Flash: `2,152,341 / 3,145,728 B` (`68%` — below `70%` CI gate)
- Static SRAM: `64,872 / 327,680 B` (`19%` — below `25%` CI gate)
- Gzipped PROGMEM WebUI: `72,356 B` (`271,496 B` raw, `0 B` SRAM, 21 sprites)
- LittleFS (`spiffs` partition): `36,864 / 917,504 B` used (`OK`)
- Live Runtime Heap (Wi-Fi STA + mDNS + BLE + LittleFS simultaneous): `32,320 B` free heap, `19,444 B` max contiguous block, `29,160 B` min-free watermark
- 4-Viewport Browser QA (`1280×900`, `1440×900`, `390×844`, `360×800`): `0` console errors, `0` horizontal overflow, immutable homepage order & all Phase 15–22 interactive modules verified.

## [1.8.0] - 2026-12-30

**DeskBuddy Phase 14 (`v2.0-P14`) — Complete WebUI Integration, Cute Scenes Precision Repair & Frontend Optimization.**

### Fixed
- **Cute Scenes Precision Visual Repair (`webui/app.js`, `webui/styles.css`):**
  - Audited every one of the 28 Cute Scenes line-by-line against firmware `eyes.h` and repaired:
    - Disabled canvas bilinear smoothing (`ctx.imageSmoothingEnabled = false`) inside `clearOled()` for razor-sharp 128×64 OLED pixel fidelity without anti-aliased edge halos.
    - Fixed `hideMouth` mismatch (restoring DeskBuddy's mouth across all 10 scenes `19..28`: *Vinyl Scratch*, *Equalizer Wave*, *Laser Pulse*, *Cassette Spin*, *Retro Scope*, *Dancing Robot*, *Neon City*, *Ocean Wave*, *Shooting Stars*, *Retro Game* to match `eyes.h` line 364).
    - Repaired `Night Sleep` (`topLid = 0.85`) and `Zen Meditate` (`topLid = 0.88`) serene half-closed lids, added the missing top headphone headband arc on `DJ Party` (`id = 18`), prevented top-border hat clipping on `Party Confetti` (`id = 15`), framed `Neon City` (`id = 25`) skyline cleanly below DeskBuddy's eyes, and tightened `.thumb-tag` badges so narrow 360px/390px thumbnails never obstruct compositions.
    - Replaced full 50-canvas DOM teardown on refresh with in-place `updateAnimActiveCards()` to eliminate gallery flicker when switching scenes.

### Added
- **Complete Phase 12 & Phase 13 WebUI + Minimal Fixed-Buffer API Integration (`web_companion.h`, `diagnostics/`, `smartdesk/`, `webui/`):**
  - Added fixed-buffer, zero-heap, Device-First guarded endpoints: `GET /api/diag` (`896 B`), `GET /api/diag/run`, `GET /api/desk` (`384 B`), `GET /api/desk/profile?p=0..3`, and `GET /api/desk/media?a=0..5`.
  - Added scoped `.desk-*` (**Smart Desk Mode** — 4 profiles, 6 valid BLE Consumer Control actions, live BLE/Wi-Fi badges, preference tiles) and `.diag-*` (**Hardware Health & Diagnostics** — honest 5-state health badge, 10 real telemetry tiles, 6 self-test pills, bounded error history, zero fabricated percentages) inside Section 6C (`#sec-dj`) while preserving the exact immutable homepage order `1..6` and all prior panels (`#sec-studio`, `#worldEventsPanel`, `#lifePanel`, `#legacyPanel`, `#ascPanel`, `#backupPanel`).
- **Frontend Performance & Communication Hardening (`webui/app.js`):**
  - Background-tab `requestAnimationFrame` & polling pause (`document.hidden`), `4500 ms` `AbortController` fetch timeout, and JSON-signature diff guards (`changedSig`) eliminating redundant DOM rebuilds on unchanged polls.

### Verified Metrics (`ESP32-C3 SuperMini`, Core `4.0.0`, `huge_app`)
- Flash: `1,952,875 / 3,145,728 B` (`62%`)
- Static SRAM: `56,080 / 327,680 B` (`17%`)
- Gzipped PROGMEM WebUI: `52,462 B` (`199,132 B` raw, `0 B` SRAM)
- Runtime Free Heap (Wi-Fi + mDNS + BLE active): `~43.3 KB` (`maxBlk = 29.7 KB`)
- 4-Viewport Browser QA (`1280×900`, `1920×1080`, `390×844`, `360×800`): `0` console errors, `0` horizontal overflow, all `28/28` Cute Scenes & all 6 sections verified.

## [1.7.0] - 2026-12-30

**DeskBuddy Phase 13 (`v2.0-P13`) — Smart Desk Integration (Strictly Firmware-Only).**

### Added
- **Device-First Smart Desk Module (`smartdesk/SmartDeskTypes.h`, `smartdesk/SmartDeskModule.h`, `smartdesk/SmartDeskUI.h`, `smartdesk/SmartDesk.h`):**
  - Strictly firmware-only release: **zero modifications** to any WebUI HTML, CSS, JavaScript, sprite, or PROGMEM frontend asset (postponed to Phase 14).
  - **4 Configurable Desk Profiles** (*Work*, *Study*, *Gaming*, *Relax*) controlling character idle cycling, OLED dimming, Autonomous Life mode & audio restraint, desk reaction captions, and paired quick utility focus — without resetting Evolution, Bond, Achievements, Personality, or Customization.
  - **All 6 Valid BLE Consumer Control HID Media Actions** (*Play/Pause* `0xCD`, *Next* `0xB5`, *Prev* `0xB6`, *Vol+* `0xE9`, *Vol-* `0xEA`, *Mute* `0xE2`) dispatched directly through existing `MusicControllerApp` (Consumer Page `0x0C` ONLY — never Keyboard HID!), with live delivery status (`bool sendMediaKey()` + `commandsSent()`).
  - **Compact 128×64 OLED Smart Desk Hub (`Settings → Smart Desk Mode`)** using existing `GPIO4`/`GPIO5` controls only, displaying active profile, live BLE/Wi-Fi indicators, quick BLE media actions, and direct shortcuts into existing `Pomodoro`, `Desk Clock`, `Stopwatch`, `Music Deck`, and `Arcade Hub` (zero duplicated utilities).
  - **Zero New NVS Namespaces:** Persists checksummed 8-byte `DeskProfileBlob` inside existing `"mini_agent"` Preferences (`desk_v1`) with 5 s write debounce and safe corruption recovery to `Work`.
  - Preserves Device-First physical input priority, HTTP `409 Conflict` active-game/input guard, `WiFi.setTxPower(WIFI_POWER_8_5dBm)`, and simultaneous Wi-Fi + BLE coexistence.
- **CI Regression Lab Expansion (`scripts/check_invariants.py`, `tests/test_logic.cpp` Suite 10):**
  - Directly includes `smartdesk/SmartDeskTypes.h` to verify 4 desk profiles, all 6 distinct Consumer Control HID bitmasks, bounds enforcement, and corrupted-blob recovery.

### Verified Metrics (`ESP32-C3 SuperMini`, Core `4.0.0`, `huge_app`)
- Flash: `1,943,939 / 3,145,728 B` (`61%`)
- Static SRAM: `56,064 / 327,680 B` (`17%`)
- Runtime Free Heap (Wi-Fi + mDNS + BLE active): `~44.4 KB` (`maxBlk = 34.8 KB`)

## [1.6.0] - 2026-12-30

**DeskBuddy Phase 12 (`v2.0-P12`) — Hardware Health & Diagnostics (Strictly Firmware-Only).**

### Added
- **Modular Firmware Diagnostics Engine (`diagnostics/DiagnosticsTypes.h`, `diagnostics/DiagnosticsModule.h`, `diagnostics/DiagnosticsUI.h`, `diagnostics/Diagnostics.h`):**
  - Strictly firmware-only release: **zero modifications** to any WebUI HTML, CSS, JavaScript, sprite, or PROGMEM frontend asset.
  - Non-blocking 2000 ms telemetry sampler (zero background tasks, zero heap churn) monitoring real ESP32-C3 values: free heap, min free heap, max contiguous block, sketch/free Flash KB, uptime, `esp_reset_reason()`, NVS init & live probe status, OLED init & I2C `0x3C`/`0x3D` ACK status, Wi-Fi state/RSSI, BLE state, and existing `BatteryModule` ADC0 raw/filtered readings (honestly reporting `USB/UNCAL` when uncalibrated).
  - **5-State Honest Health Classifier** (`Unknown`, `Healthy`, `Attention`, `Warning`, `Critical`) with verified ESP32-C3 thresholds; never fabricates percentage scores and never reports `Healthy` for untested/unverified subsystems.
  - **Safe Hardware Self-Tests** respecting active gameplay and mute state: OLED I2C ACK + 1.2 s pixel border pattern, passive `GPIO4` Touch & `GPIO5` Push Button validation, non-intrusive `GPIO3` Buzzer chirp, `GPIO0` Battery ADC readout, and `"diag_v1"` NVS probe.
  - **Bounded 8-Entry Error History Ring** (`DIAG_ERR_CAP = 8`) with anti-flooding coalescing (counts consecutive/recent identical events without flooding) and strict privacy (never logs SSIDs or credentials), backed by minimal 10 s debounced `"diag_v1"` NVS boot/error summary counters.
  - **5-Page Compact 128×64 OLED Interface (`Settings → Hardware Diag`)** using existing `GPIO4`/`GPIO5` controls + `diag [status|ui|run|oled|buzzer|batt|nvs|errors|save|clear]` Serial CLI.
- **CI Regression Lab Expansion (`scripts/check_invariants.py`, `tests/test_logic.cpp` Suite 9):**
  - Directly includes `diagnostics/DiagnosticsTypes.h` to verify memory/battery/overall classification, untested-never-healthy rule, 8-slot anti-flooding error log, and `DiagBlob` FNV-1a checksum.

### Verified Metrics (`ESP32-C3 SuperMini`, Core `4.0.0`, `huge_app`)
- Flash: `1,937,349 / 3,145,728 B` (`61%`)
- Static SRAM: `55,968 / 327,680 B` (`17%`)
- Runtime Free Heap (Wi-Fi + mDNS + BLE active): `~44.5 KB` (`maxBlk = 32.8 KB`)

## [1.5.0] - 2026-12-30

**DeskBuddy Phase 11 (`v2.0-P11`) — Identity Studio.**

### Added
- **Identity Studio Layer inside Existing `customization/` Module (`CustomizationTypes.h`, `CustomizationStorage.h`, `CustomizationModule.h`, `CustomizationUI.h` — zero duplicate managers):**
  - **6 Curated Identity Presets** (*Cozy*, *Playful*, *Explorer*, *Champion*, *Dreamer*, *Celestial*) configuring Theme, Accessory, Eye Style, Preferred Expression, Greeting Style, Reaction Intensity, Ambient Effect, Idle Mix, Animation Frequency, and Favorite Idle together — with instant manual override transitioning cleanly to `Custom` so users are never locked into a preset.
  - **12 Structured Expressions** (*Happy Smile*, *Curious Gaze*, *Cozy Sleepy*, *Playful Wink*, *Bright Surprise*, *Focused Lock*, *Proud Shades*, *Meadow Blush*, *Starry Wonder*, *Soulbound Love*, *Ascended Glow*, *Celestial Crown*) reusing existing `Emotion` faces plus lightweight zero-heap visual auras and authentic Evolution / Bond / Achievement / Living World unlocks.
  - **Behavior-Driving Personalization Settings:** 6 **Greeting Styles** (*Warm*, *Cozy*, *Hype*, *Explorer*, *Soulbound*, *Celestial*), 3 **Reaction Intensities** (*Subtle*, *Balanced*, *Expressive* — scaling real tap hold timing & audio energy), 6 live 60 FPS **Ambient Visual Effects** (*None*, *Sparkles*, *Snow Dust*, *Fireflies*, *Pulse Ticks*, *Celestial Aura*), and 8 **Favorite Idle Animations** (*Auto Mix*, *Reading Book*, *Coffee Break*, *Party Confetti*, *Ocean Wave*, *Shooting Stars*, *Retro Game*, *Penguin Winter*).
  - **OLED Identity Preview (`CustomizationUI.h`):** Brief 1.4 s live OLED face preview with `SET: <Label>` confirmation whenever switching Preset or Expression via existing `GPIO4`/`GPIO5` controls.
  - **Lossless `CustomizationBlobV1 → CustomizationBlob` (v2) NVS Migration** in `"cust_v1"` (5 s debounced writes, FNV-1a checksum) + backward-compatible `backup/` restore support for both v1 and v2 customization blobs.
- **Expanded Customization Studio WebUI (`#sec-studio`) & CI Suite 8:**
  - Enhanced `#sec-studio` with `#identitySummaryBar` (6 live chips), **Identity Presets (6)**, **Expressions (12)** with category filter pills, **Effects & Prefs** with live 6-effect canvas previews, plus preserved **Themes (5)**, **Accessories (6)**, **Eye Styles (5)**, and **Animals & Winter (8)** tabs — keeping exact immutable homepage order `1..6` and all 28 fixed Phase 8 Cute Scenes intact.
  - Expanded `/api/custom` (`896 B` fixed buffer, zero truncation) and `/api/custom/set` (`pre`, `expr`, `grt`, `int`, `fx`, `fav`), `cust` Serial CLI, `scripts/check_invariants.py`, and Suite 8 (`testPhase11IdentityStudio`) in `tests/test_logic.cpp`.

### Verified Metrics (`ESP32-C3 SuperMini`, Core `4.0.0`, `huge_app`)
- Flash: `1,926,657 / 3,145,728 B` (`61%`)
- Static SRAM: `55,560 / 327,680 B` (`16%`)
- Runtime Free Heap (Wi-Fi + mDNS + BLE active): `~45.1 KB` (`maxBlk = 32.8 KB`)

## [1.4.0] - 2026-12-30

**DeskBuddy Phase 10 (`v2.0-P10`) — Living World Events.**

### Added
- **Modular Living World Events Engine (`world/WorldTypes.h`, `world/WorldStorage.h`, `world/WorldModule.h`):**
  - Preserves all 5 Living World areas (*Cozy Meadow*, *Penguin Glacier*, *Whisper Woods*, *Neon DJ Plaza*, *Starlight Peak*), all 5 area secrets, Story Chapters, Boss Battles, Museum exhibits, Autonomous Life, Evolution Ascension/Paths, Bond Resonance, and Ghost Rival intact.
  - Introduces **15 area-specific temporary World Events** (3 per area) spanning all 8 categories (*Environmental*, *Encounter*, *Discovery*, *Celebration*, *Rare Visual*, *Story*, *Evolution*, *Bond*) and 5 rarities (*Common*, *Uncommon*, *Rare*, *Epic*, *Legendary*) with fair weighted selection, undiscovered-event boost, Evolution Path / Bond Resonance / Story / Personality affinities, and anti-repeat protection.
  - Temporary OLED map beacons (`!` + pulsing node dot) and lightweight 128×64 area event overlays cleanly disappear on event expiration (with signed rollover-safe `millis()` delta protection against loop/handler clock skew), restoring each realm's natural state.
  - **Lossless `WorldBlobV1 → WorldBlob` (v2) NVS migration** in `"world_v1"` preserving all visited realms, secrets, visits, and interactions; temporary active events are never stored in NVS so expired events cannot corrupt state or be farmed across reboots (`eventRewardMask` exact-once XP protection).
  - Backward-compatible `backup/` export/restore support for `WorldBlob` v2 (with `WorldBlobV1` restore fallback).
- **WebUI, API & CI Regression Lab Expansion:**
  - Added fixed-buffer `GET /api/world/events` (`768 B`, zero truncation) and Device-First guarded `GET /api/world/event/roll` endpoints plus `world evt [json|roll [id]|expire]` Serial CLI.
  - Added scoped `.wevt-*` **Living World Events** panel inside Section 6 (`#sec-world`, between `#worldGrid` and `#lifePanel`), preserving exact immutable homepage order `1..6` and all 28 fixed Phase 8 Cute Scenes.
  - Expanded `scripts/check_invariants.py` (36 invariants) and added Suite 7 (`testPhase10WorldEvents`) to `tests/test_logic.cpp` directly including `world/WorldTypes.h`.

### Verified Metrics (`ESP32-C3 SuperMini`, Core `4.0.0`, `huge_app`)
- Flash: `1,913,155 / 3,145,728 B` (`60%`)
- Static SRAM: `55,496 / 327,680 B` (`16%`)
- Runtime Free Heap (Wi-Fi + mDNS + BLE active): `~45.0 KB` (`maxBlk = 32.8 KB`)

## [1.3.0] - 2026-12-30

**DeskBuddy Phase 9 (`v2.0-P9`) — Autonomous Life Engine.**

### Added
- **Modular Autonomous Life Engine (`life/LifeTypes.h`, `life/LifeModule.h`, `life/Life.h`):**
  - Non-blocking, zero-heap, rollover-safe autonomous state machine (`PAUSED`, `CALM_IDLE`, `ACTIVE`, `COOLDOWN`, `LOW_BATTERY`, `USER_PRIORITY`) with 10 context-aware behaviors (*Curious Look*, *Object Play*, *World Gaze*, *Memory Echo*, *Path Resonance*, *Bond Whisper*, *Rare Greeting*, *Env Spark*, *Arcade Hype*, *Calm Settle*).
  - Reads real device state from existing Personality, Evolution Ascension & Path, Bond Resonance, Living World, Museum, Progression, Arcade, Boss, Ghost Rival, and Battery modules (zero duplicate managers, zero fabricated memories).
  - Non-intrusive safety guarantees: immediate physical `GPIO4`/`GPIO5` interrupt (`onUserInterrupt`), never steals menus or starts games, active-game/boss protection, 2.5× low-battery cooldown throttling, strict buzzer restraint (`>=60s` cooldown, silent in Calm/Quiet/Low-Battery/Late-Night), and high Evolution/Bond adds variety without increasing cadence.
  - Bounded 6-entry circular history ring (`LIFE_HISTORY_CAP = 6`, zero heap) and minimal isolated `"life_cfg"` NVS preference storage (`Lively` / `Calm` / `Paused` + `Quiet Audio`) accessible on OLED Settings (`STATE_SETTINGS_MENU`) and WebUI (`/api/life`, `/api/life/cfg`, `/api/life/nudge`).
- **WebUI & CI Integration:**
  - Scoped `.life-*` **Autonomous Life** panel inside Section 6 (`#sec-world`), preserving immutable homepage order `1..6` and all 28 fixed Phase 8 Cute Scenes.
  - Added Suite 6 (`testPhase9AutonomousLife`) to `tests/test_logic.cpp` directly testing `life/LifeTypes.h` safety guards, cooldown math, personality weighting, anti-repeat, and `uint32_t` rollover safety.

### Verified Metrics (`ESP32-C3 SuperMini`, Core `4.0.0`, `huge_app`)
- Flash: `1,902,319 / 3,145,728 B` (`60%`)
- Static SRAM: `55,408 / 327,680 B` (`16%`)
- Runtime Free Heap (Wi-Fi + mDNS + BLE active): `~45.8 KB` (`maxBlk = 31.7 KB`)

## [1.2.0] - 2026-12-30

**DeskBuddy Phase 8 (`v2.0-P8`) — Evolution Ascension, Bond Resonance & Cute Scenes WebUI Rendering Fix.**

### Fixed
- **Cute Scenes WebUI Animation Rendering Fix (`webui/app.js`, `webui/styles.css`):**
  - Diagnosed and fixed four root causes: `miniEyes()` mutating `ctx.fillStyle` to `#040a10` (making Workout dumbbells, Coffee steam, Gamer D-pad, Rainy raindrops, and Party confetti invisible black-on-black), `Sunny Beach` & `DJ Party` calling `drawDeskBuddyFace()` (`clearOled()`) after drawing props (erasing the sun!), 18/28 scenes omitting DeskBuddy's face/eyes, and 21/28 scenes + all gallery thumbnails frozen statically at `t = 0.5`.
  - Rewrote `drawCuteScene(ctx, id, t, thmId)` to faithfully render all **28 Cute Scenes** matching `eyes.h` (DeskBuddy's full animated eyes + mouth + animated props, active theme color) and added `IntersectionObserver`-throttled live animation for visible gallery cards.

### Added
- **Evolution Ascension & 4 Switchable Evolution Paths (`evolution/`):**
  - 5 milestone-based Ascension ranks beyond `Elite Bot`: **Awakened Form**, **Overclock Form**, **Transcendent Form**, **Celestial Form**, and **Eternal Form**, tracked across 10 non-farmable milestones with exact-once rank XP rewards and real NTP unlock dates.
  - 4 switchable Evolution Paths (**Guardian**, **Explorer**, **Champion**, **Dreamer**) with 10s anti-spam cooldown, zero XP/Evolution reset, 2-view 128×64 OLED Path selector, and `/api/evolution` + `/api/evo/path` endpoints.
  - Lossless `evo_core` `v1 → v2` NVS migration preserving all prior XP, levels, and stages.
- **Bond Resonance, Evo×Bond Synergies & 18-Exhibit Museum (`legacy/`):**
  - 5 Bond Resonance ranks beyond `Legendary Bond` (**Harmonic Link**, **Synchronized**, **Inseparable**, **Eternal Connection**, **Beyond Limits**) driven by 16 unique non-farmable sources (bitmask-deduplicated).
  - 4 rare **Evolution × Bond Synergy** combinations (*Soulbound Awakening*, *Pathfinder Resonance*, *Celestial Harmony*, *Beyond All Limits*).
  - Expanded Living Museum from `14` to `18` exhibits (*Ascension Core*, *Path Crest* with active Path variant, *Resonance Gem*, *Eternal Relic*) with lossless `LegacyBlobV1 → LegacyBlob` (v2) NVS migration and backward-compatible `backup/` restore support.
- **CI Regression Lab Expansion (`tests/test_logic.cpp`):**
  - Directly includes `evolution/EvolutionTypes.h` and `legacy/LegacyTypes.h` to verify Ascension ranks, 10 milestones, path bounds, Bond Resonance, Evo×Bond synergies, and lossless `v1 → v2` migration.

### Verified Metrics (`ESP32-C3 SuperMini`, Core `4.0.0`, `huge_app`)
- Flash: `1,890,405 / 3,145,728 B` (`60%`)
- Static SRAM: `55,016 / 327,680 B` (`16%`)
- Runtime Free Heap (Wi-Fi + mDNS + BLE active): `~46.6 KB` (`maxBlk = 34.8 KB`)

## [1.1.0] - 2026-12-30

**DeskBuddy Evolution Phases 4–7 (`v2.0-P7`)** — Multi-Tier Achievement Mastery, Living Legacy, Personal Ghost Rival, Local Save & Restore Center, and Automated GitHub CI Regression Lab.

### Added
- **Phase 7 — Save & Restore Center + CI Regression Lab (`backup/`, `scripts/check_invariants.py`, `tests/test_logic.cpp`, `.github/workflows/deskbuddy-ci.yml`):**
  - Compact versioned local progression backup format (`DB_BAK v1`, `ESP32C3_V2`) covering 10 progression sections (`evo`, `pers`, `prog`, `cust`, `boss`, `world`, `arc`, `leg`, `ghost`, `hs0..hs10`) while **strictly excluding** `"wifi_cfg"` and `secrets.h`.
  - Double validation (outer FNV-1a 32-bit CRC + per-section exact size/schema version/inner FNV-1a checksum), isolated staging NVS (`bak_stg`), automatic pre-restore Safety Snapshot (`bak_safe`) with rollback on error, and **non-bypassable physical `GPIO4` hold confirmation** on OLED (`STATE_BACKUP_CONFIRM`).
  - Scoped `.bak-*` **Save & Restore Center** inside Section 6 (`#sec-dj`) of the WebUI with explicit `READY` / `AWAITING_CONFIRM` / `IN_PROGRESS` / `COMPLETED` / `REJECTED` states, local file inspection preview, and `webui/build_webui.py --check` sync verification.
  - Automated GitHub Actions CI Regression Lab running hardware pinout/BLE/Wi-Fi/secret-leak invariant checks (`scripts/check_invariants.py`), host-compiled C++17 logic regression tests (`tests/test_logic.cpp`), and full ESP32-C3 Arduino ESP32 Core `4.0.0` `arduino-cli` builds with Flash (≤ 70%) & SRAM (≤ 25%) resource gates.
- **Phase 6 — Personal Ghost Rival (`ghost/`):**
  - Compete against your own personal best across 9 compatible 1P games (2.5s pace curves, Reaction Test lower-ms benchmark, Memory milestone), cleanly excluding Pong/Tennis 1P and isolating modified runs (`MOD_NONE` only), with live OLED HUD and WebUI Ghost Rival tab.
- **Phase 5 — The Living Legacy (`legacy/`):**
  - Persistent 5-level **Bond System** with 5-minute anti-farm cooldown, **Living Museum** (14 collectible exhibits), **5 Living World Story Chapters**, and simplified OLED Achievements screen (detailed 4-tier Mastery lives cleanly in WebUI).
- **Phase 4 — Achievement Mastery System (`progression/`):**
  - 4-tier Bronze → Silver → Gold → Platinum progression across all 14 Achievements (56 total tiers) with lossless `v4 → v5` NVS migration, exact-once tier reward bitmasks, and WebUI Mastery gallery.

### Verified Metrics (`ESP32-C3 SuperMini`, Core `4.0.0`, `huge_app`)
- Flash: `1,869,953 / 3,145,728 B` (`59%`)
- Static SRAM: `54,776 / 327,680 B` (`16%`)
- Runtime Free Heap (Wi-Fi + mDNS + BLE active): `~46.8 KB` (`maxBlk = 34.8 KB`)

## [1.0.0] - 2026-12-29

First complete public milestone release incorporating **DeskBuddy v0.8 → v0.9 → v1.0 (Phases 1–6) → Device-First Architecture → Evolution Phases 1–3 (`v2.0-P3`)**.

### Added
- **Visual-First WebUI Companion (`webui/`, `web_companion.h`):**
  - Complete visual companion redesign with mandatory hierarchy: Device Status Header → Live 128×64 OLED Character Showcase → Animations & Expressions Gallery (50 visual cards) → Visual Arcade Center → Themes & Customization Studio (Preview vs Apply) → Personality & Living World → Progression & Statistics → Lyrics DJ & System.
  - Build pipeline (`webui/build_webui.py`) that extracts all 21 exact 1-bit `PROGMEM` animal sprites from `animals/AnimalSprites.h` and packs the entire UI into a single `26.3 KB` gzipped `PROGMEM` header (`webui/WebUiAssets.h`, `0 B` SRAM).
  - Read-only API metadata additions (`emo`, `scene`, `ani`, `eye`, `evoStg`, `mainKind`, real Personality memory counters, and real 1P/modified high score arrays) while preserving 100% backward compatibility and fixed-buffer zero-truncation guarantees.
- **Arcade Championship, Modifiers & Secret Developer Vault (`arcade/`):**
  - 4 tournament formats (1P 3-Round Cup, 1P 5-Round Grand Prix, 2P 3-Round Versus Cup, 3-Boss Rush Gauntlet) with fair cross-game calibrated scoring and rank titles (`Bronze Cup` → `Arcade King`).
  - 7 game modifiers (`Classic`, `Speed Rush`, `Reverse Ctrl`, `One-Life`, `Random Diff`, `Survival`, `Boss Rush`) with strict game-compatibility bitmasks and separate modified-mode records that keep normal `hs0..hs10` scores intact.
  - Unlockable 5-page non-destructive **Secret Developer Vault** (telemetry, dev note, Easter egg animation, one-time hidden challenge, interactive Dev Core).
- **Living World & Deep Local Personality AI (`world/`, `personality/`):**
  - 5 discoverable world areas (*Cozy Meadow*, *Penguin Glacier*, *Whisper Woods*, *Neon DJ Plaza*, *Starlight Peak*) with animated weather, residents, and 5 hidden secrets.
  - 4 local personalities (`Playful`, `Focused`, `Sleepy`, `Competitive`) with persistent NVS habit memory, behavioral traits, and rarity-tiered reactions.
- **Boss Battles (`boss/`):**
  - 3 multi-phase bosses (*Glitch Bug*, *Frost Golem*, *Mega DJ Bot*) with `GPIO4` Laser Strike, `GPIO5` Plasma Parry, combo tracking, and *Desk Legend* ending.
- **Customization, Animal Animations & Secret Events (`animals/`, `customization/`):**
  - Signature **Penguin Winter Scene** (DeskBuddy wrapped in a woven winter scarf watching penguins play in snowfall) + 7 additional animal pixel-art scenes.
  - 5 Themes, 6 Accessories, 5 Eye Styles, Idle Mix/Frequency controls, and 6 rare local Secret Events.
- **Evolution, Achievements & Daily Missions (`evolution/`, `progression/`):**
  - `Baby Bot → Buddy Bot → Elite Bot` progression with isolated debounced NVS persistence (`evo_v1`, `prog_v1`), 14 Achievements, and 3 Daily Missions.
- **Arcade Expansion & Fun Tools (`games.h`, `games_2p.h`, `apps.h`, `eyes.h`):**
  - Expanded to 11 Solo 1P games (including DJ Beat Drop, Tennis 1P, Memory Sequence), 8 Local 2P Versus games (GPIO4 + GPIO5), 28 Cute Scenes, Pixel Art Gallery, and Tap Tempo BPM.
- **Device-First Architecture & Connectivity Hardening (`wifi/`, `battery/`, `music.h`):**
  - Guaranteed offline physical parity across all features, HTTP `409 Conflict` active-game protection, non-blocking Wi-Fi + BLE coexistence (`WIFI_POWER_8_5dBm`), clean mDNS recovery, and modular LiPo battery subsystem.
- **Credential Hygiene:**
  - Separated local Wi-Fi credentials into gitignored `secrets.h` with safe `secrets.example.h` template.

### Verified Metrics (`ESP32-C3 SuperMini`, Core `4.0.0`, `huge_app`)
- Flash: `1,813,217 / 3,145,728 B` (`57%`)
- Static SRAM: `52,784 / 327,680 B` (`16%`)
- Runtime Free Heap (Wi-Fi + mDNS + BLE active): `~50.1 – 50.5 KB` (`maxBlk = 36.8 KB`)
