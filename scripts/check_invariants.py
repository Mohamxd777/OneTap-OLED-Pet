#!/usr/bin/env python3
"""
DeskBuddy CI Regression Lab — Hardware Invariants, Security & Integrity Checks.

Runs both locally and in GitHub Actions (.github/workflows/deskbuddy-ci.yml).
Exits non-zero immediately if any mandatory invariant, security rule, or asset
sync check fails.
"""
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

failures = []
passes = []


def check(name, cond, detail=""):
    if cond:
        passes.append((name, detail))
        print(f"  [PASS] {name}" + (f" ({detail})" if detail else ""))
    else:
        failures.append((name, detail))
        print(f"  [FAIL] {name}" + (f" — {detail}" if detail else ""))


def read_text(rel_path):
    p = os.path.join(ROOT, rel_path)
    if not os.path.exists(p):
        return None
    with open(p, "r", encoding="utf-8", errors="replace") as f:
        return f.read()


def main():
    print("============================================================")
    print("  DeskBuddy CI Regression Lab — Invariant & Security Audit")
    print("============================================================")

    # 1. Hardware Pinout Lock (config.h)
    cfg = read_text("config.h")
    check("config.h exists", cfg is not None)
    if cfg:
        pins = {
            "PIN_BUZZER": 3,
            "PIN_TOUCH": 4,
            "PIN_NAV_BTN": 5,
            "PIN_OLED_SDA": 8,
            "PIN_OLED_SCL": 9,
            "PIN_BATT_ADC": 0,
        }
        for sym, expected in pins.items():
            m = re.search(rf"constexpr\s+\w+\s+{sym}\s*=\s*(-?\d+)\s*;", cfg)
            actual = int(m.group(1)) if m else None
            check(f"GPIO Lock: {sym} == GPIO{expected}", actual == expected, f"found={actual}")

    # 2. BLE Consumer Control ONLY (music.h — never Keyboard!)
    music = read_text("music.h")
    check("music.h exists", music is not None)
    if music:
        has_consumer_page = bool(re.search(r"USAGE_PAGE\(1\),\s*0x0C", music))
        has_consumer_ctrl = bool(re.search(r"USAGE\(1\),\s*0x01", music))
        has_keyboard_usage = bool(re.search(r"USAGE\(1\),\s*0x06\b", music))
        has_keyboard_page = bool(re.search(r"USAGE_PAGE\(1\),\s*0x07\b", music))
        check("BLE HID Consumer Control report map present", has_consumer_page and has_consumer_ctrl)
        check("BLE HID Keyboard collection absent", (not has_keyboard_usage) and (not has_keyboard_page))

    # 3. Wi-Fi TX Power Lock (wifi/WifiManager.h)
    wifi_mgr = read_text(os.path.join("wifi", "WifiManager.h"))
    check("wifi/WifiManager.h exists", wifi_mgr is not None)
    if wifi_mgr:
        tx_ok = "WiFi.setTxPower(WIFI_POWER_8_5dBm)" in wifi_mgr
        check("Wi-Fi TX Power locked to WIFI_POWER_8_5dBm", tx_ok)

    # 4. Target Hardware & Arduino ESP32 Core 4.0.0 Pin
    wf = read_text(os.path.join(".github", "workflows", "deskbuddy-ci.yml"))
    req = read_text("requirements.txt")
    if wf:
        check("CI workflow targets ESP32-C3 SuperMini huge_app",
              "esp32:esp32:nologo_esp32c3_super_mini:CDCOnBoot=cdc,PartitionScheme=huge_app" in wf)
        check("CI workflow pins Arduino ESP32 Core 4.0.0",
              "esp32:esp32@4.0.0" in wf)
    else:
        check("CI workflow file exists", False, ".github/workflows/deskbuddy-ci.yml missing")
    if req:
        check("requirements.txt documents esp32:esp32 (v4.0.0)", "esp32:esp32 (v4.0.0)" in req)

    # 5. Playlist & Zero External Lyrics Bridge Invariants
    pl = read_text(os.path.join("lyrics", "SamplePlaylist.h"))
    check("lyrics/SamplePlaylist.h exists", pl is not None)
    if pl:
        m_cnt = re.search(r"SAMPLE_PLAYLIST_COUNT\s*=\s*(\d+)", pl)
        cnt = int(m_cnt.group(1)) if m_cnt else None
        check("Lyrics playlist locked to 8 songs (Lo-Fi Chill removed)", cnt == 8, f"found={cnt}")
        check("Tamally Maak preserved in SamplePlaylist.h", "Tamally Maak" in pl)
        check("Lo-Fi Chill removed from SamplePlaylist.h", "Lo-Fi Chill" not in pl)
    check("No external LyricsFetcher.h exists", not os.path.exists(os.path.join(ROOT, "lyrics", "LyricsFetcher.h")))

    # 6. Backup Security & Non-Bypassable Physical Confirmation Invariants
    bak_mod = read_text(os.path.join("backup", "BackupModule.h"))
    web_comp = read_text("web_companion.h")
    check("backup/BackupModule.h exists", bak_mod is not None)
    if bak_mod:
        # Ensure BackupModule never opens "wifi_cfg" or includes secrets.h
        opens_wifi = bool(re.search(r'begin\(\s*"wifi_cfg"', bak_mod))
        reads_secrets = '#include "secrets' in bak_mod or '#include "../secrets' in bak_mod
        check("BackupModule NEVER opens wifi_cfg NVS namespace", not opens_wifi)
        check("BackupModule NEVER includes secrets.h", not reads_secrets)
        check("BackupModule creates pre-restore safety snapshot (bak_safe)", '"bak_safe"' in bak_mod)
    if web_comp:
        has_bypass = ("/api/backup/confirm" in web_comp) or ("/api/backup/apply" in web_comp)
        check("WebCompanion NEVER exposes remote restore confirm/apply bypass", not has_bypass)
        check("WebCompanion exposes /api/backup/export & /api/backup/stage",
              "/api/backup/export" in web_comp and "/api/backup/stage" in web_comp)

    # 7. NVS Migration Structs Preserved (ProgressionTypes.h & WorldTypes.h)
    prog_t = read_text(os.path.join("progression", "ProgressionTypes.h"))
    check("progression/ProgressionTypes.h exists", prog_t is not None)
    if prog_t:
        has_v1_v4 = all(f"struct ProgressionBlobV{v}" in prog_t for v in (1, 2, 3, 4))
        has_v5 = bool(re.search(r"uint8_t\s+version\s*=\s*5\s*;", prog_t))
        check("Progression NVS migration structs V1..V4 -> V5 preserved", has_v1_v4 and has_v5)

    world_t = read_text(os.path.join("world", "WorldTypes.h"))
    check("world/WorldTypes.h exists", world_t is not None)
    if world_t:
        has_5_areas = "AREA_COUNT           = 5" in world_t
        has_15_evts = "WEVT_COUNT    = 15" in world_t
        has_wv1_v2 = ("struct WorldBlobV1" in world_t) and ("migrateWorldV1ToV2" in world_t)
        check("Living World preserves 5 areas, 15 events & V1->V2 migration",
              has_5_areas and has_15_evts and has_wv1_v2)

    cust_t = read_text(os.path.join("customization", "CustomizationTypes.h"))
    check("customization/CustomizationTypes.h exists", cust_t is not None)
    if cust_t:
        has_6_pre = "PRESET_COUNT     = 6" in cust_t
        has_12_ex = "EXPR_COUNT      = 12" in cust_t
        has_cv1_v2 = ("struct CustomizationBlobV1" in cust_t) and ("migrateCustomV1ToV2" in cust_t)
        check("Identity Studio defines 6 presets, 12 expressions & V1->V2 migration",
              has_6_pre and has_12_ex and has_cv1_v2)

    diag_t = read_text(os.path.join("diagnostics", "DiagnosticsTypes.h"))
    check("diagnostics/DiagnosticsTypes.h exists", diag_t is not None)
    if diag_t:
        has_5_hlth = all(k in diag_t for k in ("HEALTH_UNKNOWN", "HEALTH_HEALTHY", "HEALTH_ATTENTION", "HEALTH_WARNING", "HEALTH_CRITICAL"))
        has_bound = "DIAG_ERR_CAP      = 8" in diag_t and "classifyOverallHealth" in diag_t
        check("Diagnostics defines 5 health states, bounded error log & honest classifier",
              has_5_hlth and has_bound)

    desk_t = read_text(os.path.join("smartdesk", "SmartDeskTypes.h"))
    check("smartdesk/SmartDeskTypes.h exists", desk_t is not None)
    if desk_t:
        has_4_prof = "DESK_PROFILE_COUNT = 4" in desk_t
        has_6_med  = "DMEDIA_COUNT      = 6" in desk_t
        has_recov  = "validateAndRecoverDeskBlob" in desk_t
        check("Smart Desk defines 4 profiles, 6 Consumer Control media actions & safe recovery",
              has_4_prof and has_6_med and has_recov)

    # 8. WebUI Immutable Visual-First Homepage Order + Gzipped Asset Consistency
    idx_html = read_text(os.path.join("webui", "index.html"))
    check("webui/index.html exists", idx_html is not None)
    if idx_html:
        order_ids = [
            "sec-device",
            "sec-character",
            "sec-animations",
            "sec-arcade",
            "sec-studio",
            "identitySummaryBar",
            "sec-world",
            "worldEventsPanel",
            "lifePanel",
            "sec-progress",
            "ascPanel",
            "sec-dj",
            "deskPanel",
            "diagPanel",
            "backupPanel",
        ]
        positions = [idx_html.find(f'id="{sid}"') for sid in order_ids]
        all_found = all(p >= 0 for p in positions)
        strictly_ordered = all(positions[i] < positions[i + 1] for i in range(len(positions) - 1))
        check("WebUI immutable visual-first homepage hierarchy preserved", all_found and strictly_ordered,
              f"positions={positions}")

    res = subprocess.run([sys.executable, os.path.join(ROOT, "webui", "build_webui.py"), "--check"],
                         capture_output=True, text=True)
    check("webui/WebUiAssets.h in exact sync with WebUI sources", res.returncode == 0,
          (res.stdout or res.stderr).strip().splitlines()[-1] if (res.stdout or res.stderr) else "")

    # 9. Secret & Credential Leak Protection (.gitignore + tracked/source scan)
    gi = read_text(".gitignore")
    check(".gitignore excludes secrets.h", gi is not None and "secrets.h" in gi)
    check(".gitignore excludes webui/dist.html", gi is not None and "webui/dist.html" in gi)

    # Verify secrets.h is NOT tracked by git (if git is available)
    try:
        g_res = subprocess.run(["git", "ls-files", "secrets.h"], cwd=ROOT, capture_output=True, text=True)
        if g_res.returncode == 0:
            check("secrets.h is NOT tracked in Git index", g_res.stdout.strip() == "")
    except FileNotFoundError:
        pass

    # Scan all source files (excluding gitignored secrets.h, dist.html, and this script) for accidental credential literals
    forbidden_patterns = [
        (r"01001619101", "Personal Wi-Fi password literal"),
        (r"mohanad\.\.", "Hotspot password literal"),
        (r"ghp_[A-Za-z0-9]{20,}", "GitHub personal access token"),
        (r"AIza[0-9A-Za-z\-_]{30,}", "Google API key"),
    ]
    leaks = []
    skip_dirs = {".git", "__pycache__", "build", "v0.8_backup"}
    skip_files = {"secrets.h", "dist.html", "check_invariants.py"}
    for dirpath, dirnames, filenames in os.walk(ROOT):
        dirnames[:] = [d for d in dirnames if d not in skip_dirs]
        for fn in filenames:
            if fn in skip_files or fn.endswith((".bin", ".elf", ".png", ".jpg", ".gz")):
                continue
            full = os.path.join(dirpath, fn)
            rel = os.path.relpath(full, ROOT)
            try:
                with open(full, "r", encoding="utf-8", errors="ignore") as f:
                    txt = f.read()
            except OSError:
                continue
            for pat, desc in forbidden_patterns:
                if re.search(pat, txt):
                    leaks.append(f"{rel}: {desc}")
    check("Zero Wi-Fi passwords or API tokens leaked in repository files", len(leaks) == 0,
          ", ".join(leaks) if leaks else "clean scan")

    print("============================================================")
    print(f"  Summary: {len(passes)} passed, {len(failures)} failed")
    print("============================================================")
    if failures:
        sys.exit(1)


if __name__ == "__main__":
    main()
