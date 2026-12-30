#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

// ============================================================================
// diagnostics/DiagnosticsTypes.h
// DeskBuddy Phase 12 — Hardware Health & Diagnostics Core Types.
//
// Host-testable (zero Arduino dependency!) so CI regression tests directly
// verify health classification thresholds, untested-never-healthy invariant,
// bounded error-history anti-flooding, and DiagBlob checksum integrity.
//
// Privacy & Honesty Guarantees:
//   - NEVER stores Wi-Fi credentials, SSIDs, or private network info.
//   - NEVER fabricates health percentage scores or calibrated battery claims.
//   - NEVER reports HEALTHY when a subsystem has not been tested/verified.
// ============================================================================

namespace DiagMod {

// --- 1. Clear Health Classification (No arbitrary scores!) ---
enum HealthStatus : uint8_t {
  HEALTH_UNKNOWN   = 0, // Untested or unavailable measurement
  HEALTH_HEALTHY   = 1, // Verified within safe operational thresholds
  HEALTH_ATTENTION = 2, // Minor notice (e.g., USB/uncal ADC, Wi-Fi offline, mild pressure)
  HEALTH_WARNING   = 3, // Elevated concern (low heap, low battery, failed link)
  HEALTH_CRITICAL  = 4  // Severe fault (OLED/NVS fail, critical heap/battery)
};

inline const char* healthStatusName(HealthStatus s) {
  switch (s) {
    case HEALTH_HEALTHY:   return "Healthy";
    case HEALTH_ATTENTION: return "Attention";
    case HEALTH_WARNING:   return "Warning";
    case HEALTH_CRITICAL:  return "Critical";
    default:               return "Unknown";
  }
}

// --- 2. Hardware Self-Test Status ---
enum SelfTestState : uint8_t {
  TEST_UNTESTED  = 0,
  TEST_PASS      = 1,
  TEST_ATTENTION = 2, // Usable with caveat (e.g., USB fallback ADC, muted buzzer)
  TEST_FAIL      = 3
};

inline const char* selfTestName(SelfTestState s) {
  switch (s) {
    case TEST_PASS:      return "PASS";
    case TEST_ATTENTION: return "ATTN";
    case TEST_FAIL:      return "FAIL";
    default:             return "UNTESTED";
  }
}

// --- 3. Bounded Diagnostic Error History ---
enum DiagEventCode : uint8_t {
  DEVT_NONE           = 0,
  DEVT_OLED_INIT_FAIL = 1,
  DEVT_OLED_I2C_FAIL  = 2,
  DEVT_NVS_INIT_FAIL  = 3,
  DEVT_NVS_WRITE_FAIL = 4,
  DEVT_WIFI_DISCONN   = 5,
  DEVT_WIFI_FAIL      = 6,
  DEVT_BLE_DISCONN    = 7,
  DEVT_HEAP_WARN      = 8,
  DEVT_HEAP_CRIT      = 9,
  DEVT_MAXBLK_WARN    = 10,
  DEVT_BATT_LOW       = 11,
  DEVT_BATT_CRIT      = 12,
  DEVT_ABNORMAL_RESET = 13,
  DEVT_RECOVERED      = 14
};

inline const char* diagEventName(DiagEventCode c) {
  switch (c) {
    case DEVT_OLED_INIT_FAIL: return "OLED Init Fail";
    case DEVT_OLED_I2C_FAIL:  return "OLED I2C Err";
    case DEVT_NVS_INIT_FAIL:  return "NVS Init Fail";
    case DEVT_NVS_WRITE_FAIL: return "NVS Write Err";
    case DEVT_WIFI_DISCONN:   return "WiFi Dropped";
    case DEVT_WIFI_FAIL:      return "WiFi Failed";
    case DEVT_BLE_DISCONN:    return "BLE Dropped";
    case DEVT_HEAP_WARN:      return "Low Heap";
    case DEVT_HEAP_CRIT:      return "Crit Heap";
    case DEVT_MAXBLK_WARN:    return "Heap Frag";
    case DEVT_BATT_LOW:       return "Batt Low";
    case DEVT_BATT_CRIT:      return "Batt Crit";
    case DEVT_ABNORMAL_RESET: return "Abn Reset";
    case DEVT_RECOVERED:      return "Recovered";
    default:                  return "None";
  }
}

static constexpr uint8_t  DIAG_ERR_CAP      = 8;
static constexpr uint32_t DIAG_DEDUP_SEC    = 15UL;

struct DiagErrorEntry {
  uint8_t  code      = (uint8_t)DEVT_NONE;
  uint8_t  severity  = (uint8_t)HEALTH_ATTENTION;
  uint16_t count     = 0;
  uint32_t uptimeSec = 0;
  char     note[20]  = "";
};

struct DiagErrorLog {
  DiagErrorEntry entries[DIAG_ERR_CAP];
  uint8_t        head      = 0; // Next write slot
  uint8_t        count     = 0; // Active entries (0..DIAG_ERR_CAP)
  uint32_t       totalSeen = 0;

  void clear() {
    head      = 0;
    count     = 0;
    totalSeen = 0;
    for (uint8_t i = 0; i < DIAG_ERR_CAP; i++) entries[i] = DiagErrorEntry{};
  }

  // Anti-flooding bounded recorder: coalesces consecutive or recent identical errors!
  bool record(DiagEventCode code, HealthStatus sev, uint32_t upSec, const char* shortNote) {
    if (code == DEVT_NONE) return false;
    totalSeen++;

    if (count > 0) {
      uint8_t lastSlot = (uint8_t)((head + DIAG_ERR_CAP - 1U) % DIAG_ERR_CAP);
      DiagErrorEntry& last = entries[lastSlot];
      if (last.code == (uint8_t)code && (upSec >= last.uptimeSec) &&
          ((upSec - last.uptimeSec) <= DIAG_DEDUP_SEC || last.count < 65535U)) {
        // Coalesce repeated identical error without flooding the ring!
        if (last.count < 65535U) last.count++;
        last.uptimeSec = upSec;
        if ((uint8_t)sev > last.severity) last.severity = (uint8_t)sev;
        return false; // Coalesced (not a brand-new slot)
      }
    }

    DiagErrorEntry& dst = entries[head];
    dst.code      = (uint8_t)code;
    dst.severity  = (uint8_t)sev;
    dst.count     = 1;
    dst.uptimeSec = upSec;
    dst.note[0]   = '\0';
    const char* src = (shortNote && shortNote[0]) ? shortNote : diagEventName(code);
    size_t n = strlen(src);
    if (n >= sizeof(dst.note)) n = sizeof(dst.note) - 1;
    memcpy(dst.note, src, n);
    dst.note[n] = '\0';

    head = (uint8_t)((head + 1U) % DIAG_ERR_CAP);
    if (count < DIAG_ERR_CAP) count++;
    return true; // New entry created
  }

  // Returns i-th most recent entry (0 = latest), or nullptr if out of range
  const DiagErrorEntry* recent(uint8_t idxFromLatest) const {
    if (idxFromLatest >= count) return nullptr;
    uint8_t slot = (uint8_t)((head + DIAG_ERR_CAP - 1U - idxFromLatest) % DIAG_ERR_CAP);
    return &entries[slot];
  }
};

// --- 4. Verified ESP32-C3 Health Classification Thresholds ---
static constexpr uint32_t HEAP_CRIT_BYTES      = 14000UL;
static constexpr uint32_t HEAP_WARN_BYTES      = 24000UL;
static constexpr uint32_t HEAP_ATTN_BYTES      = 32000UL;
static constexpr uint32_t MAXBLK_CRIT_BYTES    = 6000UL;
static constexpr uint32_t MAXBLK_WARN_BYTES    = 12000UL;
static constexpr uint32_t MAXBLK_ATTN_BYTES    = 20000UL;

inline HealthStatus classifyMemoryHealth(uint32_t freeHeap, uint32_t maxBlk) {
  if (freeHeap == 0 || maxBlk == 0) return HEALTH_UNKNOWN;
  if (freeHeap < HEAP_CRIT_BYTES || maxBlk < MAXBLK_CRIT_BYTES) return HEALTH_CRITICAL;
  if (freeHeap < HEAP_WARN_BYTES || maxBlk < MAXBLK_WARN_BYTES) return HEALTH_WARNING;
  if (freeHeap < HEAP_ATTN_BYTES || maxBlk < MAXBLK_ATTN_BYTES) return HEALTH_ATTENTION;
  return HEALTH_HEALTHY;
}

// Battery health: never claims calibrated battery health when sensorValid == false!
// battState matches BatteryMod::BatteryState (0=NORMAL,1=LOW_WARNING,2=CRITICAL_SHUTDOWN,3=CHARGING,4=FULL)
inline HealthStatus classifyBatteryHealth(bool sampled, bool sensorValid, bool mockActive, uint8_t battState) {
  if (!sampled) return HEALTH_UNKNOWN;
  if (battState == 2) return HEALTH_CRITICAL; // BATT_CRITICAL_SHUTDOWN
  if (battState == 1) return HEALTH_WARNING;  // BATT_LOW_WARNING
  if (!sensorValid || mockActive) return HEALTH_ATTENTION; // Uncalibrated / USB fallback / preview
  return HEALTH_HEALTHY;
}

// Connectivity health: wifiState matches WifiMod::WifiState (3=CONNECTED, 7=FAILED, 5=DISABLED_BATT)
inline HealthStatus classifyConnectivityHealth(bool checked, uint8_t wifiState, bool bleConnected) {
  if (!checked) return HEALTH_UNKNOWN;
  if (wifiState == 7) return HEALTH_WARNING;   // WIFI_STATE_FAILED
  if (wifiState == 3) return HEALTH_HEALTHY;   // WIFI_STATE_CONNECTED (BLE optional)
  if (bleConnected)   return HEALTH_ATTENTION; // Offline Wi-Fi but BLE active
  return HEALTH_ATTENTION;                     // Offline / scanning / AP portal
}

inline HealthStatus combineHealth(HealthStatus a, HealthStatus b) {
  // Worst known severity wins; UNKNOWN prevents reporting HEALTHY if paired with HEALTHY!
  if (a == HEALTH_CRITICAL || b == HEALTH_CRITICAL) return HEALTH_CRITICAL;
  if (a == HEALTH_WARNING  || b == HEALTH_WARNING)  return HEALTH_WARNING;
  if (a == HEALTH_ATTENTION || b == HEALTH_ATTENTION) return HEALTH_ATTENTION;
  if (a == HEALTH_UNKNOWN  || b == HEALTH_UNKNOWN)  return HEALTH_UNKNOWN;
  return HEALTH_HEALTHY;
}

struct DiagSnapshot {
  // Live measured telemetry (0 = unavailable where noted)
  uint32_t freeHeap        = 0;
  uint32_t minFreeHeap     = 0;
  uint32_t maxAllocBlock   = 0;
  uint32_t sketchBytes     = 0;
  uint32_t freeSketchBytes = 0;
  uint32_t uptimeSec       = 0;
  uint8_t  resetReason     = 0;
  uint32_t bootCount       = 0;
  uint16_t abnormalResets  = 0;

  // Subsystem verification states
  bool     oledInitOk      = false;
  uint8_t  oledAddr        = 0;
  bool     oledI2cAck      = false;
  bool     nvsInitOk       = false;
  bool     nvsProbeOk      = false;
  bool     memSampled      = false;
  bool     connSampled     = false;
  uint8_t  wifiState       = 0;
  int8_t   wifiRssi        = 0;
  bool     bleConnected    = false;
  bool     battSampled     = false;
  bool     battSensorValid = false;
  bool     battMockActive  = false;
  uint8_t  battState       = 0;
  float    battRawV        = 0.0f;
  float    battFiltV       = 0.0f;

  // Individual hardware self-test states (default TEST_UNTESTED!)
  SelfTestState testOled   = TEST_UNTESTED;
  SelfTestState testTouch  = TEST_UNTESTED;
  SelfTestState testBtn    = TEST_UNTESTED;
  SelfTestState testBuzzer = TEST_UNTESTED;
  SelfTestState testBatt   = TEST_UNTESTED;
  SelfTestState testNvs    = TEST_UNTESTED;
  uint16_t      touchHits  = 0;
  uint16_t      btnHits    = 0;

  // Derived statuses
  HealthStatus memHealth   = HEALTH_UNKNOWN;
  HealthStatus connHealth  = HEALTH_UNKNOWN;
  HealthStatus battHealth  = HEALTH_UNKNOWN;
  HealthStatus overall     = HEALTH_UNKNOWN;
  bool         nvsDirty    = false;
  uint32_t     nvsWrites   = 0;
};

inline HealthStatus classifyOverallHealth(const DiagSnapshot& s) {
  // Never report HEALTHY unless core checks (OLED init, NVS init, Memory) are actually verified!
  if (!s.memSampled || !s.connSampled || !s.battSampled) return HEALTH_UNKNOWN;

  HealthStatus h = HEALTH_HEALTHY;
  if (!s.oledInitOk)                     h = combineHealth(h, HEALTH_CRITICAL);
  else if (s.testOled == TEST_FAIL)      h = combineHealth(h, HEALTH_CRITICAL);
  else if (!s.oledI2cAck)                h = combineHealth(h, HEALTH_UNKNOWN);

  if (!s.nvsInitOk)                      h = combineHealth(h, HEALTH_CRITICAL);
  else if (s.testNvs == TEST_FAIL)       h = combineHealth(h, HEALTH_WARNING);

  h = combineHealth(h, s.memHealth);
  h = combineHealth(h, s.connHealth);
  h = combineHealth(h, s.battHealth);

  if (s.testTouch == TEST_FAIL || s.testBtn == TEST_FAIL || s.testBuzzer == TEST_FAIL) {
    h = combineHealth(h, HEALTH_WARNING);
  }
  return h;
}

// --- 5. Minimal Persisted Diagnostic Summary Blob (isolated NVS "diag_v1") ---
struct DiagBlob {
  uint8_t  version          = 1;
  uint8_t  lastResetReason  = 0;
  uint8_t  lastErrCode      = 0;
  uint8_t  reserved0        = 0;
  uint32_t bootCount        = 0;
  uint16_t abnormalResets   = 0;
  uint16_t totalErrors      = 0;
  uint32_t lastErrUptimeSec = 0;
  uint32_t checksum         = 0;
};

inline uint32_t computeDiagChecksum(const DiagBlob& b) {
  const uint8_t* p = reinterpret_cast<const uint8_t*>(&b);
  size_t len = sizeof(DiagBlob) - sizeof(b.checksum);
  uint32_t h = 2166136261UL;
  for (size_t i = 0; i < len; i++) {
    h ^= p[i];
    h *= 16777619UL;
  }
  return h;
}

} // namespace DiagMod
