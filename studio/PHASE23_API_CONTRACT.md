# Phase 22 (Part H) → Phase 23 Stable Backend & API Contracts

> **Strict Phase 22 Boundary:** No HTTP routes were added to `web_companion.h` and no `webui/*` files were modified in Phase 22. All 7 backend services, storage schemas, validators, and zero-heap bounded JSON formatters are implemented and live-verified on ESP32-C3 (`COM12`) via Serial CLI (`studio ...`). Phase 23 will expose these exact HTTP endpoints and build the browser UI while preserving the immutable visual-first homepage hierarchy.

---

## 1. Storage Architecture & Flash Partition Layout (`huge_app`)
Verified from `esp32:esp32` Core `4.0.0` `huge_app.csv`:
- `nvs` (`0x9000`, `20 KB`): Preserved exclusively for existing compact progression & settings blobs — **ZERO large images or companion messages stored in NVS!**
- `app0` (`0x10000`, `3,145,728 B`): Firmware binary (CI gate ≤ 70%).
- `spiffs` (`0x310000`, `896 KB`): Mounted via `LittleFS.begin(true, "/littlefs", 4, "spiffs")` for all Phase 22 bounded files:
  - `/px/slot_0.pxb` .. `/px/slot_3.pxb` (`4 × 1,056 B` = `4,224 B` max) + `/px/xfer.tmp` (cleaned on complete/cancel/timeout)
  - `/svc/melody.bin` (`MelodyStoreBlob`, 4 custom slots, FNV-1a CRC)
  - `/svc/mail.bin` (`MailboxBlob`, 8 bounded messages, FNV-1a CRC)
  - `/svc/cal.bin` (`CalendarBlob`, 10 bounded events, FNV-1a CRC)
  - `/svc/seq.bin` (`DeskSequenceBlob`, 4 bounded sequences, FNV-1a CRC)

---

## 2. Part A — Pixel Workshop Contracts
- **Active Display Profile:** `id=0`, `code="ssd1306_128x64_mono1"`, `128×64`, `bpp=1`, `colorSupported=false`, `frameBytes=1024`. (No fabricated color/future profiles.)
- **Chunked Transfer Protocol:** `PX_CHUNK_BYTES = 128`, `8` sequential chunks (`0..7`), `15s` timeout, streaming incremental FNV-1a CRC directly to `/px/xfer.tmp` (no full-frame RAM allocation during transfer).
- **Planned Endpoints:**
  - `GET /api/pixel/status` (`buf=512 B`, zero truncation)
  - `POST /api/pixel/start` (`slot=0..3`, `profileId=0`, `w=128`, `h=64`, `bytes=1024`, `crc=<hex>`, `name<=15`) → `{ "ok": true, "xferId": N }` or `400`/`409` (`bad_slot|bad_profile|bad_dims|oversized|busy`)
  - `POST /api/pixel/chunk` (`xferId`, `idx=0..7`, `raw 128 B` or hex `256` chars) → `chunk_order|chunk_size|oversized|timeout`
  - `POST /api/pixel/complete` (`xferId`) → `incomplete|crc_mismatch|ok`
  - `POST /api/pixel/cancel`, `POST /api/pixel/delete?slot=N`, `POST /api/pixel/show?slot=N` (`409 Conflict` during active gameplay or physical input; auto-dismisses on any GPIO4/GPIO5 press), `POST /api/pixel/dismiss`

---

## 3. Part B — Music Studio Contracts (Passive Buzzer GPIO3)
- **Limits:** `MELODY_MAX_NOTES = 24`, `MELODY_MAX_TOTAL_MS = 12000 ms`, `tempoBpm ∈ [60..220]`, `freqHz = 0` (rest) or `[110..4186]`, `beats16 ∈ [1..16]`, `rest16 ∈ [0..8]`, `4` original built-in melodies + `3` original SFX + `4` custom saved slots.
- **Audio Priority:** Non-blocking; immediately stops/yields if `muted`, active gameplay, or `SoundEngine::isActive()` is playing an alert/SFX.
- **Planned Endpoints:** `GET /api/musicstudio/status` (`buf=512 B`), `POST /api/musicstudio/play?preset=0..6|custom=0..3`, `POST /api/musicstudio/stop`, `POST /api/musicstudio/save`, `POST /api/musicstudio/delete?slot=0..3`.

---

## 4. Part C — Companion Mailbox Contracts
- **Limits:** `MAIL_CAPACITY = 8`, `text <= 63` printable chars (no control chars/`"`/`\`), `sender <= 15`, `60s` duplicate hash suppression, read-first bounded eviction. Zero cloud; never assumes BLE notification listener; never interrupts gameplay.
- **Planned Endpoints:** `GET /api/mailbox?off=0&lim=4` (`buf=768 B`), `POST /api/mailbox/send`, `POST /api/mailbox/ack?id=N`, `POST /api/mailbox/delete?id=N`.

---

## 5. Part D — Mini Calendar Contracts
- **Limits:** `CAL_CAPACITY = 10`, `title <= 23`, `desc <= 39`, exact calendar date (`2024..2099`, leap-year validated).
- **Reliable Clock Guard:** `timeOk` reflects live NTP validity; reminders (`remDue`) NEVER trigger when clock is unavailable/unsynced.
- **Planned Endpoints:** `GET /api/calendar?off=0&lim=4` (`buf=768 B`), `POST /api/calendar/add`, `POST /api/calendar/complete?id=N&done=0|1`, `POST /api/calendar/delete?id=N`.

---

## 6. Part E — Offline Knowledge Cards Contracts
- **Catalog:** `24` original const/Flash cards across `6` categories (`0=Technology, 1=Science, 2=Space, 3=Engineering, 4=Nature, 5=General`), bounded `6`-card anti-repeat history ring, strict index check (`0..23`).
- **Planned Endpoints:** `GET /api/knowledge/random?cat=-1|0..5` (`buf=320 B`), `GET /api/knowledge/card?id=0..23` (`buf=320 B`).

---

## 7. Part F — QR Companion Pairing Contracts
- **Security Rules:** Hardware-RNG (`esp_random()`) 8-char single-use ephemeral token (`TTL = 300s`), `MAX_SESSIONS = 4`, revocation support (`revoke`). QR payload is strictly `http://<localIp>/pair?t=<token>` — **NEVER encodes Wi-Fi passwords or permanent secrets!**
- **Planned Endpoints:** `GET /api/pair/status` (`buf=320 B`), `POST /api/pair/generate`, `POST /api/pair/verify?t=<token>&label=<name>`, `POST /api/pair/revoke?all=0|1`.

---

## 8. Part G — Desk Command Sequences Contracts
- **Limits:** `4` slots × `4` whitelisted steps (`1=DeskProfile 0..3`, `2=Scene 1..28`, `3=Emotion 0..13`, `4=OledDim 0..1`, `5=AutoMood 0..1`, `6=MelodyPreset 0..6`, `7=PixelShow 0..3`).
- **Safety Guarantees:** Strict whitelist (no shell/reboot/call-sequence), re-entrancy circular guard (`circular_blocked`), conflicting-action validator (`conflicting_actions`), and mandatory `checkWebRemoteAllowed(false)` returning **HTTP `409 Conflict`** during active gameplay or within `1200ms` of physical GPIO4/GPIO5 input.
- **Planned Endpoints:** `GET /api/sequences/status` (`buf=512 B`), `POST /api/sequences/save`, `POST /api/sequences/run?slot=0..3` (`200 OK` or `409 Conflict`), `POST /api/sequences/delete?slot=0..3`.

---

## 9. Phase 23 Frontend Integration Checklist
Phase 23 will integrate ALL Phase 15–22 backends cleanly into `web_companion.h` + `webui/*` inside Section 6 (preserving immutable Sections 1–5 visual-first hierarchy):
1. Memory Timeline & 12 Digital Postcards drawer (`GET /api/timeline`, `/api/postcards`)
2. Secret Dimensions 4-realm portal & discovery explorer (`GET/POST /api/dimensions`)
3. Alternate Forms (6 forms) & Expanded Accessories (12 accessories) in Customization Studio (`GET/POST /api/forms`)
4. Arcade Challenge Contracts 3-slot board in Arcade Gallery (`GET/POST /api/contracts`)
5. Constellation 12-star connected SVG map & build selector (`GET/POST /api/constellation`)
6. Highlight Replay browser card/replay viewer (`GET /api/highlights`, `/api/highlights/item`)
7. Recovery & Safe Mode diagnostics + two-step confirmed recovery controls (`GET/POST /api/recovery/*`)
8. Creative Studio & Companion Services tabs: Pixel Workshop 128×64 canvas + chunked uploader, Music Studio note sequencer, Companion Mailbox, Mini Calendar, Offline Knowledge Cards, QR Companion Pairing modal, and Desk Command Sequences builder.
