#pragma once
#include <Arduino.h>
#include <LittleFS.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <stdarg.h>
#include "PixelWorkshopTypes.h"

// ============================================================================
// studio/PixelWorkshopModule.h
// DeskBuddy Evolution Phase 22 (Part A) — Pixel Workshop Backend Manager.
//
// Stores bounded 128x64 monochrome artwork slots in LittleFS on the 896 KB
// `spiffs` partition (ZERO large images in NVS!). Streams incoming 128-byte
// chunks directly to `/px/xfer.tmp` with incremental FNV-1a verification and
// atomic slot replacement. Minimal OLED render only in Pet Mode (dismissed
// immediately by any physical touch/button press; never interrupts gameplay!).
// ============================================================================

namespace StudioMod {

class PixelWorkshopModule {
public:
  static constexpr const char* TEMP_PATH = "/px/xfer.tmp";

  void begin(bool fsReady) {
    fsReady_ = fsReady;
    activeSlot_ = -1;
    if (fsReady_) {
      if (!LittleFS.exists("/px")) LittleFS.mkdir("/px");
      if (LittleFS.exists(TEMP_PATH)) LittleFS.remove(TEMP_PATH);
      refreshSlotIndex();
    }
    Serial.printf("[PIXEL] Ready fs=%d slots=%u/%u prof=%s\n",
                  fsReady_ ? 1 : 0, (unsigned)usedSlotCount(), (unsigned)PX_MAX_SLOTS,
                  DISPLAY_PROFILES[0].code);
  }

  void service(uint32_t nowMs) {
    if (session_.active && (uint32_t)(nowMs - session_.lastActivityMs) >= PX_XFER_TIMEOUT_MS) {
      cancelTransfer("timeout");
    }
  }

  PixelError startTransfer(const PixelTransferMeta& meta, uint32_t nowMs, uint32_t* outXferId = nullptr) {
    if (outXferId) *outXferId = 0;
    if (!fsReady_) return PX_ERR_STORAGE_IO;
    PixelError err = beginTransferState(session_, meta, xferSeq_, nowMs);
    if (err != PX_OK) return err;

    if (LittleFS.exists(TEMP_PATH)) LittleFS.remove(TEMP_PATH);
    File f = LittleFS.open(TEMP_PATH, FILE_WRITE);
    if (!f) {
      session_.active = false;
      return PX_ERR_STORAGE_IO;
    }
    PixelSlotHeader hdr{};
    hdr.profileId   = session_.meta.profileId;
    hdr.width       = session_.meta.width;
    hdr.height      = session_.meta.height;
    hdr.payloadSize = session_.meta.totalBytes;
    hdr.payloadCrc  = session_.meta.expectedCrc;
    strncpy(hdr.name, session_.meta.name, PX_NAME_MAX - 1);
    size_t w = f.write(reinterpret_cast<const uint8_t*>(&hdr), sizeof(PixelSlotHeader));
    f.close();
    if (w != sizeof(PixelSlotHeader)) {
      LittleFS.remove(TEMP_PATH);
      session_.active = false;
      return PX_ERR_STORAGE_IO;
    }
    if (outXferId) *outXferId = session_.xferId;
    return PX_OK;
  }

  PixelError writeChunk(uint32_t xferId, uint8_t chunkIdx, const uint8_t* data,
                        uint16_t len, uint32_t nowMs) {
    if (!fsReady_) return PX_ERR_STORAGE_IO;
    PixelError err = acceptTransferChunkState(session_, xferId, chunkIdx, data, len, nowMs);
    if (err != PX_OK) {
      if (!session_.active && LittleFS.exists(TEMP_PATH)) LittleFS.remove(TEMP_PATH);
      return err;
    }
    File f = LittleFS.open(TEMP_PATH, FILE_APPEND);
    if (!f) {
      cancelTransfer("io_open");
      return PX_ERR_STORAGE_IO;
    }
    size_t w = f.write(data, len);
    f.close();
    if (w != len) {
      cancelTransfer("io_write");
      return PX_ERR_STORAGE_IO;
    }
    return PX_OK;
  }

  PixelError completeTransfer(uint32_t xferId, uint32_t nowMs) {
    if (!fsReady_) return PX_ERR_STORAGE_IO;
    uint8_t slot = session_.meta.slot;
    PixelError err = finalizeTransferState(session_, xferId, nowMs);
    if (err != PX_OK) {
      if (LittleFS.exists(TEMP_PATH)) LittleFS.remove(TEMP_PATH);
      return err;
    }
    char dstPath[24];
    slotFilePath(slot, dstPath, sizeof(dstPath));
    if (LittleFS.exists(dstPath)) LittleFS.remove(dstPath);
    if (!LittleFS.rename(TEMP_PATH, dstPath)) {
      LittleFS.remove(TEMP_PATH);
      return PX_ERR_STORAGE_IO;
    }
    refreshSlotIndex();
    if (activeSlot_ == (int8_t)slot) loadSlotToActiveCache(slot);
    Serial.printf("[PIXEL] Saved slot=%u '%s' (%u B, crc=0x%08lX)\n",
                  (unsigned)slot, headers_[slot].name, (unsigned)headers_[slot].payloadSize,
                  (unsigned long)headers_[slot].payloadCrc);
    return PX_OK;
  }

  void cancelTransfer(const char* reason = "cancelled") {
    if (session_.active) {
      Serial.printf("[PIXEL] Transfer #%lu aborted (%s)\n",
                    (unsigned long)session_.xferId, reason ? reason : "cancelled");
    }
    session_.active = false;
    if (fsReady_ && LittleFS.exists(TEMP_PATH)) LittleFS.remove(TEMP_PATH);
  }

  PixelError deleteSlot(uint8_t slot) {
    if (slot >= PX_MAX_SLOTS) return PX_ERR_BAD_SLOT;
    if (!fsReady_) return PX_ERR_STORAGE_IO;
    char p[24];
    slotFilePath(slot, p, sizeof(p));
    if (LittleFS.exists(p)) LittleFS.remove(p);
    slotValid_[slot] = false;
    headers_[slot]   = PixelSlotHeader{};
    if (activeSlot_ == (int8_t)slot) activeSlot_ = -1;
    return PX_OK;
  }

  // Display a verified stored artwork slot (ONLY when not blocked by gameplay/physical priority!)
  PixelError showSlot(uint8_t slot, bool remoteAllowed) {
    if (!remoteAllowed) return PX_ERR_CONFLICT_409;
    if (slot >= PX_MAX_SLOTS || !slotValid_[slot]) return PX_ERR_BAD_SLOT;
    if (!loadSlotToActiveCache(slot)) return PX_ERR_STORAGE_IO;
    activeSlot_ = (int8_t)slot;
    return PX_OK;
  }

  void dismissDisplay() { activeSlot_ = -1; }
  bool isDisplaying() const { return activeSlot_ >= 0; }
  int8_t activeSlot() const { return activeSlot_; }

  // Zero-heap minimal OLED render inside Pet Mode (caller overlays Battery/Wi-Fi/BLE status on top!)
  bool renderActiveIfShown(Adafruit_SSD1306& oled) const {
    if (activeSlot_ < 0) return false;
    oled.clearDisplay();
    oled.drawBitmap(0, 0, activeFrame_, PX_OLED_WIDTH, PX_OLED_HEIGHT, SSD1306_WHITE);
    return true;
  }

  uint8_t usedSlotCount() const {
    uint8_t c = 0;
    for (uint8_t i = 0; i < PX_MAX_SLOTS; i++) if (slotValid_[i]) c++;
    return c;
  }

  bool isSlotValid(uint8_t s) const { return (s < PX_MAX_SLOTS) && slotValid_[s]; }

  // Zero-heap bounded JSON prepared for Phase 23 GET /api/pixel/status
  int formatStatusJson(char* buf, size_t cap) const {
    size_t pos = 0;
    auto app = [&](const char* fmt, ...) {
      if (pos >= cap) return;
      va_list ap; va_start(ap, fmt);
      int w = vsnprintf(buf + pos, cap - pos, fmt, ap);
      va_end(ap);
      if (w > 0) pos += (size_t)w;
    };
    const DisplayProfileSpec& dp = DISPLAY_PROFILES[0];
    app("{\"fs\":%s,\"prof\":\"%s\",\"w\":%u,\"h\":%u,\"bpp\":%u,\"color\":false,"
        "\"bytes\":%u,\"chunk\":%u,\"max\":%u,\"used\":%u,\"act\":%d,\"xfer\":%s,\"slots\":[",
        fsReady_ ? "true" : "false", dp.code, (unsigned)dp.width, (unsigned)dp.height,
        (unsigned)dp.bpp, (unsigned)dp.frameBytes, (unsigned)PX_CHUNK_BYTES,
        (unsigned)PX_MAX_SLOTS, (unsigned)usedSlotCount(), (int)activeSlot_,
        session_.active ? "true" : "false");
    for (uint8_t i = 0; i < PX_MAX_SLOTS; i++) {
      app("%s{\"s\":%u,\"ok\":%s,\"n\":\"%s\",\"crc\":\"%08lx\"}",
          (i > 0) ? "," : "", (unsigned)i, slotValid_[i] ? "true" : "false",
          slotValid_[i] ? headers_[i].name : "",
          slotValid_[i] ? (unsigned long)headers_[i].payloadCrc : 0UL);
    }
    app("]}");
    return (int)pos;
  }

private:
  static void slotFilePath(uint8_t slot, char* out, size_t cap) {
    snprintf(out, cap, "/px/slot_%u.pxb", (unsigned)slot);
  }

  void refreshSlotIndex() {
    for (uint8_t i = 0; i < PX_MAX_SLOTS; i++) {
      slotValid_[i] = false;
      headers_[i]   = PixelSlotHeader{};
      char p[24];
      slotFilePath(i, p, sizeof(p));
      if (!LittleFS.exists(p)) continue;
      File f = LittleFS.open(p, FILE_READ);
      if (!f) continue;
      if (f.size() == (sizeof(PixelSlotHeader) + PX_FRAME_BYTES)) {
        PixelSlotHeader hdr{};
        if (f.read(reinterpret_cast<uint8_t*>(&hdr), sizeof(PixelSlotHeader)) == sizeof(PixelSlotHeader) &&
            validateSlotHeader(hdr)) {
          headers_[i]   = hdr;
          slotValid_[i] = true;
        }
      }
      f.close();
    }
  }

  bool loadSlotToActiveCache(uint8_t slot) {
    if (!fsReady_ || slot >= PX_MAX_SLOTS || !slotValid_[slot]) return false;
    char p[24];
    slotFilePath(slot, p, sizeof(p));
    File f = LittleFS.open(p, FILE_READ);
    if (!f) return false;
    PixelSlotHeader hdr{};
    bool ok = (f.read(reinterpret_cast<uint8_t*>(&hdr), sizeof(PixelSlotHeader)) == sizeof(PixelSlotHeader)) &&
              validateSlotHeader(hdr) &&
              (f.read(activeFrame_, PX_FRAME_BYTES) == PX_FRAME_BYTES) &&
              (fnv1aFull(activeFrame_, PX_FRAME_BYTES) == hdr.payloadCrc);
    f.close();
    return ok;
  }

  bool                 fsReady_   = false;
  int8_t               activeSlot_= -1;
  uint32_t             xferSeq_   = 0;
  PixelTransferSession session_;
  bool                 slotValid_[PX_MAX_SLOTS] = {};
  PixelSlotHeader      headers_[PX_MAX_SLOTS]   = {};
  uint8_t              activeFrame_[PX_FRAME_BYTES] = {}; // Single 1024 B display cache (zero heap!)
};

} // namespace StudioMod
