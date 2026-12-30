#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

// ============================================================================
// studio/DeskSequenceTypes.h
// DeskBuddy Evolution Phase 22 (Part G) — Local Desk Command Sequences.
//
// Pure C++17 bounded sequence model, strict action whitelist, circular
// execution prevention, conflicting-action detector, and HTTP 409 physical
// priority / active gameplay enforcement!
//
// Never duplicates Desk Profiles; never allows arbitrary unrestricted commands.
// ============================================================================

namespace StudioMod {

static constexpr uint32_t SEQ_MAGIC      = 0x53455131UL; // 'SEQ1'
static constexpr uint8_t  SEQ_VERSION    = 1;
static constexpr uint8_t  SEQ_MAX_SLOTS  = 4;
static constexpr uint8_t  SEQ_MAX_STEPS  = 4;
static constexpr uint8_t  SEQ_NAME_MAX   = 16;

// Strictly whitelisted safe actions (NO call-sequence / NO shell / NO reboot / NO destructive op!)
enum SeqActionKind : uint8_t {
  SEQ_ACT_NONE         = 0,
  SEQ_ACT_DESK_PROFILE = 1, // param: 0..3 (Work, Study, Gaming, Relax)
  SEQ_ACT_SCENE        = 2, // param: 1..28 (existing Cute Scenes)
  SEQ_ACT_EMOTION      = 3, // param: 0..13 (existing Emotions)
  SEQ_ACT_OLED_DIM     = 4, // param: 0=Normal, 1=Dim
  SEQ_ACT_AUTO_MOOD    = 5, // param: 0=OFF, 1=ON
  SEQ_ACT_MELODY_PLAY  = 6, // param: 0..6 (Music Studio built-in preset)
  SEQ_ACT_PIXEL_SHOW   = 7, // param: 0..3 (Pixel Workshop slot)
  SEQ_ACT_COUNT        = 8
};

enum SeqExecStatus : uint8_t {
  SEQ_OK              = 0,
  SEQ_ERR_INVALID     = 1,
  SEQ_ERR_CONFLICTING = 2,
  SEQ_ERR_CIRCULAR    = 3,
  SEQ_ERR_CONFLICT_409= 4, // Physical input priority or active gameplay active!
  SEQ_ERR_NOT_FOUND   = 5,
  SEQ_ERR_STEP_FAILED = 6, // A real device action hook returned failure!
  SEQ_ERR_DUPLICATE   = 7  // Repeated click within cooldown guard
};

struct SeqStep {
  uint8_t kind  = SEQ_ACT_NONE;
  uint8_t param = 0;
};

struct DeskSequence {
  char    name[SEQ_NAME_MAX] = {};
  uint8_t stepCount = 0;
  uint8_t used      = 0;
  SeqStep steps[SEQ_MAX_STEPS] = {};
};

struct DeskSequenceBlob {
  uint32_t     magic   = SEQ_MAGIC;
  uint8_t      version = SEQ_VERSION;
  uint8_t      reserved[3] = {};
  DeskSequence slots[SEQ_MAX_SLOTS] = {};
  uint32_t     checksum = 0;
};

inline const char* seqExecStatusName(SeqExecStatus s) {
  switch (s) {
    case SEQ_OK:              return "completed";
    case SEQ_ERR_INVALID:     return "invalid";
    case SEQ_ERR_CONFLICTING: return "conflicting_actions";
    case SEQ_ERR_CIRCULAR:    return "circular_blocked";
    case SEQ_ERR_CONFLICT_409:return "conflict_409";
    case SEQ_ERR_STEP_FAILED: return "step_failed";
    case SEQ_ERR_DUPLICATE:   return "duplicate_blocked";
    default:                  return "not_found";
  }
}

inline bool isValidSeqStep(const SeqStep& st) {
  switch (st.kind) {
    case SEQ_ACT_DESK_PROFILE: return st.param < 4U;
    case SEQ_ACT_SCENE:        return st.param >= 1U && st.param <= 28U;
    case SEQ_ACT_EMOTION:      return st.param < 14U;
    case SEQ_ACT_OLED_DIM:     return st.param <= 1U;
    case SEQ_ACT_AUTO_MOOD:    return st.param <= 1U;
    case SEQ_ACT_MELODY_PLAY:  return st.param < 7U;
    case SEQ_ACT_PIXEL_SHOW:   return st.param < 4U;
    default:                   return false; // Rejects SEQ_ACT_NONE or any out-of-range/unknown kind!
  }
}

// Validates every step AND rejects conflicting action combinations!
inline SeqExecStatus validateDeskSequence(const DeskSequence& seq) {
  if (seq.stepCount == 0 || seq.stepCount > SEQ_MAX_STEPS) return SEQ_ERR_INVALID;

  bool hasProfile = false, hasDim = false, hasAuto = false, hasVisual = false;
  uint8_t profileVal = 0, dimVal = 0, autoVal = 0, visualKind = 0;

  for (uint8_t i = 0; i < seq.stepCount; i++) {
    const SeqStep& st = seq.steps[i];
    if (!isValidSeqStep(st)) return SEQ_ERR_INVALID;

    if (st.kind == SEQ_ACT_DESK_PROFILE) {
      if (hasProfile && profileVal != st.param) return SEQ_ERR_CONFLICTING;
      hasProfile = true; profileVal = st.param;
    } else if (st.kind == SEQ_ACT_OLED_DIM) {
      if (hasDim && dimVal != st.param) return SEQ_ERR_CONFLICTING;
      hasDim = true; dimVal = st.param;
    } else if (st.kind == SEQ_ACT_AUTO_MOOD) {
      if (hasAuto && autoVal != st.param) return SEQ_ERR_CONFLICTING;
      hasAuto = true; autoVal = st.param;
    } else if (st.kind == SEQ_ACT_SCENE || st.kind == SEQ_ACT_EMOTION || st.kind == SEQ_ACT_PIXEL_SHOW) {
      // Visual display targets are mutually exclusive within one sequence!
      if (hasVisual && visualKind != st.kind) return SEQ_ERR_CONFLICTING;
      hasVisual = true; visualKind = st.kind;
    }
  }
  return SEQ_OK;
}

inline uint32_t computeSequenceChecksum(const DeskSequenceBlob& b) {
  const uint8_t* p = reinterpret_cast<const uint8_t*>(&b);
  uint32_t h = 2166136261UL;
  for (size_t i = 0; i < offsetof(DeskSequenceBlob, checksum); i++) {
    h ^= p[i]; h *= 16777619UL;
  }
  return h;
}

inline bool validateAndRecoverSequenceBlob(DeskSequenceBlob& b) {
  bool ok = (b.magic == SEQ_MAGIC) && (b.version == SEQ_VERSION) &&
            (b.checksum == computeSequenceChecksum(b));
  if (ok) {
    for (uint8_t i = 0; i < SEQ_MAX_SLOTS; i++) {
      if (b.slots[i].used && validateDeskSequence(b.slots[i]) != SEQ_OK) { ok = false; break; }
    }
  }
  if (!ok) {
    b = DeskSequenceBlob{};
    b.checksum = computeSequenceChecksum(b);
    return false;
  }
  return true;
}

} // namespace StudioMod
