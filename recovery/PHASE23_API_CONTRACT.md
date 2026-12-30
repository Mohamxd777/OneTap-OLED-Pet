# Phase 21 → Phase 23 WebUI API Contract: Recovery & Safe Mode

> **Strict Phase 21 Boundary:** No HTTP endpoints were added to `web_companion.h` and no `webui/*` files were modified in Phase 21. All recovery status & structured diagnostic JSON formatters are implemented, zero-heap, bounded, and verified live via Serial CLI (`rec status`, `rec diag`, `rec check`, `rec stage`, `rec confirm`). Phase 23 will expose these endpoints cleanly in `web_companion.h` inside Section 6 (`#diagPanel` / `#backupPanel`).

---

## 1. Planned HTTP Endpoints (Phase 23)

### `GET /api/recovery/status`
- **Formatter:** `recovery.formatStatusJson(buf, 512, millis())`
- **Fields:** `v`, `safe` (`bool`), `reason` (`Normal|PhysicalCombo|BootLoopGuard|Requested|CriticalInitErr`), `iso` (isolation bitmask), `fails` (boot-loop guard counter), `healthy` (`bool`, true after 15s healthy uptime), `safeCnt`, `cfgRst`, `rstDay`, `pass`, `warn`, `fail`, `unk`, `pendOp`, `pendAct`, `writes`.

### `GET /api/recovery/diagnostics`
- **Formatter:** `recovery.formatDiagnosticsJson(buf, 896)`
- **Returns all 8 structured 4-state checks (`PASS`, `WARNING`, `FAILURE`, `NOT_CHECKED`):**
  - `core_init`, `storage_nvs`, `config_valid`, `critical_mods`, `display_oled`, `input_gpio`, `buzzer_audio`, `net_coex`.

### `POST /api/recovery/stage` (Two-Step Confirmation Required)
- Accepts `op=restore_safe_cfg | enter_safe_mode | restart_normal`.
- Returns `{ "ok": true, "op": "...", "token": 4821, "expiresSec": 30 }`.
- **Never executes destructive or reboot operations without explicit second-step confirmation.**

### `POST /api/recovery/confirm`
- Accepts `token=<4-digit token>` (valid 30 seconds).
- For `restore_safe_cfg`: restores safe default configuration keys ONLY (`automood`, `dim`, `muted`, `fav_track`, runtime `tempoBpm`/`quickSleep`/`locked`). **NEVER wipes or modifies player progression** (`evo_core`, `prog_v1`, `leg_v1`, `time_v1`, `dim_v1`, `cst_v1`, `cnt_v1`, `hl_v1`, `boss_v1`, `world_v1`, `arc_v1`, `ghost_v1`, `cust_v1`, `form_v1`, `pers_cfg`, `wifi_cfg`).

---

## 2. Physical Safe Mode Entry & Exit (Hardware-Locked GPIO4 + GPIO5)
- **Enter Safe Mode:** Hold **BOTH GPIO4 Touch (HIGH) AND GPIO5 Push Button (LOW)** continuously for **≥ 1200 ms** at power-on / reset (0 ms delay on normal boot; single-button or brief presses are rejected).
- **Auto Boot-Loop Guard:** Automatically enters Safe Mode after **3 consecutive failed startups** before reaching 15 seconds of stable runtime.
- **Lightweight OLED Indicator:** Displays a compact `"SAFE"` pill at top-center (`x=47..79, y=0..8`) of the existing Home screen when Safe Mode is active.
- **Exit Safe Mode:** `rec stage normal` + `rec confirm <token>` (or hold GPIO4 + GPIO5 simultaneously ≥ 1500 ms on Home in Safe Mode) clears Safe Mode & isolation and restarts normal startup cleanly.
