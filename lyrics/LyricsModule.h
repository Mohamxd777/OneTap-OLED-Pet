#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "LyricsTypes.h"
#include "LrcParser.h"
#include "BilingualRenderer.h"
#include "LyricTransition.h"
#include "CircularVisualizerDJ.h"
#include "SamplePlaylist.h"

// ============================================================================
// lyrics/LyricsModule.h
// Top-level modular facade for the Circular Audio Visualizer, DJ Bot &
// Bilingual Morphing Lyrics engine.
//
// Design Guarantees:
//   1. Conditional Activation: shouldActivate() is true ONLY when the active
//      track has valid parsed lyrics (cueCount_ > 0). Instrumental tracks keep
//      the robot in standard mode!
//   2. Zero Heap Allocations inside update() and render().
//   3. Decoupled Ingestion: phone/WebCompanion/Serial calls loadTrackLrc() or
//      feedAudioBands() asynchronously; render loop simply reads fixed buffers.
// ============================================================================

namespace Lyrics {

class LyricsModule {
public:
  void begin(const LyricsConfig& cfg = LyricsConfig()) {
    cfg_ = cfg;
    dj_.begin();
    transition_.reset();
    memset(&meta_,  0, sizeof(meta_));
    memset(&audio_, 0, sizeof(audio_));
    cueCount_     = 0;
    activeCueIdx_ = -1;
    sampleIdx_    = 0;
    loadSampleTrack(0); // Start ready with Sample Track 0 (Arabic LRC)
  }

  // --- Configuration Tuning API ---
  LyricsConfig& config() { return cfg_; }
  void setSyncOffsetMs(int32_t offsetMs)       { cfg_.syncOffsetMs = offsetMs; }
  void setTransitionDurationMs(uint16_t durMs) { cfg_.transitionDurationMs = constrain(durMs, 150, 1500); }
  void setTransitionStyle(TransitionStyle st)  { cfg_.transitionStyle = st; }

  void cycleTransitionStyle() {
    cfg_.transitionStyle = (TransitionStyle)(((uint8_t)cfg_.transitionStyle + 1) % 3);
  }

  const char* transitionStyleName() const {
    switch (cfg_.transitionStyle) {
      case TRANS_MORPH:      return "Morph";
      case TRANS_SLIDE_MASK: return "Slide";
      case TRANS_CROSSFADE:  return "Fade";
      default:               return "Morph";
    }
  }

  // --- Track & Lyrics Ingestion (Decoupled from Render Loop!) ---
  // Returns true if the loaded track has lyrics (Conditional Activation!)
  bool loadTrackLrc(const char* title, const char* artist, const char* rawLrc, uint32_t startPositionMs = 0) {
    memset(&meta_, 0, sizeof(meta_));
    if (title && title[0])   { strncpy(meta_.title,  title,  TITLE_MAX - 1); }
    if (artist && artist[0]) { strncpy(meta_.artist, artist, ARTIST_MAX - 1); }
    meta_.isPlaying = true;

    cueCount_ = LrcParser::parse(rawLrc, cues_, MAX_CUES, meta_, cfg_.maxWordsPerChunk);
    if (meta_.title[0] == '\0') strncpy(meta_.title, "Live Track", TITLE_MAX - 1);

    activeCueIdx_ = -1;
    transition_.reset();
    trackOriginMs_ = millis() - startPositionMs;
    playbackPosMs_ = startPositionMs;

    if (cueCount_ > 0) {
      activeCueIdx_ = findCueForTime(startPositionMs);
      transition_.transitionFromBlank(cues_[activeCueIdx_].text, cfg_);
    }

    Serial.printf("[LYRICS] Track='%s' cues=%u active=%s\n",
                  meta_.title, cueCount_, meta_.hasLyrics ? "YES" : "NO (Instrumental)");
    return meta_.hasLyrics;
  }

  // Push a single live line (e.g., from a phone webhook or Serial test)
  void pushLiveLine(const char* title, const char* utf8Line) {
    if (title && title[0]) strncpy(meta_.title, title, TITLE_MAX - 1);
    meta_.hasLyrics = (utf8Line && utf8Line[0] != '\0');
    meta_.isPlaying = true;
    if (!meta_.hasLyrics) { cueCount_ = 0; activeCueIdx_ = -1; return; }

    cueCount_ = 1;
    cues_[0].timeMs = 0;
    strncpy(cues_[0].text, utf8Line, CUE_TEXT_MAX - 1);
    cues_[0].text[CUE_TEXT_MAX - 1] = '\0';
    activeCueIdx_ = 0;
    trackOriginMs_ = millis();
    transition_.transitionTo(cues_[0].text, cfg_);
  }

  // Load one of the 3 built-in sample tracks (0=Arabic, 1=English, 2=Instrumental)
  bool loadSampleTrack(uint8_t idx) {
    sampleIdx_ = idx % SAMPLE_PLAYLIST_COUNT;
    const SampleTrack& st = SAMPLE_PLAYLIST[sampleIdx_];
    return loadTrackLrc(st.title, st.artist, st.lrc, 0);
  }

  bool nextSampleTrack() { return loadSampleTrack(sampleIdx_ + 1); }
  uint8_t currentSampleIndex() const { return sampleIdx_; }

  // Feed live audio FFT/envelope bands from external source (Wi-Fi/Serial/ADC)
  void feedAudioBands(const float bands[AUDIO_BAND_COUNT], float bass, float level) {
    for (uint8_t i = 0; i < AUDIO_BAND_COUNT; i++) audio_.bands[i] = bands[i];
    audio_.bass           = bass;
    audio_.level          = level;
    audio_.lastUpdateMs   = millis();
    audio_.externalActive = true;
  }

  void setPlaying(bool playing) { meta_.isPlaying = playing; }
  void restartTrack() {
    trackOriginMs_ = millis();
    playbackPosMs_ = 0;
    if (cueCount_ > 0) {
      activeCueIdx_ = 0;
      transition_.transitionFromBlank(cues_[0].text, cfg_);
    }
  }

  // Advance manually to next cue (useful for single-touch testing!)
  void nextCue(uint32_t nowMs) {
    if (cueCount_ <= 1) return;
    activeCueIdx_ = (activeCueIdx_ + 1) % cueCount_;
    trackOriginMs_ = nowMs - cues_[activeCueIdx_].timeMs;
    transition_.transitionTo(cues_[activeCueIdx_].text, cfg_);
  }

  // Conditional Activation Check: true ONLY if active track has lyrics!
  bool shouldActivate() const { return meta_.hasLyrics && cueCount_ > 0; }
  const TrackMetadata& metadata() const { return meta_; }
  uint8_t cueCount() const { return cueCount_; }

  // --- Non-blocking 60 FPS Update (Zero Heap Allocations!) ---
  void update(float dtSec, uint32_t nowMs) {
    dj_.update(dtSec, nowMs, audio_, meta_.isPlaying, cfg_);
    transition_.update(dtSec);

    if (!meta_.hasLyrics || cueCount_ <= 1 || !meta_.isPlaying) return;

    int32_t rawElapsed = (int32_t)(nowMs - trackOriginMs_) + cfg_.syncOffsetMs;
    playbackPosMs_ = (rawElapsed > 0) ? (uint32_t)rawElapsed : 0;

    // Loop cleanly at track end
    if (meta_.durationMs > 0 && playbackPosMs_ >= meta_.durationMs) {
      trackOriginMs_ = nowMs;
      playbackPosMs_ = 0;
      activeCueIdx_  = 0;
      transition_.transitionTo(cues_[0].text, cfg_);
      return;
    }

    int8_t wanted = findCueForTime(playbackPosMs_);
    if (wanted != activeCueIdx_ && wanted >= 0 && wanted < (int8_t)cueCount_) {
      activeCueIdx_ = wanted;
      transition_.transitionTo(cues_[activeCueIdx_].text, cfg_);
    }
  }

  // --- 60 FPS OLED Render (Zero Heap Allocations!) ---
  // Note: caller may draw top exit progress bar after render(..., flush=false)
  void render(Adafruit_SSD1306& oled, uint32_t nowMs, bool flush = true) const {
    oled.clearDisplay();

    // Left Stage (x = 0..56): Circular Audio Visualizer + DeskBuddy DJ Bot!
    dj_.render(oled, 28, 35, nowMs);

    // Subtle dotted stage divider
    for (int16_t y = 2; y < 62; y += 3) oled.drawPixel(57, y, SSD1306_WHITE);

    // Right Stage (x = 59..127): Track Title (leaving top-right corner clear for Wi-Fi/BLE icons)
    oled.setTextSize(1);
    oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(60, 1);
    for (uint8_t i = 0; i < 8 && meta_.title[i]; i++) oled.print(meta_.title[i]);
    oled.drawFastHLine(59, 10, 68, SSD1306_WHITE);

    transition_.render(oled, 59, 13, nowMs);

    // Bottom song progress bar + subtle transition badge
    if (meta_.durationMs > 0) {
      float prog = constrain((float)playbackPosMs_ / (float)meta_.durationMs, 0.0f, 1.0f);
      oled.drawRect(60, 58, 66, 4, SSD1306_WHITE);
      oled.fillRect(61, 59, (int16_t)(prog * 64.0f), 2, SSD1306_WHITE);
    }

    if (flush) oled.display();
  }

private:
  int8_t findCueForTime(uint32_t posMs) const {
    if (cueCount_ == 0) return -1;
    int8_t best = 0;
    for (uint8_t i = 1; i < cueCount_; i++) {
      if (cues_[i].timeMs <= posMs) best = i;
      else break;
    }
    return best;
  }

  LyricsConfig         cfg_;
  TrackMetadata        meta_;
  AudioBands           audio_;
  LyricCue             cues_[MAX_CUES];
  uint8_t              cueCount_      = 0;
  int8_t               activeCueIdx_  = -1;
  uint8_t              sampleIdx_     = 0;
  uint32_t             trackOriginMs_ = 0;
  uint32_t             playbackPosMs_ = 0;

  CircularVisualizerDJ dj_;
  LyricTransition      transition_;
};

} // namespace Lyrics
