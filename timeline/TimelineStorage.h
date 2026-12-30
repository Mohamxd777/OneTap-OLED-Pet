#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include "TimelineTypes.h"

// ============================================================================
// timeline/TimelineStorage.h
// Isolated, Versioned, Migration-Safe NVS Persistence for Memory Timeline &
// Digital Postcards.
//
// Guarantees:
//   - Dedicated NVS namespace "time_v1" (NEVER touches "evo_core", "pers_cfg",
//     "prog_v1", "cust_v1", "boss_v1", "world_v1", "arc_v1", "leg_v1",
//     "ghost_v1", "wifi_cfg", "mini_agent", or "diag_v1"!).
//   - Rate-limited debounced writes (5000ms normal, 1500ms urgent) strictly
//     outside 60 FPS render paths.
//   - Lossless V0 -> V1 migration & safe corruption recovery.
// ============================================================================

namespace TimelineMod {

class TimelineStorage {
public:
  static constexpr const char* NVS_NAMESPACE       = "time_v1";
  static constexpr const char* NVS_KEY             = "tl_blob";
  static constexpr uint32_t    NORMAL_DEBOUNCE_MS  = 5000UL;
  static constexpr uint32_t    URGENT_DEBOUNCE_MS  = 1500UL;

  bool load(TimelineBlob& out, bool* migratedOut = nullptr) {
    if (migratedOut) *migratedOut = false;
    out = TimelineBlob{};
    out.checksum = computeTimelineChecksum(out);

    Preferences p;
    if (!p.begin(NVS_NAMESPACE, true)) {
      committed_ = out;
      pending_   = out;
      return false;
    }

    size_t len = p.getBytesLength(NVS_KEY);
    bool ok = false;

    if (len == sizeof(TimelineBlob)) {
      TimelineBlob raw{};
      if (p.getBytes(NVS_KEY, &raw, sizeof(TimelineBlob)) == sizeof(TimelineBlob)) {
        if (validateAndRecoverTimelineBlob(raw)) {
          out = raw;
          ok  = true;
        } else {
          Serial.println(F("[TIMELINE-NVS] Corrupted v1 blob detected — recovered safely"));
        }
      }
    } else if (len == sizeof(TimelineBlobV0)) {
      TimelineBlobV0 oldV0{};
      if (p.getBytes(NVS_KEY, &oldV0, sizeof(TimelineBlobV0)) == sizeof(TimelineBlobV0)) {
        if (migrateTimelineV0ToV1(oldV0, out)) {
          ok = true;
          if (migratedOut) *migratedOut = true;
          Serial.printf("[TIMELINE-NVS] Migrated v0 -> v1 (%u memories, %u postcards)\n",
                        (unsigned)out.count, (unsigned)popcount16TL(out.postcardMask));
        } else {
          Serial.println(F("[TIMELINE-NVS] Corrupted v0 blob — recovered to clean v1"));
        }
      }
    } else if (len > 0) {
      Serial.printf("[TIMELINE-NVS] Unexpected blob size=%u — recovered safely\n", (unsigned)len);
    }

    p.end();
    committed_ = out;
    pending_   = out;
    dirty_     = (migratedOut && *migratedOut);
    if (dirty_) dirtySinceMs_ = millis();
    return ok;
  }

  void markChanged(const TimelineBlob& data, uint32_t nowMs, bool urgent = false) {
    TimelineBlob copy = data;
    copy.magic    = TIMELINE_MAGIC_V1;
    copy.version  = TIMELINE_VERSION;
    copy.checksum = computeTimelineChecksum(copy);
    if (memcmp(&copy, &committed_, sizeof(TimelineBlob)) == 0) {
      dirty_ = false;
      return;
    }
    pending_ = copy;
    if (!dirty_) {
      dirty_        = true;
      dirtySinceMs_ = nowMs;
    }
    if (urgent) urgent_ = true;
  }

  bool service(uint32_t nowMs) {
    if (!dirty_) return false;
    uint32_t waitMs = urgent_ ? URGENT_DEBOUNCE_MS : NORMAL_DEBOUNCE_MS;
    if ((uint32_t)(nowMs - dirtySinceMs_) < waitMs) return false;
    return flushNow(nowMs);
  }

  bool flushIfDirty(uint32_t nowMs) {
    if (!dirty_) return false;
    return flushNow(nowMs);
  }

  bool     isDirty() const    { return dirty_; }
  uint32_t writeCount() const { return writeCount_; }

private:
  bool flushNow(uint32_t nowMs) {
    (void)nowMs;
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, false)) {
      Serial.println(F("[TIMELINE-NVS] Failed to open namespace 'time_v1'"));
      return false;
    }
    pending_.checksum = computeTimelineChecksum(pending_);
    size_t written = p.putBytes(NVS_KEY, &pending_, sizeof(TimelineBlob));
    p.end();
    if (written == sizeof(TimelineBlob)) {
      committed_ = pending_;
      dirty_     = false;
      urgent_    = false;
      writeCount_++;
      return true;
    }
    Serial.println(F("[TIMELINE-NVS] Write failed"));
    return false;
  }

  TimelineBlob committed_;
  TimelineBlob pending_;
  bool         dirty_        = false;
  bool         urgent_       = false;
  uint32_t     dirtySinceMs_ = 0;
  uint32_t     writeCount_   = 0;
};

} // namespace TimelineMod
