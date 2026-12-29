# Changelog

All notable changes to **OneTap OLED Pet (DeskBuddy)** are documented in this file.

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
