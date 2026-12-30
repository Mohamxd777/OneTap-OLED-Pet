#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

// ============================================================================
// recovery/RecoveryTypes.h
// DeskBuddy Evolution Phase 21 — Recovery & Safe Mode Core Types.
//
// Pure C++17 portable types, Safe Mode decision engine, deliberate dual-input
// entry guard, structured 4-state diagnostics (PASS / WARNING / FAILURE /
// NOT_CHECKED), safe config validation & defaults (strictly separated from
// player progression!), explicit confirmation tokens, nonessential module
// isolation masks, FNV-1a checksum recovery, and lossless V0 -> V1 migration.
// ============================================================================

namespace RecoveryMod {

static constexpr uint32_t RECOVERY_MAGIC_V0    = 0x52454330UL; // 'REC0'
static constexpr uint32_t RECOVERY_MAGIC_V1    = 0x52454331UL; // 'REC1'
static constexpr uint8_t  RECOVERY_VERSION     = 1;
static constexpr uint32_t SAFE_COMBO_HOLD_MS   = 1200UL;       // Deliberate GPIO4+GPIO5 boot hold
static constexpr uint8_t  BOOT_LOOP_THRESHOLD  = 3;            // Auto Safe Mode after 3 failed boots
static constexpr uint32_t HEALTHY_UPTIME_MS    = 15000UL;      // Clear boot-fail counter after 15s healthy
static constexpr uint32_t CONFIRM_WINDOW_MS    = 30000UL;      // Explicit confirmation expires in 30s

enum SafeModeReason : uint8_t {
  SAFE_NONE           = 0, // Normal startup
  SAFE_PHYSICAL_COMBO = 1, // Deliberate GPIO4 (Touch HIGH) + GPIO5 (Button LOW) >= 1200ms at boot
  SAFE_BOOT_LOOP      = 2, // Automatic boot-loop guard (>= 3 consecutive incomplete boots)
  SAFE_REQUESTED      = 3, // Explicit one-shot Safe Mode request
  SAFE_CRITICAL_ERR   = 4, // Critical core init failure (NVS or OLED failure)
  SAFE_REASON_COUNT   = 5
};

// Required 4-state structured diagnostic result (never fakes PASS for unchecked items!)
enum CheckStatus : uint8_t {
  CHK_NOT_CHECKED = 0,
  CHK_PASS        = 1,
  CHK_WARNING     = 2,
  CHK_FAILURE     = 3
};

enum RecoveryCheckId : uint8_t {
  RCHK_CORE_INIT     = 0, // Core init, reset reason, heap health & boot-loop guard
  RCHK_STORAGE_NVS   = 1, // Essential NVS availability ("mini_agent" & "rec_v1")
  RCHK_CONFIG_VALID  = 2, // Runtime/config validity (strictly separated from progression)
  RCHK_CRITICAL_MODS = 3, // Core & progression module startup + nonessential isolation state
  RCHK_DISPLAY_OLED  = 4, // SSD1306 128x64 I2C display init & ACK
  RCHK_INPUT_GPIO    = 5, // GPIO4 Touch & GPIO5 Push Button init & stuck-input check
  RCHK_BUZZER_AUDIO  = 6, // GPIO3 Buzzer driver init (acoustic playback NOT fabricated)
  RCHK_NET_COEX      = 7, // Wi-Fi (8.5 dBm) & BLE Consumer Control coexistence status
  RCHK_COUNT         = 8
};

// Nonessential module isolation flags (essential Pet/Games/Clock/Music/Backup/Net remain active!)
enum IsolationMask : uint16_t {
  ISO_NONE          = 0x0000U,
  ISO_LIFE          = 0x0001U, // Autonomous Life background reactions
  ISO_CONSTELLATION = 0x0002U, // Constellation periodic re-evaluation
  ISO_WORLD_EVENTS  = 0x0004U, // Living World ambient events
  ISO_SECRETS       = 0x0008U, // Home secret surprise triggers
  ISO_AUTO_MOOD     = 0x0010U, // Auto-cycling Home showcase animations
  ISO_HIGHLIGHTS    = 0x0020U, // Highlight snapshot capture
  ISO_SAFE_DEFAULT  = (ISO_LIFE | ISO_CONSTELLATION | ISO_WORLD_EVENTS | ISO_SECRETS | ISO_AUTO_MOOD)
};

// Config validation issue bitmask (strictly configuration, NEVER progression!)
enum ConfigIssueMask : uint16_t {
  CFG_OK              = 0x0000U,
  CFG_ERR_NVS_UNAVAIL = 0x0001U,
  CFG_ERR_FAV_TRACK   = 0x0002U, // fav_track outside valid 0..7 range
  CFG_ERR_TEMPO_BPM   = 0x0004U, // activeTempoBpm outside valid 60..200 range
  CFG_ERR_STUCK_INPUT = 0x0008U  // Physical input stuck active at normal boot
};

// Explicit confirmation operations (never auto-executed without confirmation!)
enum RecoveryOpKind : uint8_t {
  ROP_NONE             = 0,
  ROP_RESTORE_SAFE_CFG = 1, // Restores safe default config ONLY (preserves ALL progression!)
  ROP_ENTER_SAFE_MODE  = 2, // Schedules one-shot reboot into Safe Mode
  ROP_RESTART_NORMAL   = 3  // Clears Safe Mode & isolation and restarts normal boot
};

struct SafeDefaultConfig {
  bool     autoMood    = true;
  bool     dimMode     = false;
  bool     muted       = false;
  int32_t  favTrackIdx = 4;     // Tamally Maak (verified preserved default 0..7)
  uint16_t tempoBpm    = 118;
  bool     quickSleep  = false;
  bool     locked      = false;
};

struct ConfigAuditInput {
  bool     nvsOk       = false;
  int32_t  favTrackIdx = 4;
  uint16_t tempoBpm    = 118;
  bool     touchStuck  = false;
  bool     btnStuck    = false;
};

struct ConfigAuditResult {
  CheckStatus status    = CHK_NOT_CHECKED;
  uint16_t    issueMask = CFG_OK;
  const char* summary   = "Not checked";
};

struct CheckEntry {
  CheckStatus status = CHK_NOT_CHECKED;
  int32_t     code   = 0;
  char        detail[28] = "not_checked";
};

struct PendingConfirmation {
  RecoveryOpKind op        = ROP_NONE;
  uint32_t       token     = 0;
  uint32_t       createdMs = 0;
};

// Legacy V0 persisted recovery metadata layout for verified lossless migration
struct RecoveryBlobV0 {
  uint32_t magic;
  uint8_t  version;
  uint8_t  pendingSafeBoot;
  uint8_t  consecBootFails;
  uint8_t  lastSafeReason;
  uint16_t safeBootCount;
  uint16_t cfgRestoreCount;
  uint32_t checksum;
};

// Versioned V1 persisted recovery metadata stored atomically in isolated NVS "rec_v1"
struct RecoveryBlob {
  uint32_t magic           = RECOVERY_MAGIC_V1;
  uint8_t  version         = RECOVERY_VERSION;
  uint8_t  pendingSafeBoot = 0; // 1 = explicit one-shot Safe Mode on next boot
  uint8_t  consecBootFails = 0; // Incremented on boot start; cleared after 15s healthy uptime
  uint8_t  lastSafeReason  = SAFE_NONE;
  uint8_t  lastResetReason = 0;
  uint8_t  reserved0       = 0;
  uint16_t isolatedMask    = ISO_NONE; // Nonessential modules isolated due to failure
  uint16_t safeBootCount   = 0;
  uint16_t cfgRestoreCount = 0;
  uint32_t lastRestoreDay  = 0;
  uint32_t checksum        = 0;
};

// ============================================================================
// Pure C++17 Deterministic Helpers
// ============================================================================

inline const char* safeReasonName(SafeModeReason r) {
  switch (r) {
    case SAFE_PHYSICAL_COMBO: return "PhysicalCombo";
    case SAFE_BOOT_LOOP:      return "BootLoopGuard";
    case SAFE_REQUESTED:      return "Requested";
    case SAFE_CRITICAL_ERR:   return "CriticalInitErr";
    default:                  return "Normal";
  }
}

inline const char* checkStatusName(CheckStatus s) {
  switch (s) {
    case CHK_PASS:    return "PASS";
    case CHK_WARNING: return "WARNING";
    case CHK_FAILURE: return "FAILURE";
    default:          return "NOT_CHECKED";
  }
}

inline const char* checkIdKey(RecoveryCheckId id) {
  static const char* const KEYS[RCHK_COUNT] = {
    "core_init", "storage_nvs", "config_valid", "critical_mods",
    "display_oled", "input_gpio", "buzzer_audio", "net_coex"
  };
  return ((uint8_t)id < RCHK_COUNT) ? KEYS[(uint8_t)id] : "unknown";
}

inline const char* opKindName(RecoveryOpKind op) {
  switch (op) {
    case ROP_RESTORE_SAFE_CFG: return "restore_safe_cfg";
    case ROP_ENTER_SAFE_MODE:  return "enter_safe_mode";
    case ROP_RESTART_NORMAL:   return "restart_normal";
    default:                   return "none";
  }
}

inline uint32_t fnv1aRecBytes(const uint8_t* bytes, size_t len) {
  uint32_t h = 2166136261UL;
  for (size_t i = 0; i < len; i++) {
    h ^= bytes[i];
    h *= 16777619UL;
  }
  return h;
}

inline uint32_t computeRecoveryChecksum(const RecoveryBlob& b) {
  return fnv1aRecBytes(reinterpret_cast<const uint8_t*>(&b), offsetof(RecoveryBlob, checksum));
}

inline uint32_t computeRecoveryV0Checksum(const RecoveryBlobV0& b) {
  return fnv1aRecBytes(reinterpret_cast<const uint8_t*>(&b), offsetof(RecoveryBlobV0, checksum));
}

// Deliberate Safe Mode entry: BOTH GPIO4 Touch (HIGH) AND GPIO5 Push Button (LOW)
// must be held simultaneously for >= 1200ms — prevents single-button or brief accidental triggers!
inline bool evaluatePhysicalSafeCombo(bool touchHigh, bool btnLow, uint32_t heldMs) {
  return touchHigh && btnLow && (heldMs >= SAFE_COMBO_HOLD_MS);
}

inline SafeModeReason decideSafeModeOnBoot(const RecoveryBlob& b,
                                           bool physicalComboConfirmed,
                                           bool nvsOk,
                                           bool oledOk) {
  if (physicalComboConfirmed) return SAFE_PHYSICAL_COMBO;
  if (b.pendingSafeBoot != 0) return SAFE_REQUESTED;
  if (b.consecBootFails >= BOOT_LOOP_THRESHOLD) return SAFE_BOOT_LOOP;
  if (!nvsOk || !oledOk) return SAFE_CRITICAL_ERR;
  return SAFE_NONE;
}

inline SafeDefaultConfig buildSafeDefaultConfig() {
  return SafeDefaultConfig{};
}

inline ConfigAuditResult validateConfigValues(const ConfigAuditInput& in) {
  ConfigAuditResult r{};
  if (!in.nvsOk) r.issueMask |= CFG_ERR_NVS_UNAVAIL;
  if (in.favTrackIdx < 0 || in.favTrackIdx >= 8) r.issueMask |= CFG_ERR_FAV_TRACK;
  if (in.tempoBpm < 60 || in.tempoBpm > 200) r.issueMask |= CFG_ERR_TEMPO_BPM;
  if (in.touchStuck || in.btnStuck) r.issueMask |= CFG_ERR_STUCK_INPUT;

  if ((r.issueMask & CFG_ERR_NVS_UNAVAIL) != 0) {
    r.status  = CHK_FAILURE;
    r.summary = "nvs_unavail";
  } else if (r.issueMask != CFG_OK) {
    r.status  = CHK_WARNING;
    r.summary = ((r.issueMask & CFG_ERR_FAV_TRACK) != 0) ? "bad_fav_track"
              : (((r.issueMask & CFG_ERR_TEMPO_BPM) != 0) ? "bad_tempo" : "input_stuck");
  } else {
    r.status  = CHK_PASS;
    r.summary = "config_valid";
  }
  return r;
}

inline uint32_t stageRecoveryConfirmation(PendingConfirmation& p, RecoveryOpKind op, uint32_t nowMs) {
  if (op == ROP_NONE) {
    p = PendingConfirmation{};
    return 0;
  }
  p.op        = op;
  p.createdMs = nowMs;
  uint32_t mix = (nowMs ^ ((uint32_t)op * 2654435761UL)) & 0xFFFFUL;
  p.token     = 1000UL + (mix % 8999UL); // Deterministic 4-digit confirmation token (1000..9998)
  return p.token;
}

inline bool isConfirmationActive(const PendingConfirmation& p, uint32_t nowMs) {
  if (p.op == ROP_NONE || p.token == 0) return false;
  return (uint32_t)(nowMs - p.createdMs) < CONFIRM_WINDOW_MS;
}

inline RecoveryOpKind verifyAndConsumeConfirmation(PendingConfirmation& p, uint32_t token, uint32_t nowMs) {
  if (!isConfirmationActive(p, nowMs) || token == 0 || token != p.token) {
    if (!isConfirmationActive(p, nowMs)) p = PendingConfirmation{};
    return ROP_NONE;
  }
  RecoveryOpKind approved = p.op;
  p = PendingConfirmation{};
  return approved;
}

inline bool validateAndRecoverRecoveryBlob(RecoveryBlob& b) {
  bool ok = (b.magic == RECOVERY_MAGIC_V1) &&
            (b.version == RECOVERY_VERSION) &&
            (b.lastSafeReason < SAFE_REASON_COUNT) &&
            (b.pendingSafeBoot <= 1) &&
            (b.checksum == computeRecoveryChecksum(b));
  if (!ok) {
    b = RecoveryBlob{};
    b.checksum = computeRecoveryChecksum(b);
    return false;
  }
  return true;
}

inline bool migrateRecoveryV0ToV1(const RecoveryBlobV0& v0, RecoveryBlob& out) {
  if (v0.magic != RECOVERY_MAGIC_V0 || v0.version != 0 || v0.lastSafeReason >= SAFE_REASON_COUNT) {
    return false;
  }
  if (v0.checksum != computeRecoveryV0Checksum(v0)) return false;

  out = RecoveryBlob{};
  out.magic           = RECOVERY_MAGIC_V1;
  out.version         = RECOVERY_VERSION;
  out.pendingSafeBoot = (v0.pendingSafeBoot != 0) ? 1 : 0;
  out.consecBootFails = v0.consecBootFails;
  out.lastSafeReason  = v0.lastSafeReason;
  out.safeBootCount   = v0.safeBootCount;
  out.cfgRestoreCount = v0.cfgRestoreCount;
  out.checksum        = computeRecoveryChecksum(out);
  return true;
}

} // namespace RecoveryMod
