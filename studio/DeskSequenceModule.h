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
    bool (*onScene)(uint8_t sc)                             = nullptr;
    bool (*onEmotion)(uint8_t emo)                          = nullptr;
    bool (*onOledDim)(bool dim)                             = nullptr;
    bool (*onAutoMood)(bool en)                             = nullptr;
    bool (*onMelodyPreset)(uint8_t idx)                     = nullptr;
    bool (*onPixelShow)(uint8_t slot)                       = nullptr;
  };

  struct ExecReport {
    int8_t        slot        = -1;
    SeqExecStatus status      = SEQ_OK;
    uint8_t       stepsDone   = 0;
    uint8_t       stepsTotal  = 0;
    int8_t        failedStep  = -1;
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

  // Executes validated sequence strictly respecting physical priority, step verification & HTTP 409!
  SeqExecStatus executeSlot(uint8_t slot, const char** conflictReasonOut = nullptr,
                            ExecReport* reportOut = nullptr) {
    ExecReport rep{};
    rep.slot = (int8_t)slot;
    auto finish = [&](SeqExecStatus st) -> SeqExecStatus {
      rep.status  = st;
      lastReport_ = rep;
      if (reportOut) *reportOut = rep;
      return st;
    };

    if (conflictReasonOut) *conflictReasonOut = nullptr;
    if (inExecution_) return finish(SEQ_ERR_CIRCULAR);
    if (slot >= SEQ_MAX_SLOTS || !blob_.slots[slot].used) return finish(SEQ_ERR_NOT_FOUND);

    // Prevent rapid accidental duplicate execution (500ms guard on same slot)
    uint32_t now = millis();
    if (lastExecMs_ != 0 && lastExecSlot_ == (int8_t)slot && (uint32_t)(now - lastExecMs_) < 500UL) {
      return finish(SEQ_ERR_DUPLICATE);
    }

    // Enforce existing Device-First physical input priority & active gameplay protection (HTTP 409!)
    if (hooks_.checkRemoteAllowed) {
      const char* blocked = hooks_.checkRemoteAllowed(false);
      if (blocked != nullptr) {
        if (conflictReasonOut) *conflictReasonOut = blocked;
        return finish(SEQ_ERR_CONFLICT_409);
      }
    }

    const DeskSequence& seq = blob_.slots[slot];
    rep.stepsTotal = seq.stepCount;
    SeqExecStatus vst = validateDeskSequence(seq);
    if (vst != SEQ_OK) return finish(vst);

    inExecution_  = true;
    lastExecMs_   = now;
    lastExecSlot_ = (int8_t)slot;

    for (uint8_t i = 0; i < seq.stepCount; i++) {
      const SeqStep& s = seq.steps[i];
      bool stepOk = false;
      switch (s.kind) {
        case SEQ_ACT_DESK_PROFILE: stepOk = hooks_.onDeskProfile  ? hooks_.onDeskProfile((int32_t)s.param) : false; break;
        case SEQ_ACT_SCENE:        stepOk = hooks_.onScene        ? hooks_.onScene(s.param) : false; break;
        case SEQ_ACT_EMOTION:      stepOk = hooks_.onEmotion      ? hooks_.onEmotion(s.param) : false; break;
        case SEQ_ACT_OLED_DIM:     stepOk = hooks_.onOledDim      ? hooks_.onOledDim(s.param != 0) : false; break;
        case SEQ_ACT_AUTO_MOOD:    stepOk = hooks_.onAutoMood     ? hooks_.onAutoMood(s.param != 0) : false; break;
        case SEQ_ACT_MELODY_PLAY:  stepOk = hooks_.onMelodyPreset ? hooks_.onMelodyPreset(s.param) : false; break;
        case SEQ_ACT_PIXEL_SHOW:   stepOk = hooks_.onPixelShow    ? hooks_.onPixelShow(s.param) : false; break;
        default:                   stepOk = false; break;
      }
      if (!stepOk) {
        rep.failedStep = (int8_t)i;
        inExecution_   = false;
        Serial.printf("[DSEQ] Slot %u '%s' FAILED at step %u (kind=%u param=%u)\n",
                      (unsigned)slot, seq.name, (unsigned)i, (unsigned)s.kind, (unsigned)s.param);
        return finish(SEQ_ERR_STEP_FAILED);
      }
      rep.stepsDone++;
    }
    inExecution_ = false;
    execCount_++;
    Serial.printf("[DSEQ] Slot %u '%s' COMPLETED (%u/%u steps)\n",
                  (unsigned)slot, seq.name, (unsigned)rep.stepsDone, (unsigned)rep.stepsTotal);
    return finish(SEQ_OK);
  }

  const ExecReport& lastReport() const { return lastReport_; }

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
    app("{\"max\":%u,\"maxSteps\":%u,\"used\":%u,\"runs\":%lu,\"lastSlot\":%d,\"lastSt\":\"%s\",\"stepsDone\":%u,\"stepsTot\":%u,\"failStep\":%d,\"slots\":[",
        (unsigned)SEQ_MAX_SLOTS, (unsigned)SEQ_MAX_STEPS,
        (unsigned)usedCount(), (unsigned long)execCount_,
        (int)lastReport_.slot, seqExecStatusName(lastReport_.status),
        (unsigned)lastReport_.stepsDone, (unsigned)lastReport_.stepsTotal,
        (int)lastReport_.failedStep);
    for (uint8_t i = 0; i < SEQ_MAX_SLOTS; i++) {
      const DeskSequence& s = blob_.slots[i];
      app("%s{\"s\":%u,\"u\":%s,\"n\":\"%s\",\"cnt\":%u,\"steps\":[",
          (i > 0) ? "," : "", (unsigned)i, s.used ? "true" : "false",
          s.used ? s.name : "", (unsigned)s.stepCount);
      for (uint8_t j = 0; s.used && j < s.stepCount && j < SEQ_MAX_STEPS; j++) {
        app("%s{\"k\":%u,\"p\":%u}", (j > 0) ? "," : "", (unsigned)s.steps[j].kind, (unsigned)s.steps[j].param);
      }
      app("]}");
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
  bool             inExecution_  = false;
  uint32_t         execCount_    = 0;
  uint32_t         lastExecMs_   = 0;
  int8_t           lastExecSlot_ = -1;
  ExecReport       lastReport_{};
};

} // namespace StudioMod
