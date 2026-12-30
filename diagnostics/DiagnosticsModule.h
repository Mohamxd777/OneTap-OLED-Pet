#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <Preferences.h>
#include <esp_system.h>
#include "DiagnosticsTypes.h"
#include "../config.h"
#include "../input.h"
#include "../sound.h"
#include "../battery/BatteryModule.h"
#include "../wifi/WifiManager.h"
#include "../music.h"

// ============================================================================
// diagnostics/DiagnosticsModule.h
// DeskBuddy Phase 12 — Non-Blocking Hardware Health & Diagnostics Engine.
//
// Design Guarantees:
//   - Strictly firmware-only; reuses existing Battery, Wi-Fi, BLE, Sound,
//     Input, and I2C drivers without duplicating any manager.
//   - Non-blocking 2000 ms telemetry sampling (no blocking delays, no tasks).
//   - Isolated debounced NVS summary ("diag_v1", 10s debounce, FNV-1a CRC).
//   - ZERO credentials or private SSIDs ever written to error history or NVS.
// ============================================================================

namespace DiagMod {

inline const char* resetReasonName(uint8_t r) {
  switch ((esp_reset_reason_t)r) {
    case ESP_RST_POWERON:  return "PowerOn";
    case ESP_RST_SW:       return "SW_Reset";
    case ESP_RST_PANIC:    return "Panic";
    case ESP_RST_INT_WDT:  return "IntWDT";
    case ESP_RST_TASK_WDT: return "TaskWDT";
    case ESP_RST_WDT:      return "WDT";
    case ESP_RST_DEEPSLEEP:return "DeepSleep";
    case ESP_RST_BROWNOUT: return "Brownout";
    case ESP_RST_USB:      return "USB_Reset";
    default:               return "Other";
  }
}

inline bool isAbnormalReset(uint8_t r) {
  esp_reset_reason_t rr = (esp_reset_reason_t)r;
  return (rr == ESP_RST_PANIC || rr == ESP_RST_INT_WDT ||
          rr == ESP_RST_TASK_WDT || rr == ESP_RST_WDT || rr == ESP_RST_BROWNOUT);
}

class DiagnosticsModule {
public:
  static constexpr const char* NVS_NAMESPACE     = "diag_v1";
  static constexpr uint8_t     SCHEMA_VERSION    = 1;
  static constexpr uint32_t    SAMPLE_PERIOD_MS  = 2000UL;
  static constexpr uint32_t    WRITE_DEBOUNCE_MS = 10000UL;

  struct Refs {
    WifiMod::WifiManager*       wifi    = nullptr;
    MusicControllerApp*         ble     = nullptr;
    BatteryMod::BatteryModule*  battery = nullptr;
    SoundEngine*                sound   = nullptr;
  };

  void begin(const Refs& refs, bool oledInitOk, uint8_t oledAddr, bool nvsInitOk) {
    refs_ = refs;
    snap_ = DiagSnapshot{};
    snap_.oledInitOk = oledInitOk;
    snap_.oledAddr   = oledAddr;
    snap_.oledI2cAck = oledInitOk; // Confirmed at init; re-pinged on self-test
    snap_.nvsInitOk  = nvsInitOk;
    snap_.nvsProbeOk = nvsInitOk;
    snap_.testOled   = oledInitOk ? TEST_PASS : TEST_FAIL;
    snap_.testNvs    = nvsInitOk  ? TEST_PASS : TEST_FAIL;

    loadSummary();
    uint8_t rr = (uint8_t)esp_reset_reason();
    snap_.resetReason = rr;
    blob_.bootCount++;
    blob_.lastResetReason = rr;
    if (isAbnormalReset(rr)) {
      blob_.abnormalResets++;
      recordEvent(DEVT_ABNORMAL_RESET, HEALTH_WARNING, 0, resetReasonName(rr));
    }
    snap_.bootCount      = blob_.bootCount;
    snap_.abnormalResets = blob_.abnormalResets;

    if (!oledInitOk) recordEvent(DEVT_OLED_INIT_FAIL, HEALTH_CRITICAL, 0, "OLED Init Fail");
    if (!nvsInitOk)  recordEvent(DEVT_NVS_INIT_FAIL,  HEALTH_CRITICAL, 0, "NVS Init Fail");

    markBlobDirty(millis());
    sampleNow(millis());

    Serial.printf("[DIAG] Ready: status=%s boot=#%lu rst=%s oled=%s(0x%02X) nvs=%s heap=%lu maxBlk=%lu\n",
                  healthStatusName(snap_.overall),
                  (unsigned long)snap_.bootCount,
                  resetReasonName(snap_.resetReason),
                  snap_.oledInitOk ? "OK" : "FAIL", (unsigned)snap_.oledAddr,
                  snap_.nvsInitOk ? "OK" : "FAIL",
                  (unsigned long)snap_.freeHeap, (unsigned long)snap_.maxAllocBlock);
  }

  // Observe real GPIO4 / GPIO5 events passively (zero interference with normal controls!)
  void observeInputs(const TouchEvents& ev, const ButtonEvents& btn) {
    if (ev.pressed || ev.tap) {
      if (snap_.touchHits < 65535U) snap_.touchHits++;
      if (snap_.testTouch == TEST_UNTESTED) snap_.testTouch = TEST_PASS;
    }
    if (btn.pressed || btn.shortPress) {
      if (snap_.btnHits < 65535U) snap_.btnHits++;
      if (snap_.testBtn == TEST_UNTESTED) snap_.testBtn = TEST_PASS;
    }
  }

  // Non-blocking periodic service (call from main loop outside 60 FPS render!)
  void service(uint32_t nowMs, bool allowNvsWrite) {
    if (lastSampleMs_ == 0 || (uint32_t)(nowMs - lastSampleMs_) >= SAMPLE_PERIOD_MS) {
      sampleNow(nowMs);
    }
    if (allowNvsWrite && dirty_) {
      if ((lastWriteMs_ == 0 && (uint32_t)(nowMs - lastDirtyMs_) >= WRITE_DEBOUNCE_MS) ||
          (lastWriteMs_ != 0 && (uint32_t)(nowMs - lastWriteMs_) >= WRITE_DEBOUNCE_MS)) {
        commitSummary(nowMs);
      }
    }
  }

  bool flushIfDirty(uint32_t nowMs) {
    if (!dirty_) return false;
    return commitSummary(nowMs);
  }

  // --- Safe Hardware Self-Tests (never interrupt gameplay!) ---
  SelfTestState runOledTest(uint32_t nowMs) {
    if (!snap_.oledInitOk || snap_.oledAddr == 0) {
      snap_.oledI2cAck = false;
      snap_.testOled   = TEST_FAIL;
      recordEvent(DEVT_OLED_I2C_FAIL, HEALTH_CRITICAL, nowMs / 1000UL, "OLED No Init");
      recomputeOverall();
      return snap_.testOled;
    }
    Wire.beginTransmission(snap_.oledAddr);
    uint8_t err = Wire.endTransmission();
    snap_.oledI2cAck = (err == 0);
    snap_.testOled   = snap_.oledI2cAck ? TEST_PASS : TEST_FAIL;
    if (!snap_.oledI2cAck) {
      recordEvent(DEVT_OLED_I2C_FAIL, HEALTH_CRITICAL, nowMs / 1000UL, "I2C NACK");
    } else if (prevOledFailed_) {
      recordEvent(DEVT_RECOVERED, HEALTH_HEALTHY, nowMs / 1000UL, "OLED I2C OK");
    }
    prevOledFailed_ = !snap_.oledI2cAck;
    oledPatternUntilMs_ = nowMs + 1200UL;
    recomputeOverall();
    return snap_.testOled;
  }

  SelfTestState runTouchTest() {
    bool lvl = (digitalRead(PIN_TOUCH) == HIGH);
    // Validate input pin state: if already triggered, PASS; if idle LOW, keep UNTESTED until pressed
    // (or ATTENTION if stuck HIGH unexpectedly without active touch)
    if (snap_.touchHits > 0) snap_.testTouch = TEST_PASS;
    else if (lvl)            snap_.testTouch = TEST_ATTENTION;
    else                     snap_.testTouch = TEST_UNTESTED;
    recomputeOverall();
    return snap_.testTouch;
  }

  SelfTestState runButtonTest() {
    bool idleHigh = (digitalRead(PIN_NAV_BTN) == HIGH);
    if (snap_.btnHits > 0) snap_.testBtn = TEST_PASS;
    else if (!idleHigh)    snap_.testBtn = TEST_ATTENTION; // Held LOW or shorted
    else                   snap_.testBtn = TEST_UNTESTED;
    recomputeOverall();
    return snap_.testBtn;
  }

  SelfTestState runBuzzerTest(bool inGameplay) {
    if (!refs_.sound) {
      snap_.testBuzzer = TEST_FAIL;
    } else if (inGameplay || refs_.sound->isMuted()) {
      // Respect active gameplay and mute state!
      snap_.testBuzzer = TEST_ATTENTION;
    } else {
      refs_.sound->play(SFX_MENU_SELECT);
      snap_.testBuzzer = TEST_PASS;
    }
    recomputeOverall();
    return snap_.testBuzzer;
  }

  SelfTestState runBatteryTest() {
    if (!refs_.battery) {
      snap_.testBatt = TEST_UNTESTED;
    } else {
      const BatteryMod::BatteryTelemetry& bt = refs_.battery->telemetry();
      snap_.battSampled     = true;
      snap_.battSensorValid = bt.sensorValid;
      snap_.battMockActive  = bt.mockActive;
      snap_.battState       = (uint8_t)bt.state;
      snap_.battRawV        = bt.rawVolts;
      snap_.battFiltV       = bt.filteredVolts;
      if (bt.state == BatteryMod::BATT_CRITICAL_SHUTDOWN) snap_.testBatt = TEST_FAIL;
      else if (bt.sensorValid && !bt.mockActive)          snap_.testBatt = TEST_PASS;
      else                                                snap_.testBatt = TEST_ATTENTION; // USB fallback / uncalibrated
    }
    recomputeOverall();
    return snap_.testBatt;
  }

  SelfTestState runNvsSelfTest(uint32_t nowMs) {
    Preferences p;
    bool ok = p.begin(NVS_NAMESPACE, true);
    if (ok) p.end();
    snap_.nvsProbeOk = ok;
    snap_.testNvs    = (snap_.nvsInitOk && ok) ? TEST_PASS : TEST_FAIL;
    if (!ok) {
      recordEvent(DEVT_NVS_WRITE_FAIL, HEALTH_WARNING, nowMs / 1000UL, "NVS Open Err");
    }
    recomputeOverall();
    return snap_.testNvs;
  }

  void runSafeSelfTestSuite(uint32_t nowMs, bool inGameplay) {
    sampleNow(nowMs);
    runOledTest(nowMs);
    runTouchTest();
    runButtonTest();
    runBuzzerTest(inGameplay);
    runBatteryTest();
    runNvsSelfTest(nowMs);
    Serial.printf("[DIAG-TEST] overall=%s oled=%s touch=%s(%u) btn=%s(%u) buz=%s batt=%s nvs=%s\n",
                  healthStatusName(snap_.overall),
                  selfTestName(snap_.testOled),
                  selfTestName(snap_.testTouch), (unsigned)snap_.touchHits,
                  selfTestName(snap_.testBtn), (unsigned)snap_.btnHits,
                  selfTestName(snap_.testBuzzer),
                  selfTestName(snap_.testBatt),
                  selfTestName(snap_.testNvs));
  }

  bool isOledPatternActive(uint32_t nowMs) const {
    return (oledPatternUntilMs_ != 0) && ((int32_t)(oledPatternUntilMs_ - nowMs) > 0);
  }

  void clearErrorHistory() { errors_.clear(); }

  const DiagSnapshot& snapshot() const { return snap_; }
  const DiagErrorLog& errorLog() const { return errors_; }

  // Fixed-buffer JSON serializer for GET /api/diag (zero heap, zero credentials, zero fake scores!)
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
    app("{\"overall\":\"%s\",\"memH\":\"%s\",\"connH\":\"%s\",\"battH\":\"%s\","
        "\"heap\":%lu,\"minHeap\":%lu,\"maxBlk\":%lu,\"appK\":%lu,\"freeAppK\":%lu,"
        "\"up\":%lu,\"boot\":%lu,\"rst\":\"%s\",\"abn\":%u,"
        "\"oledOk\":%s,\"oledAddr\":%u,\"i2cAck\":%s,\"nvsOk\":%s,"
        "\"wifi\":\"%s\",\"rssi\":%d,\"ble\":%s,"
        "\"battValid\":%s,\"battMock\":%s,\"battRaw\":%.2f,\"battFilt\":%.2f,\"battState\":\"%s\","
        "\"tOled\":\"%s\",\"tTouch\":\"%s\",\"tBtn\":\"%s\",\"tBuz\":\"%s\",\"tBatt\":\"%s\",\"tNvs\":\"%s\","
        "\"tHits\":%u,\"bHits\":%u,\"errTot\":%lu,\"errs\":[",
        healthStatusName(snap_.overall), healthStatusName(snap_.memHealth),
        healthStatusName(snap_.connHealth), healthStatusName(snap_.battHealth),
        (unsigned long)snap_.freeHeap, (unsigned long)snap_.minFreeHeap,
        (unsigned long)snap_.maxAllocBlock,
        (unsigned long)(snap_.sketchBytes / 1024UL),
        (unsigned long)(snap_.freeSketchBytes / 1024UL),
        (unsigned long)snap_.uptimeSec, (unsigned long)snap_.bootCount,
        resetReasonName(snap_.resetReason), (unsigned)snap_.abnormalResets,
        snap_.oledInitOk ? "true" : "false", (unsigned)snap_.oledAddr,
        snap_.oledI2cAck ? "true" : "false", snap_.nvsInitOk ? "true" : "false",
        WifiMod::stateName((WifiMod::WifiState)snap_.wifiState), (int)snap_.wifiRssi,
        snap_.bleConnected ? "true" : "false",
        snap_.battSensorValid ? "true" : "false", snap_.battMockActive ? "true" : "false",
        (double)snap_.battRawV, (double)snap_.battFiltV,
        BatteryMod::stateName((BatteryMod::BatteryState)snap_.battState),
        selfTestName(snap_.testOled), selfTestName(snap_.testTouch),
        selfTestName(snap_.testBtn), selfTestName(snap_.testBuzzer),
        selfTestName(snap_.testBatt), selfTestName(snap_.testNvs),
        (unsigned)snap_.touchHits, (unsigned)snap_.btnHits,
        (unsigned long)errors_.totalSeen);

    uint8_t lim = (errors_.count < 5) ? errors_.count : 5;
    for (uint8_t i = 0; i < lim; i++) {
      const DiagErrorEntry* e = errors_.recent(i);
      if (!e) break;
      app("%s{\"n\":\"%s\",\"s\":\"%s\",\"c\":%u,\"u\":%lu}",
          (i > 0) ? "," : "", e->note,
          healthStatusName((HealthStatus)e->severity),
          (unsigned)e->count, (unsigned long)e->uptimeSec);
    }
    app("]}");
    return (int)pos;
  }

  void recordEvent(DiagEventCode code, HealthStatus sev, uint32_t upSec, const char* note) {
    bool added = errors_.record(code, sev, upSec, note);
    if (added && code != DEVT_RECOVERED) {
      if (blob_.totalErrors < 65535U) blob_.totalErrors++;
      blob_.lastErrCode      = (uint8_t)code;
      blob_.lastErrUptimeSec = upSec;
      markBlobDirty(millis());
    }
  }

private:
  void sampleNow(uint32_t nowMs) {
    lastSampleMs_ = nowMs;
    uint32_t upSec = nowMs / 1000UL;

    // 1. Real ESP32-C3 Memory & Flash Telemetry
    snap_.freeHeap        = ESP.getFreeHeap();
    snap_.minFreeHeap     = ESP.getMinFreeHeap();
    snap_.maxAllocBlock   = ESP.getMaxAllocHeap();
    snap_.sketchBytes     = ESP.getSketchSize();
    snap_.freeSketchBytes = ESP.getFreeSketchSpace();
    snap_.uptimeSec       = upSec;
    snap_.memSampled      = true;
    HealthStatus prevMem  = snap_.memHealth;
    snap_.memHealth       = classifyMemoryHealth(snap_.freeHeap, snap_.maxAllocBlock);
    if (snap_.memHealth == HEALTH_CRITICAL && prevMem != HEALTH_CRITICAL) {
      recordEvent(DEVT_HEAP_CRIT, HEALTH_CRITICAL, upSec, "Heap < 14KB");
    } else if (snap_.memHealth == HEALTH_WARNING && prevMem < HEALTH_WARNING) {
      recordEvent((snap_.maxAllocBlock < MAXBLK_WARN_BYTES) ? DEVT_MAXBLK_WARN : DEVT_HEAP_WARN,
                  HEALTH_WARNING, upSec, "Low Heap/Blk");
    } else if (snap_.memHealth == HEALTH_HEALTHY && prevMem >= HEALTH_WARNING) {
      recordEvent(DEVT_RECOVERED, HEALTH_HEALTHY, upSec, "Heap OK");
    }

    // 2. Connectivity State (Existing Wi-Fi & BLE managers — zero private SSID/password logging!)
    if (refs_.wifi) {
      WifiMod::WifiStatusInfo wi = refs_.wifi->getInfo();
      uint8_t prevW     = snap_.wifiState;
      snap_.wifiState   = (uint8_t)wi.state;
      snap_.wifiRssi    = wi.rssi;
      snap_.connSampled = true;
      if (snap_.wifiState == (uint8_t)WifiMod::WIFI_STATE_FAILED && prevW != snap_.wifiState) {
        recordEvent(DEVT_WIFI_FAIL, HEALTH_WARNING, upSec, "WiFi Failed");
      } else if (prevW == (uint8_t)WifiMod::WIFI_STATE_CONNECTED &&
                 snap_.wifiState != (uint8_t)WifiMod::WIFI_STATE_CONNECTED) {
        recordEvent(DEVT_WIFI_DISCONN, HEALTH_ATTENTION, upSec, "WiFi Dropped");
      } else if (prevW == (uint8_t)WifiMod::WIFI_STATE_FAILED &&
                 snap_.wifiState == (uint8_t)WifiMod::WIFI_STATE_CONNECTED) {
        recordEvent(DEVT_RECOVERED, HEALTH_HEALTHY, upSec, "WiFi Restored");
      }
    }
    if (refs_.ble) {
      bool prevB = snap_.bleConnected;
      snap_.bleConnected = refs_.ble->isConnected();
      snap_.connSampled  = true;
      if (prevB && !snap_.bleConnected) {
        recordEvent(DEVT_BLE_DISCONN, HEALTH_ATTENTION, upSec, "BLE Disconn");
      }
    }
    snap_.connHealth = classifyConnectivityHealth(snap_.connSampled, snap_.wifiState, snap_.bleConnected);

    // 3. Battery Telemetry (Existing BatteryModule — honest USB/uncalibrated reporting!)
    if (refs_.battery) {
      const BatteryMod::BatteryTelemetry& bt = refs_.battery->telemetry();
      uint8_t prevBS        = snap_.battState;
      snap_.battSampled     = true;
      snap_.battSensorValid = bt.sensorValid;
      snap_.battMockActive  = bt.mockActive;
      snap_.battState       = (uint8_t)bt.state;
      snap_.battRawV        = bt.rawVolts;
      snap_.battFiltV       = bt.filteredVolts;
      if (bt.state == BatteryMod::BATT_CRITICAL_SHUTDOWN && prevBS != (uint8_t)bt.state) {
        recordEvent(DEVT_BATT_CRIT, HEALTH_CRITICAL, upSec, "Batt Critical");
      } else if (bt.state == BatteryMod::BATT_LOW_WARNING && prevBS != (uint8_t)bt.state) {
        recordEvent(DEVT_BATT_LOW, HEALTH_WARNING, upSec, "Batt Low");
      }
    }
    snap_.battHealth = classifyBatteryHealth(snap_.battSampled, snap_.battSensorValid,
                                             snap_.battMockActive, snap_.battState);

    recomputeOverall();
  }

  void recomputeOverall() {
    snap_.overall   = classifyOverallHealth(snap_);
    snap_.nvsDirty  = dirty_;
    snap_.nvsWrites = writeCount_;
  }

  void loadSummary() {
    blob_ = DiagBlob{};
    blob_.version = SCHEMA_VERSION;
    Preferences p;
    if (p.begin(NVS_NAMESPACE, true)) {
      if (p.isKey("blob") && p.getBytesLength("blob") == sizeof(DiagBlob)) {
        DiagBlob tmp;
        if (p.getBytes("blob", &tmp, sizeof(tmp)) == sizeof(tmp) &&
            tmp.version == SCHEMA_VERSION &&
            tmp.checksum == computeDiagChecksum(tmp)) {
          blob_ = tmp;
        }
      }
      p.end();
    }
    blob_.checksum = computeDiagChecksum(blob_);
    lastCommitted_ = blob_;
    dirty_         = false;
  }

  void markBlobDirty(uint32_t nowMs) {
    blob_.version  = SCHEMA_VERSION;
    blob_.checksum = computeDiagChecksum(blob_);
    if (memcmp(&blob_, &lastCommitted_, sizeof(DiagBlob)) == 0) {
      dirty_ = false;
      return;
    }
    dirty_       = true;
    lastDirtyMs_ = nowMs;
    snap_.nvsDirty = true;
  }

  bool commitSummary(uint32_t nowMs) {
    blob_.checksum = computeDiagChecksum(blob_);
    if (memcmp(&blob_, &lastCommitted_, sizeof(DiagBlob)) == 0) {
      dirty_ = false;
      snap_.nvsDirty = false;
      return false;
    }
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, false)) {
      snap_.nvsProbeOk = false;
      snap_.testNvs    = TEST_FAIL;
      return false;
    }
    size_t wrote = p.putBytes("blob", &blob_, sizeof(blob_));
    p.end();
    if (wrote != sizeof(blob_)) return false;

    lastCommitted_ = blob_;
    dirty_         = false;
    lastWriteMs_   = nowMs;
    writeCount_++;
    snap_.nvsDirty  = false;
    snap_.nvsWrites = writeCount_;
    Serial.printf("[DIAG-NVS] Committed boot=#%lu abn=%u errs=%u (writes=%lu)\n",
                  (unsigned long)blob_.bootCount, (unsigned)blob_.abnormalResets,
                  (unsigned)blob_.totalErrors, (unsigned long)writeCount_);
    return true;
  }

  Refs         refs_;
  DiagSnapshot snap_;
  DiagErrorLog errors_;
  DiagBlob     blob_;
  DiagBlob     lastCommitted_;
  bool         dirty_              = false;
  bool         prevOledFailed_     = false;
  uint32_t     lastSampleMs_       = 0;
  uint32_t     lastDirtyMs_        = 0;
  uint32_t     lastWriteMs_        = 0;
  uint32_t     writeCount_         = 0;
  uint32_t     oledPatternUntilMs_ = 0;
};

} // namespace DiagMod
