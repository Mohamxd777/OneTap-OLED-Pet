#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include "HighlightTypes.h"

// ============================================================================
// highlights/HighlightStorage.h
// Isolated, Versioned, Debounced NVS Persistence for Highlight Replay Metadata.
//
// Guarantees:
//   - Dedicated NVS namespace "hl_v1" (NEVER touches "mini_agent", "wifi_cfg",
//     "evo_core", "prog_v1", "leg_v1", "time_v1", "dim_v1", "cnt_v1", "cst_v1").
//   - Debounced writes (5000ms normal / 2000ms urgent) strictly outside render().
//   - Lossless HighlightBlobV0 -> v1 migration & automatic corruption recovery.
// ============================================================================

namespace HighlightMod {

class HighlightStorage {
public:
  static constexpr const char* NVS_NAMESPACE      = "hl_v1";
  static constexpr const char* NVS_KEY            = "hl_blob";
  static constexpr uint32_t    NORMAL_DEBOUNCE_MS = 5000UL;
  static constexpr uint32_t    URGENT_DEBOUNCE_MS = 2000UL;

  bool load(HighlightBlob& out, bool* migratedOut = nullptr) {
    if (migratedOut) *migratedOut = false;
    out = HighlightBlob{};
    out.checksum = computeHighlightChecksum(out);

    Preferences p;
    if (!p.begin(NVS_NAMESPACE, true)) {
      committed_ = out;
      pending_   = out;
      return false;
    }

    size_t len = p.getBytesLength(NVS_KEY);
    bool ok = false;
    if (len == sizeof(HighlightBlob)) {
      HighlightBlob raw{};
      if (p.getBytes(NVS_KEY, &raw, sizeof(HighlightBlob)) == sizeof(HighlightBlob)) {
        if (validateAndRecoverHighlightBlob(raw)) {
          out = raw;
          ok  = true;
        } else {
          Serial.println(F("[HL-NVS] Corrupted v1 blob — recovered safely"));
        }
      }
    } else if (len == sizeof(HighlightBlobV0)) {
      HighlightBlobV0 v0{};
      if (p.getBytes(NVS_KEY, &v0, sizeof(HighlightBlobV0)) == sizeof(HighlightBlobV0)) {
        if (migrateHighlightV0ToV1(v0, out)) {
          ok = true;
          if (migratedOut) *migratedOut = true;
          p.end();
          commitNow(out);
          committed_ = out;
          pending_   = out;
          return true;
        }
      }
    }
    p.end();

    committed_ = out;
    pending_   = out;
    dirty_     = false;
    return ok;
  }

  void markChanged(const HighlightBlob& snap, uint32_t nowMs, bool urgent = false) {
    pending_ = snap;
    pending_.checksum = computeHighlightChecksum(pending_);
    if (memcmp(&pending_, &committed_, sizeof(HighlightBlob)) == 0) {
      dirty_ = false;
      return;
    }
    dirty_ = true;
    uint32_t delayMs = urgent ? URGENT_DEBOUNCE_MS : NORMAL_DEBOUNCE_MS;
    if (nextFlushMs_ == 0 || urgent) {
      nextFlushMs_ = nowMs + delayMs;
    }
  }

  void service(uint32_t nowMs) {
    if (!dirty_) return;
    if ((int32_t)(nowMs - nextFlushMs_) >= 0) {
      flushIfDirty(nowMs);
    }
  }

  bool flushIfDirty(uint32_t nowMs) {
    (void)nowMs;
    if (!dirty_) return false;
    if (memcmp(&pending_, &committed_, sizeof(HighlightBlob)) == 0) {
      dirty_ = false;
      return false;
    }
    bool wrote = commitNow(pending_);
    if (wrote) {
      committed_   = pending_;
      dirty_       = false;
      nextFlushMs_ = 0;
    }
    return wrote;
  }

  bool     isDirty() const    { return dirty_; }
  uint32_t writeCount() const { return writeCount_; }

private:
  bool commitNow(const HighlightBlob& snap) {
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, false)) return false;
    size_t w = p.putBytes(NVS_KEY, &snap, sizeof(HighlightBlob));
    p.end();
    if (w == sizeof(HighlightBlob)) {
      writeCount_++;
      Serial.printf("[HL-NVS] Committed cnt=%u/%u nextId=%lu evict=%lu (writes=%lu)\n",
                    (unsigned)snap.count, (unsigned)HIGHLIGHT_CAPACITY,
                    (unsigned long)snap.nextId, (unsigned long)snap.evictedCount,
                    (unsigned long)writeCount_);
      return true;
    }
    return false;
  }

  HighlightBlob committed_;
  HighlightBlob pending_;
  bool          dirty_       = false;
  uint32_t      nextFlushMs_ = 0;
  uint32_t      writeCount_  = 0;
};

} // namespace HighlightMod
