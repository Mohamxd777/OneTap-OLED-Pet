#pragma once
#include <Arduino.h>
#include <LittleFS.h>
#include <stdarg.h>
#include "MusicStudioTypes.h"
#include "PixelWorkshopTypes.h"
#include "../config.h"

// ============================================================================
// studio/MusicStudioModule.h
// DeskBuddy Evolution Phase 22 (Part B) — Non-Blocking Buzzer Melody Backend.
//
// Uses existing GPIO3 passive buzzer cleanly without duplicating Lyrics DJ
// or SoundEngine SFX. Automatically stops/yields whenever gameplay is active,
// SoundEngine is playing an alert/SFX, or device is muted!
// ============================================================================

namespace StudioMod {

class MusicStudioModule {
public:
  static constexpr const char* STORE_PATH = "/svc/melody.bin";

  void begin(bool fsReady) {
    fsReady_ = fsReady;
    store_   = MelodyStoreBlob{};
    store_.checksum = computeMelodyStoreChecksum(store_);
    if (fsReady_) {
      if (!LittleFS.exists("/svc")) LittleFS.mkdir("/svc");
      loadStore();
    }
    Serial.printf("[MSTUDIO] Ready presets=%u custom=%u/%u\n",
                  (unsigned)MELODY_PRESET_TOTAL, (unsigned)customCount(),
                  (unsigned)MELODY_CUSTOM_SLOTS);
  }

  // Non-blocking playback tick (yields immediately to gameplay or SoundEngine alerts!)
  void service(uint32_t nowMs, bool gameplayActive, bool sfxBusy, bool muted) {
    if (!playing_) return;
    if (gameplayActive || sfxBusy || muted) {
      stop(false);
      return;
    }
    if ((uint32_t)(nowMs - phaseStartMs_) < phaseDurMs_) return;

    if (!inRest_ && activeNotes_[idx_].rest16 > 0) {
      inRest_       = true;
      phaseStartMs_ = nowMs;
      phaseDurMs_   = noteStepDurationMs(activeNotes_[idx_].rest16, activeTempo_);
      noTone(PIN_BUZZER);
      digitalWrite(PIN_BUZZER, LOW);
      return;
    }

    idx_++;
    if (idx_ >= activeCount_) {
      stop(true);
    } else {
      startNote(idx_, nowMs);
    }
  }

  bool playPreset(uint8_t idx, bool gameplayActive, bool sfxBusy, bool muted, uint32_t nowMs) {
    if (idx >= MELODY_PRESET_TOTAL || gameplayActive || sfxBusy || muted) return false;
    const BuiltinMelodyDef& d = BUILTIN_MELODIES[idx];
    return startSequence(d.notes, d.noteCount, d.tempoBpm, nowMs);
  }

  bool playCustom(uint8_t slot, bool gameplayActive, bool sfxBusy, bool muted, uint32_t nowMs) {
    if (slot >= MELODY_CUSTOM_SLOTS || !store_.custom[slot].used ||
        gameplayActive || sfxBusy || muted) return false;
    return startSequence(store_.custom[slot].notes, store_.custom[slot].noteCount,
                         store_.custom[slot].tempoBpm, nowMs);
  }

  void stop(bool releasePin = true) {
    playing_     = false;
    activeNotes_ = nullptr;
    activeCount_ = 0;
    idx_         = 0;
    if (releasePin) {
      noTone(PIN_BUZZER);
      digitalWrite(PIN_BUZZER, LOW);
    }
  }

  bool saveCustom(uint8_t slot, const MelodyTrack& tr) {
    if (slot >= MELODY_CUSTOM_SLOTS || !validateMelodyTrack(tr)) return false;
    MelodyTrack clean = tr;
    clean.used = 1;
    sanitizeShortName(clean.name, sizeof(clean.name), tr.name, "Custom");
    store_.custom[slot] = clean;
    store_.checksum = computeMelodyStoreChecksum(store_);
    return saveStore();
  }

  bool deleteCustom(uint8_t slot) {
    if (slot >= MELODY_CUSTOM_SLOTS) return false;
    store_.custom[slot] = MelodyTrack{};
    store_.checksum = computeMelodyStoreChecksum(store_);
    return saveStore();
  }

  bool isPlaying() const { return playing_; }
  uint8_t customCount() const {
    uint8_t c = 0;
    for (uint8_t i = 0; i < MELODY_CUSTOM_SLOTS; i++) if (store_.custom[i].used) c++;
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
    app("{\"playing\":%s,\"maxNotes\":%u,\"maxMs\":%u,\"presets\":%u,\"custom\":[",
        playing_ ? "true" : "false", (unsigned)MELODY_MAX_NOTES,
        (unsigned)MELODY_MAX_TOTAL_MS, (unsigned)MELODY_PRESET_TOTAL);
    for (uint8_t i = 0; i < MELODY_CUSTOM_SLOTS; i++) {
      const MelodyTrack& t = store_.custom[i];
      app("%s{\"s\":%u,\"u\":%s,\"n\":\"%s\",\"bpm\":%u,\"cnt\":%u}",
          (i > 0) ? "," : "", (unsigned)i, t.used ? "true" : "false",
          t.used ? t.name : "", (unsigned)t.tempoBpm, (unsigned)t.noteCount);
    }
    app("]}");
    return (int)pos;
  }

private:
  bool startSequence(const MelodyNote* notes, uint8_t count, uint16_t tempo, uint32_t nowMs) {
    if (!notes || count == 0 || count > MELODY_MAX_NOTES) return false;
    activeNotes_ = notes;
    activeCount_ = count;
    activeTempo_ = tempo;
    idx_         = 0;
    playing_     = true;
    startNote(0, nowMs);
    return true;
  }

  void startNote(uint8_t i, uint32_t nowMs) {
    inRest_       = false;
    phaseStartMs_ = nowMs;
    phaseDurMs_   = noteStepDurationMs(activeNotes_[i].beats16, activeTempo_);
    uint16_t f    = activeNotes_[i].freqHz;
    if (f == 0) {
      noTone(PIN_BUZZER);
      digitalWrite(PIN_BUZZER, LOW);
    } else {
      tone(PIN_BUZZER, f);
    }
  }

  bool loadStore() {
    if (!LittleFS.exists(STORE_PATH)) return false;
    File f = LittleFS.open(STORE_PATH, FILE_READ);
    if (!f) return false;
    bool ok = (f.size() == sizeof(MelodyStoreBlob)) &&
              (f.read(reinterpret_cast<uint8_t*>(&store_), sizeof(MelodyStoreBlob)) == sizeof(MelodyStoreBlob)) &&
              validateAndRecoverMelodyStore(store_);
    f.close();
    return ok;
  }

  bool saveStore() {
    if (!fsReady_) return false;
    File f = LittleFS.open(STORE_PATH, FILE_WRITE);
    if (!f) return false;
    size_t w = f.write(reinterpret_cast<const uint8_t*>(&store_), sizeof(MelodyStoreBlob));
    f.close();
    return (w == sizeof(MelodyStoreBlob));
  }

  bool              fsReady_     = false;
  MelodyStoreBlob   store_;
  bool              playing_     = false;
  bool              inRest_      = false;
  const MelodyNote* activeNotes_ = nullptr;
  uint8_t           activeCount_ = 0;
  uint16_t          activeTempo_ = 120;
  uint8_t           idx_         = 0;
  uint32_t          phaseStartMs_= 0;
  uint32_t          phaseDurMs_  = 0;
};

} // namespace StudioMod
