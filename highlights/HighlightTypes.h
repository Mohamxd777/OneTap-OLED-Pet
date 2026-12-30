#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

// ============================================================================
// highlights/HighlightTypes.h
// DeskBuddy Evolution Phase 20 — Lightweight Event-Based Highlight Replay.
//
// Pure C++17 portable metadata model, bounded priority-evicting snapshot store,
// duplicate prevention, strict input validation, FNV-1a checksum recovery, and
// lossless HighlightBlobV0 -> HighlightBlob v1 migration.
//
// Architecture Rules:
//   - NOT video or frame recording — compact 28-byte event metadata snapshots.
//   - Zero OLED rendering, zero OLED menus, zero replay playback on ESP32-C3.
//   - References existing Phase 15 Memory Timeline records (`timelineSeq`) and
//     existing visual/asset IDs so Phase 23 WebUI renders replays in browser.
// ============================================================================

namespace HighlightMod {

static constexpr uint32_t HIGHLIGHT_MAGIC_V0   = 0x484C5230UL; // 'HLR0'
static constexpr uint32_t HIGHLIGHT_MAGIC_V1   = 0x484C5231UL; // 'HLR1'
static constexpr uint8_t  HIGHLIGHT_VERSION    = 1;
static constexpr uint8_t  HIGHLIGHT_CAPACITY   = 16;           // Bounded fixed-size ring/priority store
static constexpr uint32_t DEDUP_WINDOW_SEC     = 30UL;         // Anti-spam cooldown for repeatable events
static constexpr uint8_t  MAX_CHAR_FORM_COUNT  = 6;            // Matches CustomMod::FORM_COUNT
static constexpr uint8_t  MAX_VISUAL_ID_COUNT  = 12;           // Matches TimelineMod::MVIS_COUNT

// Snapshot flags
static constexpr uint8_t  HL_FLAG_PINNED       = 0x01U;        // Landmark highlight protected from routine eviction
static constexpr uint8_t  HL_FLAG_HAS_TIMELINE = 0x02U;        // Linked to Phase 15 Memory Timeline record
static constexpr uint8_t  HL_FLAG_RARE         = 0x04U;        // Epic / Legendary highlight marker

enum HighlightType : uint8_t {
  HL_TYPE_BOSS_WIN      = 0, // Boss victory
  HL_TYPE_TOURNAMENT    = 1, // Important tournament / cup / boss rush result
  HL_TYPE_EVOLUTION     = 2, // Major Evolution / Ascension / Path milestone
  HL_TYPE_DIMENSION     = 3, // Secret Dimension discovery / completion
  HL_TYPE_ACHIEVEMENT   = 4, // Rare Achievement (Gold / Platinum tier)
  HL_TYPE_CONTRACT      = 5, // Important Arcade Challenge Contract completion
  HL_TYPE_CONSTELLATION = 6, // Important Constellation milestone (First Star / Polaris)
  HL_TYPE_LEGACY        = 7, // Important Living Legacy milestone (Bond / Resonance / Story)
  HL_TYPE_COUNT         = 8
};

enum HighlightResult : uint8_t {
  HL_RES_VICTORY   = 0,
  HL_RES_CLEAR     = 1,
  HL_RES_UNLOCKED  = 2,
  HL_RES_RECORD    = 3,
  HL_RES_MASTERY   = 4,
  HL_RES_MILESTONE = 5,
  HL_RES_COUNT     = 6
};

enum ReplayAvailability : uint8_t {
  HL_REPLAY_UNAVAILABLE = 0,
  HL_REPLAY_META_ONLY   = 1,
  HL_REPLAY_READY       = 2
};

// Compact 28-byte POD metadata snapshot (16 slots = 448 B total; zero frame buffers!)
struct HighlightSnapshot {
  uint32_t id;          // Unique monotonic highlight ID (1..N)
  uint32_t timelineSeq; // Linked Phase 15 Memory Timeline sequence (0 if standalone)
  uint32_t dayKey;      // YYYYMMDD when NTP clock is valid (0 if offline)
  uint32_t uptimeSec;   // Monotonic uptime seconds at capture
  uint16_t score;       // Score / level / combo / points (0 if N/A)
  uint16_t sourceParam; // Compact event-specific parameter (bossId/cupId/evoKind/dimId/achId/etc.)
  uint16_t dedupKey;    // Deterministic signature for duplicate prevention
  uint8_t  type;        // HighlightType (0..7)
  uint8_t  result;      // HighlightResult (0..5)
  uint8_t  charForm;    // Active Alternate Form ID (0..5)
  uint8_t  visualId;    // Existing visual/asset ID (0..11)
  uint8_t  replayAvail; // ReplayAvailability (0..2)
  uint8_t  flags;       // HL_FLAG_* bitmask
};

// Capture request passed from existing real module callbacks
struct HighlightInput {
  uint8_t  type          = HL_TYPE_COUNT; // Must be set explicitly (0..7)
  uint8_t  result        = HL_RES_MILESTONE;
  uint8_t  charForm      = 0;
  uint8_t  visualId      = 0;
  uint16_t score         = 0;
  uint16_t sourceParam   = 0;
  uint32_t timelineSeq   = 0;
  uint8_t  replayAvail   = HL_REPLAY_READY;
  uint8_t  flags         = 0;
  uint8_t  onceBit       = 0xFF; // Optional 0..31 exact-once landmark bit (0xFF = repeatable w/ cooldown)
};

// Legacy V0 persisted layout for lossless migration verification
struct HighlightBlobV0 {
  uint32_t          magic;
  uint8_t           version;
  uint8_t           count;
  uint16_t          reserved;
  uint32_t          nextId;
  uint32_t          onceMask;
  HighlightSnapshot items[8];
  uint32_t          checksum;
};

// Versioned V1 persisted blob stored atomically in isolated NVS namespace "hl_v1"
struct HighlightBlob {
  uint32_t          magic        = HIGHLIGHT_MAGIC_V1;
  uint8_t           version      = HIGHLIGHT_VERSION;
  uint8_t           count        = 0;
  uint16_t          reserved     = 0;
  uint32_t          nextId       = 0;
  uint32_t          evictedCount = 0;
  uint32_t          onceMask     = 0; // Exact-once landmark guard (bits 0..31, survives eviction!)
  HighlightSnapshot items[HIGHLIGHT_CAPACITY] = {};
  uint32_t          checksum     = 0;
};

struct HighlightSummary {
  uint8_t  count         = 0;
  uint8_t  pinnedCount   = 0;
  uint8_t  readyCount    = 0;
  uint32_t nextId        = 0;
  uint32_t evictedCount  = 0;
  uint32_t onceMask      = 0;
  bool     dirty         = false;
  uint32_t nvsWriteCount = 0;
};

// ============================================================================
// Labels, Asset Keys & Validation Helpers
// ============================================================================

inline const char* typeName(uint8_t t) {
  static const char* const NAMES[HL_TYPE_COUNT] = {
    "Boss", "Tournament", "Evolution", "Dimension",
    "Achievement", "Contract", "Constellation", "Legacy"
  };
  return (t < HL_TYPE_COUNT) ? NAMES[t] : "Unknown";
}

inline const char* resultName(uint8_t r) {
  static const char* const NAMES[HL_RES_COUNT] = {
    "Victory", "Clear", "Unlocked", "Record", "Mastery", "Milestone"
  };
  return (r < HL_RES_COUNT) ? NAMES[r] : "Milestone";
}

inline const char* replayAvailName(uint8_t a) {
  switch (a) {
    case HL_REPLAY_READY:       return "ready";
    case HL_REPLAY_META_ONLY:   return "meta_only";
    default:                    return "unavailable";
  }
}

// Maps visualId (0..11) to existing WebUI/Timeline visual asset identifiers (zero new sprites!)
inline const char* visualAssetKey(uint8_t visId) {
  static const char* const KEYS[MAX_VISUAL_ID_COUNT] = {
    "spark", "crown", "sword", "globe", "heart", "trophy",
    "star", "snow", "portal", "ghost", "flame", "book"
  };
  return (visId < MAX_VISUAL_ID_COUNT) ? KEYS[visId] : "spark";
}

inline uint16_t makeDedupKey(uint8_t type, uint8_t result, uint16_t sourceParam) {
  return (uint16_t)(((uint16_t)(type & 0x0FU) << 12) |
                    ((uint16_t)(result & 0x07U) << 9) |
                    (sourceParam & 0x01FFU));
}

inline uint32_t fnv1aHlBytes(const uint8_t* bytes, size_t len) {
  uint32_t h = 2166136261UL;
  for (size_t i = 0; i < len; i++) {
    h ^= bytes[i];
    h *= 16777619UL;
  }
  return h;
}

inline uint32_t computeHighlightChecksum(const HighlightBlob& b) {
  return fnv1aHlBytes(reinterpret_cast<const uint8_t*>(&b), offsetof(HighlightBlob, checksum));
}

inline uint32_t computeHighlightV0Checksum(const HighlightBlobV0& b) {
  return fnv1aHlBytes(reinterpret_cast<const uint8_t*>(&b), offsetof(HighlightBlobV0, checksum));
}

inline bool isValidHighlightInput(const HighlightInput& in) {
  if (in.type >= HL_TYPE_COUNT) return false;
  if (in.result >= HL_RES_COUNT) return false;
  if (in.charForm >= MAX_CHAR_FORM_COUNT) return false;
  if (in.visualId >= MAX_VISUAL_ID_COUNT) return false;
  if (in.replayAvail > HL_REPLAY_READY) return false;
  if (in.onceBit != 0xFF && in.onceBit >= 32U) return false;
  // Type-specific source bounds validation
  if (in.type == HL_TYPE_BOSS_WIN && in.sourceParam > 4U) return false;
  if (in.type == HL_TYPE_DIMENSION && in.sourceParam >= 4U) return false;
  if (in.type == HL_TYPE_ACHIEVEMENT && in.sourceParam >= 14U) return false;
  return true;
}

inline bool isValidSnapshot(const HighlightSnapshot& s) {
  return (s.id > 0) &&
         (s.type < HL_TYPE_COUNT) &&
         (s.result < HL_RES_COUNT) &&
         (s.charForm < MAX_CHAR_FORM_COUNT) &&
         (s.visualId < MAX_VISUAL_ID_COUNT) &&
         (s.replayAvail <= HL_REPLAY_READY);
}

// ============================================================================
// Bounded Capture, Duplicate Prevention & Priority-Preserving Retention
// ============================================================================

inline bool captureHighlightInBlob(HighlightBlob& b, const HighlightInput& in,
                                   uint32_t nowSec, uint32_t dayKey,
                                   uint32_t* outId = nullptr) {
  if (outId) *outId = 0;
  if (!isValidHighlightInput(in)) return false;

  // 1. Exact-once landmark guard (never duplicates even after eviction!)
  if (in.onceBit < 32U) {
    uint32_t mask = (1UL << in.onceBit);
    if ((b.onceMask & mask) != 0) return false;
  }

  // 2. Duplicate prevention for active records (timelineSeq match OR rapid identical signature)
  uint16_t dkey = makeDedupKey(in.type, in.result, in.sourceParam);
  for (uint8_t i = 0; i < b.count && i < HIGHLIGHT_CAPACITY; i++) {
    const HighlightSnapshot& ex = b.items[i];
    if (in.timelineSeq > 0 && ex.timelineSeq == in.timelineSeq && ex.type == in.type) {
      return false; // Already captured highlight for this exact Timeline record!
    }
    if (ex.dedupKey == dkey && ex.score == in.score) {
      uint32_t dt = (nowSec >= ex.uptimeSec) ? (nowSec - ex.uptimeSec) : 0UL;
      if (dt < DEDUP_WINDOW_SEC) return false; // Anti-spam duplicate burst guard!
    }
  }

  // 3. Bounded capacity eviction (evict oldest non-pinned first; protect landmark highlights!)
  if (b.count >= HIGHLIGHT_CAPACITY) {
    int8_t victim = -1;
    uint32_t oldestId = 0xFFFFFFFFUL;
    for (uint8_t i = 0; i < HIGHLIGHT_CAPACITY; i++) {
      if ((b.items[i].flags & HL_FLAG_PINNED) != 0) continue;
      if (b.items[i].id < oldestId) {
        oldestId = b.items[i].id;
        victim = (int8_t)i;
      }
    }
    if (victim < 0) {
      // Every slot is pinned: only an incoming pinned landmark may replace the oldest pinned slot
      if ((in.flags & HL_FLAG_PINNED) == 0) return false;
      for (uint8_t i = 0; i < HIGHLIGHT_CAPACITY; i++) {
        if (b.items[i].id < oldestId) {
          oldestId = b.items[i].id;
          victim = (int8_t)i;
        }
      }
    }
    if (victim < 0) return false;
    for (uint8_t i = (uint8_t)victim; i + 1U < HIGHLIGHT_CAPACITY; i++) {
      b.items[i] = b.items[i + 1U];
    }
    b.count = HIGHLIGHT_CAPACITY - 1U;
    b.evictedCount++;
  }

  HighlightSnapshot s{};
  s.id          = ++b.nextId;
  s.timelineSeq = in.timelineSeq;
  s.dayKey      = dayKey;
  s.uptimeSec   = nowSec;
  s.score       = in.score;
  s.sourceParam = in.sourceParam;
  s.dedupKey    = dkey;
  s.type        = in.type;
  s.result      = in.result;
  s.charForm    = in.charForm;
  s.visualId    = in.visualId;
  s.replayAvail = in.replayAvail;
  s.flags       = (uint8_t)(in.flags | ((in.timelineSeq > 0) ? HL_FLAG_HAS_TIMELINE : 0U));

  b.items[b.count++] = s;
  if (in.onceBit < 32U) b.onceMask |= (1UL << in.onceBit);
  b.checksum = computeHighlightChecksum(b);
  if (outId) *outId = s.id;
  return true;
}

inline uint8_t queryHighlightIndices(const HighlightBlob& b, int8_t typeFilter,
                                     uint8_t* outIdx, uint8_t maxOut) {
  uint8_t n = 0;
  for (int i = (int)b.count - 1; i >= 0 && n < maxOut; i--) {
    if (typeFilter >= 0 && (int8_t)b.items[i].type != typeFilter) continue;
    outIdx[n++] = (uint8_t)i;
  }
  return n;
}

inline const HighlightSnapshot* findHighlightById(const HighlightBlob& b, uint32_t id) {
  if (id == 0) return nullptr;
  for (uint8_t i = 0; i < b.count && i < HIGHLIGHT_CAPACITY; i++) {
    if (b.items[i].id == id) return &b.items[i];
  }
  return nullptr;
}

inline uint8_t countPinnedHighlights(const HighlightBlob& b) {
  uint8_t c = 0;
  for (uint8_t i = 0; i < b.count && i < HIGHLIGHT_CAPACITY; i++) {
    if ((b.items[i].flags & HL_FLAG_PINNED) != 0) c++;
  }
  return c;
}

inline uint8_t countReadyHighlights(const HighlightBlob& b) {
  uint8_t c = 0;
  for (uint8_t i = 0; i < b.count && i < HIGHLIGHT_CAPACITY; i++) {
    if (b.items[i].replayAvail == HL_REPLAY_READY) c++;
  }
  return c;
}

// ============================================================================
// Integrity Validation, Corruption Recovery & Lossless V0 -> V1 Migration
// ============================================================================

inline bool validateAndRecoverHighlightBlob(HighlightBlob& b) {
  bool ok = (b.magic == HIGHLIGHT_MAGIC_V1) &&
            (b.version == HIGHLIGHT_VERSION) &&
            (b.count <= HIGHLIGHT_CAPACITY) &&
            (b.checksum == computeHighlightChecksum(b));
  if (ok) {
    for (uint8_t i = 0; i < b.count; i++) {
      if (!isValidSnapshot(b.items[i]) || b.items[i].id > b.nextId) {
        ok = false;
        break;
      }
    }
  }
  if (!ok) {
    b = HighlightBlob{};
    b.checksum = computeHighlightChecksum(b);
    return false;
  }
  return true;
}

inline bool migrateHighlightV0ToV1(const HighlightBlobV0& v0, HighlightBlob& out) {
  if (v0.magic != HIGHLIGHT_MAGIC_V0 || v0.version != 0 || v0.count > 8) return false;
  if (v0.checksum != computeHighlightV0Checksum(v0)) return false;

  out = HighlightBlob{};
  out.magic    = HIGHLIGHT_MAGIC_V1;
  out.version  = HIGHLIGHT_VERSION;
  out.nextId   = v0.nextId;
  out.onceMask = v0.onceMask;
  for (uint8_t i = 0; i < v0.count; i++) {
    if (!isValidSnapshot(v0.items[i])) return false;
    out.items[out.count++] = v0.items[i];
  }
  out.checksum = computeHighlightChecksum(out);
  return true;
}

} // namespace HighlightMod
