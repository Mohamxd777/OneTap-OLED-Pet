#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <stdarg.h>
#include <time.h>
#include <esp_system.h>
#include "RecoveryTypes.h"
#include "RecoveryStorage.h"
#include "../config.h"

// ============================================================================
// recovery/RecoveryModule.h
// DeskBuddy Evolution Phase 21 — Recovery & Safe Mode Controller.
//
// Complements (never duplicates!) existing BackupModule ("bak_stg"/"bak_safe")
// and DiagnosticsModule ("diag_v1"):
//   - Deliberate Safe Mode boot entry using existing GPIO4 + GPIO5 (>= 1200ms)
//     with ZERO extra boot delay on normal startup and strict accidental guard.
//   - Automatic boot-loop protection (3 failed startups -> Safe Mode).
//   - Nonessential module isolation without losing essential Pet/Game/Net features.
//   - 8 structured 4-state diagnostics (PASS / WARNING / FAILURE / NOT_CHECKED).
//   - Safe default config recovery (strictly separated from ALL progression!).
//   - Mandatory explicit confirmation token for config restore & mode reboots.
//   - Zero-heap bounded JSON prepared for Phase 23 WebUI.
// ============================================================================

namespace RecoveryMod {

class RecoveryModule {
public:
  using RestoreSafeCfgCb = bool (*)(const SafeDefaultConfig& defaults);

  // Called early in setup() right after touch.begin() & navBtn.begin().
  // Normal boot: 0ms wait if BOTH GPIO4 & GPIO5 are not simultaneously held!
  void beginEarlyBoot(bool nvsInitOk) {
    bool migrated = false;
    storageLoaded_ = storage_.load(blob_, &migrated);
    uint8_t rr = (uint8_t)esp_reset_reason();
    blob_.lastResetReason = rr;

    // Sample deliberate physical Safe Mode entry combo: GPIO4 HIGH + GPIO5 LOW for >= 1200ms
    bool t0 = (digitalRead(PIN_TOUCH) == HIGH);
    bool b0 = (digitalRead(PIN_NAV_BTN) == LOW);
    bootTouchStuck_ = t0 && !b0;
    bootBtnStuck_   = b0 && !t0;

    bool comboConfirmed = false;
    if (t0 && b0) {
      uint32_t tStart = millis();
      while (true) {
        bool tNow = (digitalRead(PIN_TOUCH) == HIGH);
        bool bNow = (digitalRead(PIN_NAV_BTN) == LOW);
        uint32_t held = millis() - tStart;
        if (!tNow || !bNow) break; // Released early -> prevent accidental activation!
        if (evaluatePhysicalSafeCombo(tNow, bNow, held)) {
          comboConfirmed = true;
          break;
        }
        delay(20); // Bounded only during deliberate dual-button boot hold (max 1.2s)
      }
    }

    // Decide Safe Mode before incrementing consecBootFails
    safeReason_ = decideSafeModeOnBoot(blob_, comboConfirmed, nvsInitOk, true);
    safeMode_   = (safeReason_ != SAFE_NONE);

    // Clear one-shot request flag; arm boot-loop guard until 15s healthy uptime!
    if (blob_.pendingSafeBoot != 0) blob_.pendingSafeBoot = 0;
    if (safeMode_) {
      blob_.lastSafeReason = (uint8_t)safeReason_;
      blob_.safeBootCount++;
      activeIsolatedMask_ = (uint16_t)(blob_.isolatedMask | ISO_SAFE_DEFAULT);
    } else {
      activeIsolatedMask_ = blob_.isolatedMask;
      if (blob_.consecBootFails < 10) blob_.consecBootFails++;
    }
    storage_.commitIfChanged(blob_);

    // Initialize all 8 checks honestly as NOT_CHECKED until verified
    for (uint8_t i = 0; i < RCHK_COUNT; i++) {
      checks_[i] = CheckEntry{};
    }

    Serial.printf("[REC] Boot mode=%s reason=%s fails=%u iso=0x%02X safeCnt=%u%s\n",
                  safeMode_ ? "SAFE_MODE" : "NORMAL",
                  safeReasonName(safeReason_),
                  (unsigned)blob_.consecBootFails,
                  (unsigned)activeIsolatedMask_,
                  (unsigned)blob_.safeBootCount,
                  migrated ? " [MIGRATED]" : "");
  }

  // Called once OLED, Audio, Inputs, Storage, and core modules finish init in setup()
  void finalizeStartupChecks(bool nvsOk, bool oledOk, uint8_t oledAddr,
                             bool buzzerDriverOk, bool buzzerMuted,
                             int32_t favTrackIdx, uint16_t tempoBpm,
                             bool bleInitOk, bool wifiInitOk, uint32_t nowMs) {
    bootStartMs_    = nowMs;
    nvsInitOk_      = nvsOk;
    oledInitOk_     = oledOk;
    oledAddr_       = oledAddr;
    buzzerDriverOk_ = buzzerDriverOk;
    buzzerMuted_    = buzzerMuted;
    bleInitOk_      = bleInitOk;
    wifiInitOk_     = wifiInitOk;

    if (!oledOk && !safeMode_) {
      safeReason_ = SAFE_CRITICAL_ERR;
      safeMode_   = true;
      blob_.lastSafeReason = (uint8_t)safeReason_;
      blob_.safeBootCount++;
      activeIsolatedMask_ = (uint16_t)(blob_.isolatedMask | ISO_SAFE_DEFAULT);
      storage_.commitIfChanged(blob_);
    }

    runNonDestructiveChecks(nvsOk, favTrackIdx, tempoBpm, false, false, nowMs);
  }

  // Non-blocking periodic service (call from main loop outside 60 FPS render!)
  void service(uint32_t nowMs, bool wifiConnected, bool bleConnected, bool allowNvsWrite) {
    // 1. Disarm boot-loop guard once device runs stably for HEALTHY_UPTIME_MS (15s)
    if (!bootMarkedHealthy_ && !safeMode_ && (uint32_t)(nowMs - bootStartMs_) >= HEALTHY_UPTIME_MS) {
      bootMarkedHealthy_ = true;
      if (allowNvsWrite && blob_.consecBootFails > 0) {
        blob_.consecBootFails = 0;
        storage_.commitIfChanged(blob_);
        Serial.println(F("[REC] Startup verified healthy (15s) — boot-fail counter cleared"));
      }
    }

    // 2. Expire stale pending confirmation cleanly
    if (pending_.op != ROP_NONE && !isConfirmationActive(pending_, nowMs)) {
      Serial.printf("[REC] Confirmation expired for '%s'\n", opKindName(pending_.op));
      pending_ = PendingConfirmation{};
    }

    // 3. Passively update Wi-Fi/BLE coexistence check (never fakes PASS while offline!)
    updateNetCheck(wifiConnected, bleConnected);

    // 4. Execute deferred restart cleanly after serial/API flush
    if (rebootAtMs_ != 0 && (int32_t)(nowMs - rebootAtMs_) >= 0) {
      rebootAtMs_ = 0;
      Serial.println(F("[REC] Restarting ESP32-C3 now..."));
      Serial.flush();
      delay(60);
      ESP.restart();
    }
  }

  // Non-destructive diagnostics refresh (8 explicit 4-state checks; zero data mutation!)
  void runNonDestructiveChecks(bool nvsOk, int32_t favTrackIdx, uint16_t tempoBpm,
                               bool wifiConnected, bool bleConnected, uint32_t nowMs) {
    lastCheckMs_ = nowMs;
    uint32_t freeH = ESP.getFreeHeap();
    uint32_t maxB  = ESP.getMaxAllocHeap();

    // 0. Core Init
    if (freeH < 16000UL || maxB < 8000UL) {
      setCheck(RCHK_CORE_INIT, CHK_FAILURE, (int32_t)freeH, "low_heap");
    } else if (safeMode_ || blob_.consecBootFails >= 2) {
      setCheck(RCHK_CORE_INIT, CHK_WARNING, (int32_t)blob_.consecBootFails,
               safeMode_ ? safeReasonName(safeReason_) : "boot_retry");
    } else {
      setCheck(RCHK_CORE_INIT, CHK_PASS, (int32_t)freeH, "healthy");
    }

    // 1. Storage NVS
    bool recProbe = storage_.probeReadWrite();
    if (nvsOk && recProbe) setCheck(RCHK_STORAGE_NVS, CHK_PASS, (int32_t)storage_.writeCount(), "nvs_ok");
    else if (nvsOk || recProbe) setCheck(RCHK_STORAGE_NVS, CHK_WARNING, 1, "nvs_partial");
    else setCheck(RCHK_STORAGE_NVS, CHK_FAILURE, 0, "nvs_fail");

    // 2. Config Validity (pure config audit — strictly separate from player progression!)
    ConfigAuditInput cin{};
    cin.nvsOk       = nvsOk;
    cin.favTrackIdx = favTrackIdx;
    cin.tempoBpm    = tempoBpm;
    cin.touchStuck  = bootTouchStuck_;
    cin.btnStuck    = bootBtnStuck_;
    ConfigAuditResult cres = validateConfigValues(cin);
    setCheck(RCHK_CONFIG_VALID, cres.status, (int32_t)cres.issueMask, cres.summary);

    // 3. Critical & Nonessential Module Startup
    if (activeIsolatedMask_ != ISO_NONE) {
      setCheck(RCHK_CRITICAL_MODS, CHK_WARNING, (int32_t)activeIsolatedMask_,
               safeMode_ ? "safe_isolated" : "mod_isolated");
    } else {
      setCheck(RCHK_CRITICAL_MODS, CHK_PASS, 0, "all_active");
    }

    // 4. Display OLED (real I2C ACK probe!)
    if (!oledInitOk_) {
      setCheck(RCHK_DISPLAY_OLED, CHK_FAILURE, 0, "oled_init_fail");
    } else {
      Wire.beginTransmission(oledAddr_);
      uint8_t err = Wire.endTransmission();
      if (err == 0) setCheck(RCHK_DISPLAY_OLED, CHK_PASS, (int32_t)oledAddr_, "i2c_ack_ok");
      else          setCheck(RCHK_DISPLAY_OLED, CHK_FAILURE, (int32_t)err, "i2c_nack");
    }

    // 5. Physical Inputs (GPIO4 Touch & GPIO5 Push Button)
    bool tNow = (digitalRead(PIN_TOUCH) == HIGH);
    bool bNow = (digitalRead(PIN_NAV_BTN) == LOW);
    if (bootTouchStuck_ || bootBtnStuck_) {
      setCheck(RCHK_INPUT_GPIO, CHK_WARNING, (bootTouchStuck_ ? 4 : 5), "held_at_boot");
    } else if (tNow && bNow) {
      setCheck(RCHK_INPUT_GPIO, CHK_WARNING, 45, "both_active");
    } else {
      setCheck(RCHK_INPUT_GPIO, CHK_PASS, 45, "gpio4_5_idle");
    }

    // 6. Buzzer Audio (honestly distinguishes driver init vs unverified acoustic output!)
    if (!buzzerDriverOk_) {
      setCheck(RCHK_BUZZER_AUDIO, CHK_FAILURE, PIN_BUZZER, "driver_fail");
    } else if (buzzerMuted_) {
      setCheck(RCHK_BUZZER_AUDIO, CHK_NOT_CHECKED, PIN_BUZZER, "muted_unchecked");
    } else {
      setCheck(RCHK_BUZZER_AUDIO, CHK_PASS, PIN_BUZZER, "gpio3_ready");
    }

    // 7. Wi-Fi & BLE Coexistence
    updateNetCheck(wifiConnected, bleConnected);
  }

  // Isolate a failing nonessential module without crashing essential functionality
  bool isolateModule(uint16_t mask, const char* reason, uint32_t nowMs) {
    uint16_t valid = (uint16_t)(mask & 0x003FU);
    if (valid == 0) return false;
    activeIsolatedMask_ |= valid;
    blob_.isolatedMask  |= valid;
    storage_.commitIfChanged(blob_);
    setCheck(RCHK_CRITICAL_MODS, CHK_WARNING, (int32_t)activeIsolatedMask_,
             (reason && reason[0]) ? reason : "mod_isolated");
    Serial.printf("[REC] Isolated nonessential mask=0x%02X reason='%s' (essential OK)\n",
                  (unsigned)activeIsolatedMask_, (reason && reason[0]) ? reason : "isolated");
    (void)nowMs;
    return true;
  }

  // Explicit two-step confirmation API (NEVER executes destructive/restart ops unconfirmed!)
  uint32_t stageOperation(RecoveryOpKind op, uint32_t nowMs) {
    uint32_t tok = stageRecoveryConfirmation(pending_, op, nowMs);
    if (tok != 0) {
      Serial.printf("[REC] Staged '%s' — confirm within 30s with token=%lu\n",
                    opKindName(op), (unsigned long)tok);
    }
    return tok;
  }

  bool confirmOperation(uint32_t token, uint32_t nowMs, RestoreSafeCfgCb restoreCfgCb) {
    RecoveryOpKind op = verifyAndConsumeConfirmation(pending_, token, nowMs);
    if (op == ROP_NONE) {
      Serial.println(F("[REC] Confirmation REJECTED (invalid or expired token)"));
      return false;
    }

    if (op == ROP_RESTORE_SAFE_CFG) {
      SafeDefaultConfig defs = buildSafeDefaultConfig();
      bool ok = restoreCfgCb ? restoreCfgCb(defs) : false;
      if (ok) {
        blob_.cfgRestoreCount++;
        blob_.lastRestoreDay = readLocalDayKey();
        storage_.commitIfChanged(blob_);
        setCheck(RCHK_CONFIG_VALID, CHK_PASS, 0, "safe_cfg_restored");
        Serial.printf("[REC] Restored SAFE DEFAULT CONFIG ONLY (restores=%u, ALL progression preserved!)\n",
                      (unsigned)blob_.cfgRestoreCount);
      }
      return ok;
    }

    if (op == ROP_ENTER_SAFE_MODE) {
      blob_.pendingSafeBoot = 1;
      storage_.commitIfChanged(blob_);
      rebootAtMs_ = nowMs + 300UL;
      Serial.println(F("[REC] One-shot Safe Mode armed — rebooting in 300ms..."));
      return true;
    }

    if (op == ROP_RESTART_NORMAL) {
      blob_.pendingSafeBoot = 0;
      blob_.consecBootFails = 0;
      blob_.isolatedMask    = ISO_NONE;
      storage_.commitIfChanged(blob_);
      rebootAtMs_ = nowMs + 300UL;
      Serial.println(F("[REC] Normal startup restored — rebooting in 300ms..."));
      return true;
    }

    return false;
  }

  void cancelPending() {
    pending_ = PendingConfirmation{};
  }

  // Queries
  bool           isSafeMode() const          { return safeMode_; }
  SafeModeReason safeReason() const          { return safeReason_; }
  bool           isIsolated(uint16_t m) const{ return (activeIsolatedMask_ & m) != 0; }
  uint16_t       isolatedMask() const        { return activeIsolatedMask_; }
  bool           isBootHealthy() const       { return bootMarkedHealthy_; }
  bool           isRebootPending() const     { return rebootAtMs_ != 0; }
  const RecoveryBlob& rawData() const        { return blob_; }
  const CheckEntry&   check(RecoveryCheckId id) const { return checks_[(uint8_t)id % RCHK_COUNT]; }
  const PendingConfirmation& pending() const { return pending_; }

  // Zero-heap bounded JSON prepared for Phase 23 GET /api/recovery/status
  int formatStatusJson(char* buf, size_t cap, uint32_t nowMs) const {
    uint8_t nPass = 0, nWarn = 0, nFail = 0, nUnk = 0;
    for (uint8_t i = 0; i < RCHK_COUNT; i++) {
      if      (checks_[i].status == CHK_PASS)    nPass++;
      else if (checks_[i].status == CHK_WARNING) nWarn++;
      else if (checks_[i].status == CHK_FAILURE) nFail++;
      else                                       nUnk++;
    }
    bool pAct = isConfirmationActive(pending_, nowMs);
    return snprintf(buf, cap,
      "{\"v\":%u,\"safe\":%s,\"reason\":\"%s\",\"iso\":%u,\"fails\":%u,"
      "\"healthy\":%s,\"safeCnt\":%u,\"cfgRst\":%u,\"rstDay\":%lu,"
      "\"pass\":%u,\"warn\":%u,\"fail\":%u,\"unk\":%u,"
      "\"pendOp\":\"%s\",\"pendAct\":%s,\"writes\":%lu}",
      (unsigned)blob_.version,
      safeMode_ ? "true" : "false", safeReasonName(safeReason_),
      (unsigned)activeIsolatedMask_, (unsigned)blob_.consecBootFails,
      bootMarkedHealthy_ ? "true" : "false",
      (unsigned)blob_.safeBootCount, (unsigned)blob_.cfgRestoreCount,
      (unsigned long)blob_.lastRestoreDay,
      (unsigned)nPass, (unsigned)nWarn, (unsigned)nFail, (unsigned)nUnk,
      pAct ? opKindName(pending_.op) : "none", pAct ? "true" : "false",
      (unsigned long)storage_.writeCount());
  }

  // Zero-heap bounded JSON prepared for Phase 23 GET /api/recovery/diagnostics
  int formatDiagnosticsJson(char* buf, size_t cap) const {
    size_t pos = 0;
    auto app = [&](const char* fmt, ...) {
      if (pos >= cap) return;
      va_list ap;
      va_start(ap, fmt);
      int w = vsnprintf(buf + pos, cap - pos, fmt, ap);
      va_end(ap);
      if (w > 0) pos += (size_t)w;
    };
    app("{\"safe\":%s,\"iso\":%u,\"checks\":[", safeMode_ ? "true" : "false", (unsigned)activeIsolatedMask_);
    for (uint8_t i = 0; i < RCHK_COUNT; i++) {
      app("%s{\"k\":\"%s\",\"st\":\"%s\",\"c\":%ld,\"d\":\"%s\"}",
          (i > 0) ? "," : "",
          checkIdKey((RecoveryCheckId)i),
          checkStatusName(checks_[i].status),
          (long)checks_[i].code,
          checks_[i].detail);
    }
    app("]}");
    return (int)pos;
  }

private:
  void setCheck(RecoveryCheckId id, CheckStatus st, int32_t code, const char* detail) {
    CheckEntry& e = checks_[(uint8_t)id];
    e.status = st;
    e.code   = code;
    snprintf(e.detail, sizeof(e.detail), "%s", detail ? detail : "");
  }

  void updateNetCheck(bool wifiConnected, bool bleConnected) {
    if (!wifiInitOk_ && !bleInitOk_) {
      setCheck(RCHK_NET_COEX, CHK_FAILURE, 0, "radios_fail");
    } else if (wifiConnected && bleConnected) {
      setCheck(RCHK_NET_COEX, CHK_PASS, 11, "wifi_ble_up");
    } else if (wifiConnected || bleConnected) {
      setCheck(RCHK_NET_COEX, CHK_WARNING, wifiConnected ? 10 : 1,
               wifiConnected ? "wifi_up_ble_idle" : "ble_up_wifi_wait");
    } else if (lastCheckMs_ < 4000UL) {
      setCheck(RCHK_NET_COEX, CHK_NOT_CHECKED, 0, "scanning");
    } else {
      setCheck(RCHK_NET_COEX, CHK_WARNING, 0, "offline_mode");
    }
  }

  static uint32_t readLocalDayKey() {
    struct tm ti;
    if (!getLocalTime(&ti, 0)) return 0;
    int y = ti.tm_year + 1900, m = ti.tm_mon + 1, d = ti.tm_mday;
    if (y < 2024 || y > 2099 || m < 1 || m > 12 || d < 1 || d > 31) return 0;
    return (uint32_t)y * 10000UL + (uint32_t)m * 100UL + (uint32_t)d;
  }

  RecoveryStorage     storage_;
  RecoveryBlob        blob_;
  CheckEntry          checks_[RCHK_COUNT];
  PendingConfirmation pending_;
  bool                storageLoaded_      = false;
  bool                safeMode_           = false;
  SafeModeReason      safeReason_         = SAFE_NONE;
  uint16_t            activeIsolatedMask_ = ISO_NONE;
  bool                bootMarkedHealthy_  = false;
  bool                nvsInitOk_          = false;
  bool                oledInitOk_         = false;
  uint8_t             oledAddr_           = OLED_ADDR_PRIMARY;
  bool                buzzerDriverOk_     = false;
  bool                buzzerMuted_        = false;
  bool                bleInitOk_          = false;
  bool                wifiInitOk_         = false;
  bool                bootTouchStuck_     = false;
  bool                bootBtnStuck_       = false;
  uint32_t            bootStartMs_        = 0;
  uint32_t            lastCheckMs_        = 0;
  uint32_t            rebootAtMs_         = 0;
};

} // namespace RecoveryMod
