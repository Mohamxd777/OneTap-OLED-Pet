#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

// ============================================================================
// studio/PixelWorkshopTypes.h
// DeskBuddy Evolution Phase 22 (Part A) — Pixel Workshop Backend Types.
//
// Pure C++17 portable display-profile abstraction, exact 128x64 monochrome
// bitmap validation, bounded chunked transfer state machine, incremental
// FNV-1a integrity verification, and safe slot header structures.
//
// Rules:
//   - Current hardware is strictly SSD1306 128x64 1-bit monochrome (1024 B).
//   - Display profile separates decoding from rendering without inventing
//     unknown future controllers or claiming unsupported color modes.
//   - Images are stored in bounded LittleFS slots on the 896 KB `spiffs`
//     partition — NEVER stored in the 20 KB NVS partition!
// ============================================================================

namespace StudioMod {

static constexpr uint32_t PX_HEADER_MAGIC     = 0x50584231UL; // 'PXB1'
static constexpr uint8_t  PX_SCHEMA_VERSION   = 1;
static constexpr uint16_t PX_OLED_WIDTH       = 128;
static constexpr uint16_t PX_OLED_HEIGHT      = 64;
static constexpr uint16_t PX_FRAME_BYTES      = (PX_OLED_WIDTH * PX_OLED_HEIGHT) / 8U; // 1024 B
static constexpr uint16_t PX_CHUNK_BYTES      = 128;          // Fixed bounded transfer chunk
static constexpr uint8_t  PX_CHUNKS_PER_FRAME = (uint8_t)(PX_FRAME_BYTES / PX_CHUNK_BYTES); // 8
static constexpr uint8_t  PX_MAX_SLOTS        = 4;            // 4 bounded custom artwork slots
static constexpr uint32_t PX_XFER_TIMEOUT_MS  = 15000UL;      // 15s timeout cleans stale transfer
static constexpr uint8_t  PX_NAME_MAX         = 16;

enum DisplayProfileId : uint8_t {
  DPROF_SSD1306_128X64_MONO = 0, // Active verified hardware
  DPROF_COUNT               = 1  // No fabricated future color/resolution profiles!
};

struct DisplayProfileSpec {
  DisplayProfileId id;
  const char*      code;
  uint16_t         width;
  uint16_t         height;
  uint8_t          bpp;
  bool             colorSupported;
  uint16_t         frameBytes;
};

static constexpr DisplayProfileSpec DISPLAY_PROFILES[DPROF_COUNT] = {
  { DPROF_SSD1306_128X64_MONO, "ssd1306_128x64_mono1", 128, 64, 1, false, PX_FRAME_BYTES }
};

enum PixelError : uint8_t {
  PX_OK               = 0,
  PX_ERR_BAD_SLOT     = 1,
  PX_ERR_BAD_PROFILE  = 2,
  PX_ERR_BAD_DIMS     = 3,
  PX_ERR_OVERSIZED    = 4,
  PX_ERR_BUSY         = 5,
  PX_ERR_NO_XFER      = 6,
  PX_ERR_BAD_XFER_ID  = 7,
  PX_ERR_CHUNK_ORDER  = 8,
  PX_ERR_CHUNK_SIZE   = 9,
  PX_ERR_INCOMPLETE   = 10,
  PX_ERR_CRC_MISMATCH = 11,
  PX_ERR_STORAGE_IO   = 12,
  PX_ERR_TIMEOUT      = 13,
  PX_ERR_CONFLICT_409 = 14
};

// 32-byte verified file header prepended to each 1024-byte slot file (/px/slot_N.pxb)
struct PixelSlotHeader {
  uint32_t magic       = PX_HEADER_MAGIC;
  uint8_t  version     = PX_SCHEMA_VERSION;
  uint8_t  profileId   = (uint8_t)DPROF_SSD1306_128X64_MONO;
  uint16_t width       = PX_OLED_WIDTH;
  uint16_t height      = PX_OLED_HEIGHT;
  uint16_t payloadSize = PX_FRAME_BYTES;
  uint32_t payloadCrc  = 0;
  char     name[PX_NAME_MAX] = {};
};

struct PixelTransferMeta {
  uint8_t  slot        = 0;
  uint8_t  profileId   = (uint8_t)DPROF_SSD1306_128X64_MONO;
  uint16_t width       = PX_OLED_WIDTH;
  uint16_t height      = PX_OLED_HEIGHT;
  uint16_t totalBytes  = PX_FRAME_BYTES;
  uint32_t expectedCrc = 0;
  char     name[PX_NAME_MAX] = {};
};

struct PixelTransferSession {
  bool              active        = false;
  uint32_t          xferId        = 0;
  PixelTransferMeta meta          = {};
  uint8_t           nextChunkIdx  = 0;
  uint16_t          receivedBytes = 0;
  uint32_t          runningCrc    = 2166136261UL;
  uint32_t          lastActivityMs= 0;
};

// ============================================================================
// Pure C++17 Validation & Incremental FNV-1a Helpers
// ============================================================================

inline const char* pixelErrorName(PixelError e) {
  static const char* const NAMES[] = {
    "ok", "bad_slot", "bad_profile", "bad_dims", "oversized", "busy",
    "no_xfer", "bad_xfer_id", "chunk_order", "chunk_size", "incomplete",
    "crc_mismatch", "storage_io", "timeout", "conflict_409"
  };
  return ((uint8_t)e < (sizeof(NAMES) / sizeof(NAMES[0]))) ? NAMES[(uint8_t)e] : "err";
}

inline uint32_t fnv1aUpdate(uint32_t h, const uint8_t* data, size_t len) {
  for (size_t i = 0; i < len; i++) {
    h ^= data[i];
    h *= 16777619UL;
  }
  return h;
}

inline uint32_t fnv1aFull(const uint8_t* data, size_t len) {
  return fnv1aUpdate(2166136261UL, data, len);
}

inline void sanitizeShortName(char* dst, size_t dstCap, const char* src, const char* fallback) {
  if (!dst || dstCap == 0) return;
  size_t w = 0;
  if (src) {
    for (size_t i = 0; src[i] != '\0' && (w + 1U) < dstCap; i++) {
      unsigned char c = (unsigned char)src[i];
      if (c >= 0x20 && c <= 0x7E && c != '"' && c != '\\') dst[w++] = (char)c;
    }
  }
  dst[w] = '\0';
  if (w == 0 && fallback) {
    strncpy(dst, fallback, dstCap - 1U);
    dst[dstCap - 1U] = '\0';
  }
}

inline PixelError validatePixelMeta(const PixelTransferMeta& m) {
  if (m.slot >= PX_MAX_SLOTS) return PX_ERR_BAD_SLOT;
  if (m.profileId >= (uint8_t)DPROF_COUNT) return PX_ERR_BAD_PROFILE;
  const DisplayProfileSpec& spec = DISPLAY_PROFILES[m.profileId];
  if (m.totalBytes > spec.frameBytes) return PX_ERR_OVERSIZED;
  if (m.width != spec.width || m.height != spec.height || m.totalBytes != spec.frameBytes) {
    return PX_ERR_BAD_DIMS;
  }
  return PX_OK;
}

inline bool validateSlotHeader(const PixelSlotHeader& h) {
  if (h.magic != PX_HEADER_MAGIC || h.version != PX_SCHEMA_VERSION) return false;
  if (h.profileId >= (uint8_t)DPROF_COUNT) return false;
  const DisplayProfileSpec& spec = DISPLAY_PROFILES[h.profileId];
  return (h.width == spec.width && h.height == spec.height && h.payloadSize == spec.frameBytes);
}

inline PixelError beginTransferState(PixelTransferSession& s, const PixelTransferMeta& meta,
                                     uint32_t& xferCounter, uint32_t nowMs) {
  if (s.active && (uint32_t)(nowMs - s.lastActivityMs) < PX_XFER_TIMEOUT_MS) {
    return PX_ERR_BUSY;
  }
  PixelError err = validatePixelMeta(meta);
  if (err != PX_OK) return err;

  s = PixelTransferSession{};
  s.active         = true;
  s.xferId         = ++xferCounter;
  s.meta           = meta;
  sanitizeShortName(s.meta.name, PX_NAME_MAX, meta.name, "Artwork");
  s.nextChunkIdx   = 0;
  s.receivedBytes  = 0;
  s.runningCrc     = 2166136261UL;
  s.lastActivityMs = nowMs;
  return PX_OK;
}

inline PixelError acceptTransferChunkState(PixelTransferSession& s, uint32_t xferId,
                                           uint8_t chunkIdx, const uint8_t* data,
                                           uint16_t len, uint32_t nowMs) {
  if (!s.active) return PX_ERR_NO_XFER;
  if ((uint32_t)(nowMs - s.lastActivityMs) >= PX_XFER_TIMEOUT_MS) {
    s.active = false;
    return PX_ERR_TIMEOUT;
  }
  if (xferId != s.xferId) return PX_ERR_BAD_XFER_ID;
  if (chunkIdx != s.nextChunkIdx || chunkIdx >= PX_CHUNKS_PER_FRAME) return PX_ERR_CHUNK_ORDER;
  if (!data || len == 0 || len > PX_CHUNK_BYTES) return PX_ERR_CHUNK_SIZE;
  if ((uint32_t)s.receivedBytes + (uint32_t)len > (uint32_t)s.meta.totalBytes) return PX_ERR_OVERSIZED;

  s.runningCrc     = fnv1aUpdate(s.runningCrc, data, len);
  s.receivedBytes  = (uint16_t)(s.receivedBytes + len);
  s.nextChunkIdx++;
  s.lastActivityMs = nowMs;
  return PX_OK;
}

inline PixelError finalizeTransferState(PixelTransferSession& s, uint32_t xferId, uint32_t nowMs) {
  if (!s.active) return PX_ERR_NO_XFER;
  if ((uint32_t)(nowMs - s.lastActivityMs) >= PX_XFER_TIMEOUT_MS) {
    s.active = false;
    return PX_ERR_TIMEOUT;
  }
  if (xferId != s.xferId) return PX_ERR_BAD_XFER_ID;
  if (s.receivedBytes != s.meta.totalBytes) {
    s.active = false;
    return PX_ERR_INCOMPLETE;
  }
  if (s.runningCrc != s.meta.expectedCrc) {
    s.active = false;
    return PX_ERR_CRC_MISMATCH;
  }
  s.active = false;
  return PX_OK;
}

} // namespace StudioMod
