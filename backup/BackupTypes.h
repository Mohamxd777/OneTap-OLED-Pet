#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

// ============================================================================
// backup/BackupTypes.h
// DeskBuddy Phase 7 — Versioned Local Save & Restore Format & Pure Helpers.
//
// Host-testable (zero Arduino/ESP32 dependency in this header!) so GitHub CI
// can compile and verify checksum, hex codec, and validation logic natively.
//
// SECURITY: Wi-Fi credentials ("wifi_cfg") and secrets.h are NEVER part of
// any backup section or export envelope.
// ============================================================================

namespace BackupMod {

static constexpr const char* BACKUP_MAGIC      = "DB_BAK";
static constexpr uint8_t     BACKUP_VERSION    = 1;
static constexpr const char* BACKUP_COMPAT     = "ESP32C3_V2";
static constexpr uint8_t     BACKUP_SEC_COUNT  = 10;
static constexpr uint16_t    BACKUP_ALL_MASK   = 0x03FF; // 10 progression sections (bits 0..9)

enum BackupSectionBit : uint8_t {
  BSEC_EVO   = 0, // Evolution stage, level, total XP
  BSEC_PERS  = 1, // Personality & habit memory
  BSEC_PROG  = 2, // 14 Achievements x 4 Tiers (56 tiers) & Daily Missions
  BSEC_CUST  = 3, // Themes, accessories, eyes, idle prefs
  BSEC_BOSS  = 4, // 3 Boss Arena records & combos
  BSEC_WORLD = 5, // 5 Living World areas & secrets
  BSEC_ARC   = 6, // Arcade Championships, modifiers & Secret Vault
  BSEC_LEG   = 7, // Bond, 14 Museum exhibits & 5 Story chapters
  BSEC_GHOST = 8, // 9 Personal Ghost Rival records & pace curves
  BSEC_HS    = 9  // 11 Normal 1P high scores (hs0..hs10)
};

enum RestoreState : uint8_t {
  RSTATE_READY            = 0,
  RSTATE_AWAITING_CONFIRM = 1,
  RSTATE_IN_PROGRESS      = 2,
  RSTATE_COMPLETED        = 3,
  RSTATE_REJECTED         = 4
};

inline const char* restoreStateName(RestoreState s) {
  switch (s) {
    case RSTATE_AWAITING_CONFIRM: return "AWAITING_CONFIRM";
    case RSTATE_IN_PROGRESS:      return "IN_PROGRESS";
    case RSTATE_COMPLETED:        return "COMPLETED";
    case RSTATE_REJECTED:         return "REJECTED";
    default:                      return "READY";
  }
}

struct BackupPreview {
  bool     valid        = false;
  uint8_t  formatVer    = 0;
  uint16_t sectionMask  = 0;
  uint8_t  sectionCount = 0;
  uint32_t dayKey       = 0;
  uint16_t evoLvl       = 1;
  uint32_t evoXp        = 0;
  uint8_t  achDone      = 0;
  uint8_t  tiersDone    = 0;
  uint16_t bondPts      = 0;
  uint8_t  exhibits     = 0;
  uint8_t  stories      = 0;
  uint8_t  ghosts       = 0;
  char     compat[16]   = "";
  char     crcHex[10]   = "";
  char     reason[44]   = "Ready";
};

// --- Pure FNV-1a 32-bit Incremental Checksum ---
static constexpr uint32_t FNV1A_INIT = 2166136261UL;

inline uint32_t fnv1aUpdate(uint32_t h, const void* data, size_t len) {
  const uint8_t* p = reinterpret_cast<const uint8_t*>(data);
  for (size_t i = 0; i < len; i++) {
    h ^= p[i];
    h *= 16777619UL;
  }
  return h;
}

inline uint32_t fnv1aUpdateStr(uint32_t h, const char* s) {
  if (!s) return h;
  return fnv1aUpdate(h, s, strlen(s));
}

// --- Pure Lowercase Hex Codec (Zero Heap) ---
inline void bytesToHex(const uint8_t* src, size_t len, char* dst) {
  static const char kHexChars[] = "0123456789abcdef";
  for (size_t i = 0; i < len; i++) {
    dst[i * 2]     = kHexChars[(src[i] >> 4) & 0x0F];
    dst[i * 2 + 1] = kHexChars[src[i] & 0x0F];
  }
  dst[len * 2] = '\0';
}

inline int hexNibble(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
  if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
  return -1;
}

inline bool hexToBytes(const char* hex, size_t hexLen, uint8_t* dst, size_t expectedBytes) {
  if (!hex || !dst || hexLen != expectedBytes * 2U) return false;
  for (size_t i = 0; i < expectedBytes; i++) {
    int hi = hexNibble(hex[i * 2]);
    int lo = hexNibble(hex[i * 2 + 1]);
    if (hi < 0 || lo < 0) return false;
    dst[i] = (uint8_t)((hi << 4) | lo);
  }
  return true;
}

inline bool parseHexU32(const char* hex, uint32_t& out) {
  if (!hex || strlen(hex) != 8) return false;
  uint32_t v = 0;
  for (uint8_t i = 0; i < 8; i++) {
    int n = hexNibble(hex[i]);
    if (n < 0) return false;
    v = (v << 4) | (uint32_t)n;
  }
  out = v;
  return true;
}

// --- Lightweight Zero-Heap JSON Field Extractors for Fixed Backup Envelope ---
inline bool extractJsonString(const char* json, size_t jsonLen, const char* key,
                              const char*& valStartOut, size_t& valLenOut) {
  char pat[28];
  size_t kLen = strlen(key);
  if (kLen + 4 >= sizeof(pat)) return false;
  pat[0] = '"';
  memcpy(pat + 1, key, kLen);
  pat[1 + kLen] = '"';
  pat[2 + kLen] = ':';
  pat[3 + kLen] = '\0';

  const char* p = strstr(json, pat);
  if (!p) return false;
  p += strlen(pat);
  while ((size_t)(p - json) < jsonLen && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) p++;
  if ((size_t)(p - json) >= jsonLen || *p != '"') return false;
  p++;
  const char* start = p;
  while ((size_t)(p - json) < jsonLen && *p != '"') {
    if (*p == '\\') return false; // Hex/magic strings never contain escapes
    p++;
  }
  if ((size_t)(p - json) >= jsonLen || *p != '"') return false;
  valStartOut = start;
  valLenOut   = (size_t)(p - start);
  return true;
}

inline bool extractJsonUInt(const char* json, size_t jsonLen, const char* key, uint32_t& out) {
  char pat[28];
  size_t kLen = strlen(key);
  if (kLen + 4 >= sizeof(pat)) return false;
  pat[0] = '"';
  memcpy(pat + 1, key, kLen);
  pat[1 + kLen] = '"';
  pat[2 + kLen] = ':';
  pat[3 + kLen] = '\0';

  const char* p = strstr(json, pat);
  if (!p) return false;
  p += strlen(pat);
  while ((size_t)(p - json) < jsonLen && (*p == ' ' || *p == '\t')) p++;
  if ((size_t)(p - json) >= jsonLen || *p < '0' || *p > '9') return false;
  uint32_t v = 0;
  while ((size_t)(p - json) < jsonLen && *p >= '0' && *p <= '9') {
    v = v * 10UL + (uint32_t)(*p - '0');
    p++;
  }
  out = v;
  return true;
}

inline bool extractJsonIntArray(const char* json, size_t jsonLen, const char* key,
                                int32_t* outArr, uint8_t count) {
  char pat[28];
  size_t kLen = strlen(key);
  if (kLen + 4 >= sizeof(pat)) return false;
  pat[0] = '"';
  memcpy(pat + 1, key, kLen);
  pat[1 + kLen] = '"';
  pat[2 + kLen] = ':';
  pat[3 + kLen] = '\0';

  const char* p = strstr(json, pat);
  if (!p) return false;
  p += strlen(pat);
  while ((size_t)(p - json) < jsonLen && (*p == ' ' || *p == '\t')) p++;
  if ((size_t)(p - json) >= jsonLen || *p != '[') return false;
  p++;
  for (uint8_t i = 0; i < count; i++) {
    while ((size_t)(p - json) < jsonLen && (*p == ' ' || *p == '\t' || *p == ',')) p++;
    bool neg = false;
    if ((size_t)(p - json) < jsonLen && *p == '-') { neg = true; p++; }
    if ((size_t)(p - json) >= jsonLen || *p < '0' || *p > '9') return false;
    int32_t v = 0;
    while ((size_t)(p - json) < jsonLen && *p >= '0' && *p <= '9') {
      v = v * 10 + (*p - '0');
      p++;
    }
    outArr[i] = neg ? -v : v;
  }
  return true;
}

} // namespace BackupMod
