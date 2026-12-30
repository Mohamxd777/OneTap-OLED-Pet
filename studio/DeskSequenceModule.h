#pragma once
#include <Arduino.h>
#include <LittleFS.h>
#include <stdarg.h>
#include "DeskSequenceTypes.h"
#include "PixelWorkshopTypes.h"

// ============================================================================
// studio/DeskSequenceModule.h
// DeskBuddy Evolution Phase 22 (Part G) — Desk Command Sequence Engine.
//
// Reuses existing SmartDesk profiles, Cute Scenes, Emotions, Music Studio,
// Pixel Workshop, and `checkWebRemoteAllowed(false)` HTTP 409 Conflict guard.
// Strictly blocks circular execution, conflicting actions, active gameplay
// interruptions, and physical input overrides!
// ============================================================================

namespace StudioMod {

class DeskSequenceModule {
public:
  static constexpr const char* STORE_PATH = "/svc/seq.bin";

  struct Hooks {
    const char* (*checkRemoteAllowed)(bool allowDuringGame) = nullptr;
    bool (*onDeskProfile)(int32_t pid)                      = nullptr;
    void (*onScene)(uint8_t sc)                             = nullptr;
    void (*onEmotion)(uint8_t emo)                          = nullptr;
    void (*onOledDim)(bool dim)                             = nullptr;
    void (*onAutoMood)(bool en)                             = nullptr;
    bool (*onMelodyPreset)(uint8_t idx)                     = nullptr;
    bool (*onPixelShow)(uint8_t slot)                       = nullptr;
  };

  void begin(bool fsReady, const Hooks& h) {
    fsReady_ = fsReady;
    hooks_   = h;
    blob_    = DeskSequenceBlob{};
    blob_.checksum = computeSequenceChecksum(blob_);
    if (fsReady_) {
      if (!LittleFS.exists("/svc")) LittleFS.mkdir("/svc");
      loadStore();
    }
    Serial.printf("[DSEQ] Ready saved=%u/%u\n", (unsigned)usedCount(), (unsigned)SEQ_MAX_SLOTS);
  }

  SeqExecStatus saveSequence(uint8_t slot, const DeskSequence& seq) {
    if (slot >= SEQ_MAX_SLOTS) return SEQ_ERR_INVALID;
    SeqExecStatus st = validateDeskSequence(seq);
    if (st != SEQ_OK) return st;
    DeskSequence clean = seq;
    clean.used = 1;
    sanitizeShortName(clean.name, SEQ_NAME_MAX, seq.name, "Routine");
    blob_.slots[slot] = clean;
    blob_.checksum    = computeSequenceChecksum(blob_);
    saveStore();
    return SEQ_OK;
  }

  bool deleteSequence(uint8_t slot) {
    if (slot >= SEQ_MAX_SLOTS) return false;
    blob_.slots[slot] = DeskSequence{};
    blob_.checksum    = computeSequenceChecksum(blob_);
    return saveStore();
  }

  // Executes validated sequence strictly respecting physical priority & HTTP 409!
  SeqExecStatus executeSlot(uint8_t slot, const char** conflictReasonOut = nullptr) {
    if (conflictReasonOut) *conflictReasonOut = nullptr;
    if (inExecution_) return SEQ_ERR_CIRCULAR;
    if (slot >= SEQ_MAX_SLOTS || !blob_.slots[slot].used) return SEQ_ERR_NOT_FOUND;

    // Enforce existing Device-First physical input priority & active gameplay protection (HTTP 409!)
    if (hooks_.checkRemoteAllowed) {
      const char* blocked = hooks_.checkRemoteAllowed(false);
      if (blocked != nullptr) {
        if (conflictReasonOut) *conflictReasonOut = blocked;
        return SEQ_ERR_CONFLICT_409;
      }
    }

    const DeskSequence& seq = blob_.slots[slot];
    SeqExecStatus vst = validateDeskSequence(seq);
    if (vst != SEQ_OK) return vst;

    inExecution_ = true;
    for (uint8_t i = 0; i < seq.stepCount; i++) {
      const SeqStep& s = seq.steps[i];
      switch (s.kind) {
        case SEQ_ACT_DESK_PROFILE: if (hooks_.onDeskProfile)  hooks_.onDeskProfile((int32_t)s.param); break;
        case SEQ_ACT_SCENE:        if (hooks_.onScene)        hooks_.onScene(s.param); break;
        case SEQ_ACT_EMOTION:      if (hooks_.onEmotion)      hooks_.onEmotion(s.param); break;
        case SEQ_ACT_OLED_DIM:     if (hooks_.onOledDim)      hooks_.onOledDim(s.param != 0); break;
        case SEQ_ACT_AUTO_MOOD:    if (hooks_.onAutoMood)     hooks_.onAutoMood(s.param != 0); break;
        case SEQ_ACT_MELODY_PLAY:  if (hooks_.onMelodyPreset) hooks_.onMelodyPreset(s.param); break;
        case SEQ_ACT_PIXEL_SHOW:   if (hooks_.onPixelShow)    hooks_.onPixelShow(s.param); break;
        default: break;
      }
    }
    inExecution_ = false;
    execCount_++;
    return SEQ_OK;
  }

  // Test hook for re-entrancy/circular execution guard verification
  void setReentrancyGuardForTest(bool active) { inExecution_ = active; }

  uint8_t usedCount() const {
    uint8_t c = 0;
    for (uint8_t i = 0; i < SEQ_MAX_SLOTS; i++) if (blob_.slots[i].used) c++;
    return c;
  }

  int formatStatusJson(char* buf, size_t cap) const {
    size_t pos = 0;
    auto app = [&](const char* fmt, ...) {
      if (pos >= cap) return;
      va_list ap; va_start(ap, fmt);
      int w = vsnprintf(buf + pos, cap - pos, fmt, ap);
      va_end(ap);
      if (w > 0) pos += (size_t)w;
    };
    app("{\"max\":%u,\"maxSteps\":%u,\"used\":%u,\"runs\":%lu,\"slots\":[",
        (unsigned)SEQ_MAX_SLOTS, (unsigned)SEQ_MAX_STEPS,
        (unsigned)usedCount(), (unsigned long)execCount_);
    for (uint8_t i = 0; i < SEQ_MAX_SLOTS; i++) {
      const DeskSequence& s = blob_.slots[i];
      app("%s{\"s\":%u,\"u\":%s,\"n\":\"%s\",\"cnt\":%u}",
          (i > 0) ? "," : "", (unsigned)i, s.used ? "true" : "false",
          s.used ? s.name : "", (unsigned)s.stepCount);
    }
    app("]}");
    return (int)pos;
  }

private:
  void loadStore() {
    if (!LittleFS.exists(STORE_PATH)) return;
    File f = LittleFS.open(STORE_PATH, FILE_READ);
    if (!f) return;
    if (f.size() == sizeof(DeskSequenceBlob)) {
      f.read(reinterpret_cast<uint8_t*>(&blob_), sizeof(DeskSequenceBlob));
      validateAndRecoverSequenceBlob(blob_);
    }
    f.close();
  }

  bool saveStore() {
    if (!fsReady_) return false;
    File f = LittleFS.open(STORE_PATH, FILE_WRITE);
    if (!f) return false;
    size_t w = f.write(reinterpret_cast<const uint8_t*>(&blob_), sizeof(DeskSequenceBlob));
    f.close();
    return (w == sizeof(DeskSequenceBlob));
  }

  bool             fsReady_     = false;
  Hooks            hooks_;
  DeskSequenceBlob blob_;
  bool             inExecution_ = false;
  uint32_t         execCount_   = 0;
};

} // namespace StudioMod
