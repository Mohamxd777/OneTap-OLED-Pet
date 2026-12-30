# OneTap OLED Pet (DeskBuddy) — ESP32-C3 SuperMini

An ultra-responsive, **60 FPS** interactive OLED desk companion built for the **ESP32-C3 SuperMini** and a **0.96" SSD1306 128×64** display. Designed with a **Device-First** architecture: every single animation, game, boss battle, tournament, world area, customization, and tool is 100% playable offline using only the physical **TTP223 touch sensor (`GPIO4`)** and **push button (`GPIO5`)**, complemented by an optional **Visual-First WebUI Companion** (`http://miniagent.local`) and **BLE HID Media Control**.

---

## Key Features

### Expressive Character, Animals & Customization
- **14 Animated Expressions** (`eyes.h`): Normal, Happy, Love/Cuddle, Annoyed, Angry, Sad, Surprised, Sleepy, Suspicious, Dizzy, Wink, Starry, Cool, Shy — with organic blinking, gaze tracking, and touch/cuddle reactions.
- **28 Procedural Cute Scenes**: Reading, Workout, Coffee, Music Vibe, Night Sleep, Gamer, Hacker, Chef, Pizza, Rainy Cozy, Sunny Beach, Space Rocket, Heartbeat, Zen Meditate, Party, Spooky Ghost, Power Charge, DJ Party, Vinyl Scratch, EQ Wave, Laser Pulse, Cassette Spin, Retro Scope, Dancing Robot, Neon City, Ocean Wave, Shooting Stars, and Retro Game.
- **8 Original Pixel-Art Animal Scenes** (`animals/`): Handcrafted 1-bit `PROGMEM` sprites (Penguin, Cat, Dog, Rabbit, Duck, Fox, Owl, Bear) led by the signature **Penguin Winter Scene** (DeskBuddy wrapped in a woven winter scarf watching penguins slide, slip, and play in snowfall).
- **Customization & Identity Studio** (`customization/`): 6 Curated Identity Presets (`Cozy`, `Playful`, `Explorer`, `Champion`, `Dreamer`, `Celestial`) + custom override, 12 Structured Expressions, 6 Greeting Styles, 3 Reaction Intensities, 6 Ambient Visual Effects, 8 Favorite Idle Animations, 5 Themes, 6 Accessories, 5 Eye Styles, and 6 rare local Secret Events.

### Arcade Center, Boss Battles & Championships
- **11 Solo 1P Games** (`games.h`): Flappy Bird, Chrome Dino, Ping Pong 1P, Snake, Breakout, Space Blaster, Meteor Dodge, Reaction Test, DJ Beat Drop, Tennis 1P, and Memory Sequence (with NVS high scores).
- **8 Local 2P Versus Games** (`games_2p.h`): Reflex Duel, Tug-of-War, Beat Tap, DJ Deck Clash, Ping Pong 2P, Air Hockey, Neon Volley, and Tennis 2P (`P1 = GPIO4 Touch`, `P2 = GPIO5 Button`).
- **3 Multi-Phase Boss Battles** (`boss/`): *Glitch Bug* (60 HP), *Frost Golem* (90 HP), and *Mega DJ Bot* (120 HP) with strike/parry mechanics, combo tracking, and unlockable *Desk Legend* ending.
- **Arcade Championships & Modifiers** (`arcade/`): 1P 3-Round Cup, 1P 5-Round Grand Prix, 2P 3-Round Versus Cup, and 3-Boss Rush Gauntlet with calibrated cross-game scoring, 7 compatible modifiers (`Classic`, `Speed Rush`, `Reverse Ctrl`, `One-Life`, `Random Diff`, `Survival`, `Boss Rush`), separate modified-mode records, and an unlockable 5-page **Secret Developer Vault**.

### Evolution, Bond, Autonomous Life & Living World
- **Evolution Ascension & Paths** (`evolution/`): Earn XP from games, focus sessions, discoveries, and achievements to evolve from **Baby Bot → Buddy Bot → Elite Bot**, then ascend through 5 post-max ranks (**Awakened → Enhanced → Transcendent → Celestial → Eternal**) with 4 specialization paths (`Guardian`, `Explorer`, `Champion`, `Dreamer`).
- **Living Legacy & Bond Resonance** (`legacy/`): 5-level Bond progression extending into **Bond Resonance** tiers, 14-exhibit Living Museum, and 5 interactive Story Chapters.
- **Autonomous Life Engine** (`life/`): Non-blocking, context-aware idle behavior (10 actions driven by Personality, Evolution, Bond, Living World, and Battery) with instant physical-input priority and strict buzzer restraint.
- **4 On-Device Personalities & Memory** (`personality/`): `Playful`, `Focused`, `Sleepy`, and `Competitive` with 100% local NVS memory (recent games/bosses, session streaks, organic behavioral traits, and rarity-tiered reactions — zero cloud dependency).
- **5-Area Living World & Dynamic Events** (`world/`): *Cozy Meadow*, *Penguin Glacier*, *Whisper Woods*, *Neon DJ Plaza*, and *Starlight Peak* with unlockable areas, animated weather, 5 hidden discoveries, and 15 area-specific temporary World Events across 5 rarities.
- **14 Achievements (56 Mastery Tiers) & Daily Missions** (`progression/`): Bronze/Silver/Gold/Platinum mastery tiers across 14 achievements + 3 daily missions stored in isolated NVS namespaces with rate-limited debounced writes.
- **Personal Ghost Rival** (`ghost/`): Compete against your own best pace curves across 9 compatible 1P games with separate Ghost records.

### Audio, Smart Desk, Diagnostics, Connectivity & Utilities
- **Local PROGMEM Lyrics DJ** (`lyrics/`): 8 built-in synced `.lrc` tracks with Arabic RTL glyph shaping + English LTR rendering, smooth Morph/Slide/Fade transitions, BPM sync, and a Circular Audio Visualizer with an animated DJ DeskBuddy.
- **Smart Desk Mode & BLE HID Media Control** (`smartdesk/`, `music.h`): 4 configurable Desk Profiles (`Work`, `Study`, `Gaming`, `Relax`) + all 6 valid BLE Consumer Control HID actions (Play/Pause, Next, Previous, Volume Up, Volume Down, Mute) simultaneously alongside Wi-Fi.
- **Hardware Health & Diagnostics** (`diagnostics/`): Honest 5-state health classifier (`Unknown` / `Healthy` / `Attention` / `Warning` / `Critical`), live heap/Flash/uptime/I2C/Wi-Fi/BLE/ADC telemetry, safe hardware self-tests, and a bounded 8-entry anti-flood error history.
- **Non-Blocking Wi-Fi Manager & Captive Portal** (`wifi/`): Async 2.4 GHz scanning, multi-network NVS failover (`wifi_cfg`), exponential backoff, and an automatic phone-friendly AP portal (`/wifi`) — passwords are never logged or exposed.
- **Visual-First WebUI Companion** (`webui/`, `web_companion.h`): Single-request gzipped `PROGMEM` web app (`http://miniagent.local`, `52.5 KB` gzipped / `0 B` SRAM) featuring a crisp 128×64 OLED canvas mirror, 50 visual animation thumbnails (all 28 Cute Scenes verified against `eyes.h`), Visual Arcade Center, Identity & Customization Studio, Living World Events, Autonomous Life, Evolution Ascension & 56-tier Mastery, Smart Desk Mode, Hardware Diagnostics, Save & Restore Center, and HTTP `409 Conflict` physical-input priority protection.
- **Smart Battery Subsystem** (`battery/`): Filtered ADC LiPo sensing, expressive DJ charging/low-battery OLED animations, and graceful heavy-task pause before critical shutdown.
- **Desk Utilities** (`apps.h`): NTP-synced Desk Clock, Pomodoro 25-min Focus Timer, Stopwatch, Daily Motivational Quotes, and 6 Fun Tools (3D Starfield, Matrix Rain, Breathing Zen, Jukebox EQ, Pixel Art Gallery, Tap Tempo BPM).

---

## Hardware Requirements & Pinout

- **MCU:** ESP32-C3 SuperMini (4 MB Flash)
- **Display:** 0.96" SSD1306 128×64 I2C OLED (`0x3C` / `0x3D`)
- **Primary Input:** TTP223 Capacitive Touch Sensor (active HIGH)
- **Secondary Input:** Tactile Push Button (wired to GND, internal `INPUT_PULLUP`)
- **Audio:** Passive Piezo Buzzer / Mini Speaker
- **Optional Power:** Single-cell 3.7V LiPo + TP4056 charger + 100kΩ / 100kΩ voltage divider

| Component | ESP32-C3 Pin | Notes |
|---|---|---|
| OLED SDA | `GPIO 8` | I2C Data |
| OLED SCL | `GPIO 9` | I2C Clock |
| Touch Sensor (TTP223 I/O) | `GPIO 4` | Active HIGH; P1 in 2P games |
| Push Button (Nav / Back / Media) | `GPIO 5` | Active LOW to GND (`INPUT_PULLUP`); P2 in 2P games |
| Passive Buzzer (+) | `GPIO 3` | PWM / tone SFX |
| Battery Voltage ADC *(optional)* | `GPIO 0` | `ADC1_CH0` via 100k/100k (2.0×) divider; safe fallback on USB |

---

## Software Setup & Flashing

### 1. Prerequisites
- **Arduino IDE 2.x** or **`arduino-cli`**
- **ESP32 Arduino Core:** `esp32:esp32` **v4.0.0** (compatible with ESP32-C3 BLE + Wi-Fi coexistence)
- **Required Arduino Libraries:**
  - `Adafruit GFX Library`
  - `Adafruit SSD1306`
  - `NimBLE-Arduino` (or built-in ESP32 BLE stack as configured by ESP32 Core 4.0.0)
- **Optional (WebUI edits only):** Python 3.8+ (standard library only — zero pip packages required; see `requirements.txt`).

### 2. Configure Local Wi-Fi Credentials (Never Committed)
Copy `secrets.example.h` to `secrets.h` and fill in your local 2.4 GHz Wi-Fi network(s):

```bash
cp secrets.example.h secrets.h
```

`secrets.h` is excluded by `.gitignore`. If omitted, the sketch compiles safely using `secrets.example.h` placeholders and you can configure Wi-Fi from your phone via the built-in `/wifi` AP captive portal.

### 3. Board Settings & Compile / Upload
Use the following exact FQBN / board options (the **Huge APP** partition scheme is required for Wi-Fi + BLE + full modular assets):

- **Board:** `Nologo ESP32C3 Super Mini` (`esp32:esp32:nologo_esp32c3_super_mini`)
- **USB CDC On Boot:** `Enabled` (`CDCOnBoot=cdc`)
- **Partition Scheme:** `Huge APP (3MB No OTA/1MB SPIFFS)` (`PartitionScheme=huge_app`)

```bash
arduino-cli compile --fqbn "esp32:esp32:nologo_esp32c3_super_mini:CDCOnBoot=cdc,PartitionScheme=huge_app" --warnings default .
arduino-cli upload  --fqbn "esp32:esp32:nologo_esp32c3_super_mini:CDCOnBoot=cdc,PartitionScheme=huge_app" -p COM12 .
```

### 4. Rebuilding the Visual WebUI *(Optional)*
The pre-built gzipped header `webui/WebUiAssets.h` is already checked into the repository so Arduino builds work out-of-the-box. After editing `webui/index.html`, `webui/styles.css`, `webui/app.js`, or `animals/AnimalSprites.h`, regenerate `webui/WebUiAssets.h`:

```bash
python webui/build_webui.py
```

---

## Physical Controls & Usage

| Context | `GPIO4` Touch (TTP223) | `GPIO5` Push Button |
|---|---|---|
| **Home Screen** | Tap = Playful reaction · Hold (`520 ms`) = Cuddle · Long Hold (`1.45 s`) = Main Menu | Short Press = BLE Media Remote |
| **Menus & Submenus** | Tap = Next item · Hold (`450 ms`) = Select | Short Press = Back / Return Home |
| **1P Solo Games** | Game action (Flap / Jump / Paddle / Turn / Tap) | Hold (`800 ms`) = Pause / Exit (or Right pad in Memory Seq) |
| **2P Versus Games** | Player 1 control · Hold (`800 ms`) = Exit | Player 2 control · Hold (`800 ms`) = Exit |
| **Boss Battles** | Tap = Laser Strike · Hold (`800 ms`) = Exit | Press = Plasma Parry · Hold (`800 ms`) = Exit |
| **Living World** | Tap = Interact (3× finds area secret) · Hold = Map | Short Press = Back to Map / Menu |
| **BLE Media Remote** | 1× Play/Pause · 2× Next · Hold = Prev · 3× Vol+ · 4× Vol− | Short Press = Exit Media Remote |

---

## WebUI Companion & REST API

Once connected to Wi-Fi, open **`http://miniagent.local`** (or the device IP shown in the Wi-Fi screen / Serial monitor).

- **Homepage Visual Order:** Device Status Header → Live 128×64 Character Showcase → Animations & Expressions Gallery → Visual Arcade Center → Themes & Customization Studio → Personality & Living World → Progression & Statistics → Lyrics DJ, Fun Tools & System.
- **Device-First Priority:** While physical input is active or a protected game is running, non-game remote endpoints return **HTTP `409 Conflict`** so browser clicks never hijack physical gameplay.
- **Core Endpoints:**
  - `GET /` — Gzipped `PROGMEM` visual companion UI (`Content-Encoding: gzip`)
  - `GET /api/status`, `/api/custom`, `/api/arcade`, `/api/boss`, `/api/world`, `/api/world/events`, `/api/life`, `/api/progression`, `/api/desk`, `/api/diag`, `/api/backup/status` — Fixed-buffer JSON telemetry (zero heap churn)
  - `GET /api/emo?e=0..13`, `/api/scene?s=1..28`, `/api/animal?i=0..7`, `/api/mode?m=...` — Live expressions, scenes & modes
  - `GET /api/game?m=1p|2p&i=...`, `/api/game/ctrl?a=pause|resume|restart|exit`, `/api/boss/start?i=0..2` — Arcade & Boss controls
  - `GET /api/arcade/start?f=1..4`, `/api/arcade/mod?m=0..6`, `/api/ghost` — Championships, Modifiers & Ghost Rival
  - `GET /api/custom/set?...`, `/api/personality?p=0..3`, `/api/world/visit?a=0..4`, `/api/world/event/roll`, `/api/sample?i=0..7|nav=next|prev|rand`
  - `GET /api/desk/profile?p=0..3`, `/api/desk/media?a=0..5`, `/api/diag/run` — Smart Desk & Safe Hardware Diagnostics
  - `GET /wifi`, `/api/wifi/*` — Captive portal & network management

---

## Architecture & Resource Budget

```text
My_mini_agent.ino      # Main 60 FPS loop, state machine, Serial CLI, module orchestration
config.h               # Verified GPIO pinout, timing thresholds, secrets include
secrets.example.h      # Safe Wi-Fi credential template (copy to gitignored secrets.h)
eyes.h                 # 14 animated expressions & 28 procedural cute scenes
games.h / games_2p.h   # 11 Solo 1P games & 8 Local 2P Versus games
apps.h                 # Desk Clock, Pomodoro, Stopwatch, Quotes & 6 Fun Tools
music.h / sound.h / input.h  # BLE HID Consumer Control, piezo SFX, non-blocking input
web_companion.h        # Local HTTP server, mDNS recovery, fixed-buffer JSON & 409 guard
webui/                 # Visual-first HTML/CSS/JS source, sprite extractor & gzipped PROGMEM header
animals/               # 21 1-bit PROGMEM animal sprites & 8 scenes (incl. Penguin Winter)
arcade/                # Championships, 7 compatible modifiers & 5-page Secret Developer Vault
backup/                # Local Save & Restore Center (DB_BAK v1, FNV-1a CRC, GPIO4 confirm)
battery/               # Filtered LiPo ADC telemetry, DJ charging/low animations & fail-safes
boss/                  # 3-Boss Arena combat engine & NVS records
customization/         # Identity Studio (6 presets, 12 expressions, ambient FX) + themes/accessories
diagnostics/           # Hardware Health & Diagnostics engine, safe self-tests & 8-slot error log
evolution/             # Baby/Buddy/Elite + 5 Ascension ranks & 4 specialization paths
ghost/                 # Personal Ghost Rival (9 compatible 1P games, 2.5s pace curves)
legacy/                # Living Legacy (5-level Bond + Resonance, 14-exhibit Museum, 5 Story Chapters)
life/                  # Autonomous Life context-aware idle engine (10 behaviors, buzzer restraint)
lyrics/                # Local 8-song PROGMEM LRC parser, Arabic RTL shaper & Circular DJ Visualizer
personality/           # 4 local personalities, NVS habit memory & rarity-tiered reactions
progression/           # 14 4-tier Mastery achievements (56 tiers) & 3 daily missions (v4->v5 NVS)
smartdesk/             # Smart Desk Mode (4 profiles, 6 BLE Consumer Control actions, OLED hub)
wifi/                  # Async 2.4 GHz scanner, multi-SSID NVS failover & AP captive portal
world/                 # 5-area Living World map, weather, secrets & 15 dynamic World Events
scripts/               # CI hardware invariant, asset sync & secret-leak checker (43 checks)
tests/                 # Host-compiled C++17 regression logic test suite (10 suites, 139 tests)
.github/workflows/     # Automated ESP32-C3 Core 4.0.0 CI Regression Lab
```

**Measured ESP32-C3 SuperMini Footprint (`v1.8.0` / `v2.0-P14`):**
- **Flash:** `1,952,875 / 3,145,728 B` (**62%** of `huge_app`)
- **Static SRAM:** `56,080 / 327,680 B` (**17%**)
- **Gzipped PROGMEM WebUI:** `52,462 B` (`199,132 B` raw, `0 B` SRAM)
- **Live Runtime Heap (Wi-Fi STA + mDNS + BLE simultaneous):** `~43.3 KB` free heap, `29.7 KB` max contiguous block
- **Rendering:** Non-blocking 60 FPS OLED loop with zero render-loop heap allocations and zero NVS writes inside render paths.

---

## Save & Restore Center & Automated CI Regression Lab

- **Local Progression Backups:** Export/inspect/validate/stage all 10 progression sections (`DB_BAK v1`, `ESP32C3_V2`) directly from the WebUI **Save & Restore Center** (`#sec-dj`). Wi-Fi credentials (`wifi_cfg`) and `secrets.h` are never exported. Restores require double-checksum validation and **non-bypassable physical `GPIO4` hold confirmation** on the OLED, automatically creating a pre-restore Safety Snapshot (`bak_safe`).
- **Automated CI (`.github/workflows/deskbuddy-ci.yml`):** Every push/PR to `main` runs:
  1. `python3 scripts/check_invariants.py` (43 checks: exact GPIO lock, BLE Consumer Control, `WIFI_POWER_8_5dBm`, Core `4.0.0` pin, `WebUiAssets.h` sync, homepage section invariants, zero secret leaks).
  2. `g++ -std=c++17 -O2 -Wall -Wextra -Werror tests/test_logic.cpp` (10 suites / 139 tests covering Backup codec/CRC, 4-tier achievements & migration, Bond/Legacy, Ghost Rival, Ascension/Resonance, Autonomous Life, World Events, Identity Studio, Hardware Diagnostics, and Smart Desk).
  3. Full `arduino-cli` ESP32-C3 Core `4.0.0` build enforcing Flash ≤ 70% and SRAM ≤ 25%.

---

## Troubleshooting

- **Sketch too big error during compile:** Select `Partition Scheme: Huge APP (3MB No OTA/1MB SPIFFS)` in Arduino IDE or pass `PartitionScheme=huge_app` in the FQBN.
- **Cannot connect to Wi-Fi / change networks without reflashing:** Open **Wi-Fi Setup** on the OLED (or wait for fallback AP) to launch the phone-friendly captive portal at `http://192.168.4.1/wifi`.
- **ESP32-C3 RF / Wi-Fi instability:** Firmware sets `WiFi.setTxPower(WIFI_POWER_8_5dBm)` for reliable SuperMini ceramic antenna & BLE coexistence; do not remove it.
- **WebUI unreachable via `miniagent.local`:** Some Android phones restrict mDNS; use the direct IP displayed in the OLED Wi-Fi screen or Serial monitor (`net status` at `115200` baud).
- **Battery readout hidden in WebUI header:** By design, the header hides battery telemetry when running on USB power without a valid LiPo ADC divider connected to `GPIO 0`. Use the local Battery OLED Preview controls to test charging/low-battery animations.

---

## License

Released for personal, educational, and maker use. Local `PROGMEM` lyric excerpts remain the property of their respective copyright holders and are included strictly for local offline device demonstration.
