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
// lyrics/LyricsModule.h (v1.0 Phase 1 — Strict 0..7 Bounds & Safe Fallback)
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
    cueCount_          = 0;
    activeCueIdx_      = -1;
    sampleIdx_         = DEFAULT_PLAYLIST_IDX;
    emergencyFallback_ = false;
    loadSampleTrack(DEFAULT_PLAYLIST_IDX);
  }

  LyricsConfig& config() { return cfg_; }
  void setSyncOffsetMs(int32_t offsetMs)       { cfg_.syncOffsetMs = offsetMs; }
  void setTransitionDurationMs(uint16_t durMs) { cfg_.transitionDurationMs = constrain(durMs, 150, 1500); }
  void setTransitionStyle(TransitionStyle st)  { cfg_.transitionStyle = st; }
  void setTempoBpm(uint16_t bpm)               { cfg_.tempoBpm = constrain(bpm, 70, 190); }
  uint16_t tempoBpm() const                    { return cfg_.tempoBpm; }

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

  bool loadTrackLrc(const char* title, const char* artist, const char* rawLrc, uint32_t startPositionMs = 0) {
    memset(&meta_, 0, sizeof(meta_));
    if (title && title[0])   { strncpy(meta_.title,  title,  TITLE_MAX - 1); }
    if (artist && artist[0]) { strncpy(meta_.artist, artist, ARTIST_MAX - 1); }
    meta_.isPlaying = true;

    activeCueIdx_ = -1;
    transition_.reset();
    trackOriginMs_ = millis() - startPositionMs;
    playbackPosMs_ = startPositionMs;

    if (rawLrc == nullptr || rawLrc[0] == '\0') {
      cueCount_          = 0;
      meta_.hasLyrics    = false;
      emergencyFallback_ = true;
      Serial.printf("[LYRICS] Emergency fallback (null/empty cue load) — playlistIdx=%u preserved\n",
                    (unsigned)sampleIdx_);
      return false;
    }

    uint8_t safeMaxCues = MAX_CUES;
    if (ESP.getFreeHeap() < 45000UL || ESP.getMaxAllocHeap() < 28000UL) {
      safeMaxCues = min<uint8_t>(MAX_CUES, 12);
    }

    cueCount_ = LrcParser::parse(rawLrc, cues_, safeMaxCues, meta_, cfg_.maxWordsPerChunk);
    if (meta_.title[0] == '\0') strncpy(meta_.title, "Live Track", TITLE_MAX - 1);

    if (cueCount_ == 0) {
      meta_.hasLyrics    = false;
      emergencyFallback_ = true;
      Serial.printf("[LYRICS] Emergency fallback (0 parsed cues) — playlistIdx=%u preserved\n",
                    (unsigned)sampleIdx_);
      return false;
    }

    emergencyFallback_ = false;
    activeCueIdx_      = findCueForTime(startPositionMs);
    transition_.transitionFromBlank(cues_[activeCueIdx_].text, cfg_);

    Serial.printf("[LYRICS] Track='%s' cues=%u active=YES (idx=%u/%u)\n",
                  meta_.title, (unsigned)cueCount_, (unsigned)sampleIdx_, (unsigned)SAMPLE_PLAYLIST_COUNT);
    return true;
  }

  bool pushLiveLine(const char* title, const char* utf8Line) {
    if (utf8Line == nullptr || utf8Line[0] == '\0') {
      cueCount_          = 0;
      meta_.hasLyrics    = false;
      emergencyFallback_ = true;
      transition_.reset();
      return false;
    }
    if (title && title[0]) strncpy(meta_.title, title, TITLE_MAX - 1);
    meta_.hasLyrics    = true;
    meta_.isPlaying    = true;
    emergencyFallback_ = false;
    cueCount_          = 1;
    cues_[0].timeMs    = 0;
    strncpy(cues_[0].text, utf8Line, CUE_TEXT_MAX - 1);
    cues_[0].text[CUE_TEXT_MAX - 1] = '\0';
    activeCueIdx_  = 0;
    trackOriginMs_ = millis();
    transition_.transitionTo(cues_[0].text, cfg_);
    return true;
  }

  bool loadSampleTrackStrict(int32_t idx) {
    if (!isValidPlaylistIndex(idx)) {
      Serial.printf("[LYRICS] Rejected invalid playlist index %ld (valid: 0..%u)\n",
                    (long)idx, (unsigned)(SAMPLE_PLAYLIST_COUNT - 1));
      return false;
    }
    return loadSampleTrack((uint8_t)idx);
  }

  bool loadSampleTrack(uint8_t idx) {
    uint8_t safeIdx      = wrapPlaylistIndex(idx);
    sampleIdx_           = safeIdx;
    const SampleTrack& st = SAMPLE_PLAYLIST[safeIdx];
    cfg_.tempoBpm        = st.bpm;
    cfg_.transitionStyle = st.style;
    return loadTrackLrc(st.title, st.artist, st.lrc, 0);
  }

  bool nextSampleTrack()   { return loadSampleTrack(nextPlaylistIndex(sampleIdx_)); }
  bool prevSampleTrack()   { return loadSampleTrack(prevPlaylistIndex(sampleIdx_)); }
  bool randomSampleTrack() { return loadSampleTrack(randomPlaylistIndex(sampleIdx_)); }

  uint8_t currentSampleIndex() const { return wrapPlaylistIndex(sampleIdx_); }
  uint8_t playlistCount() const      { return SAMPLE_PLAYLIST_COUNT; }
  bool    isEmergencyFallback() const{ return emergencyFallback_; }

  void feedAudioBands(const float bands[AUDIO_BAND_COUNT], float bass, float level) {
    for (uint8_t i = 0; i < AUDIO_BAND_COUNT; i++) audio_.bands[i] = bands[i];
    audio_.bass           = bass;
    audio_.level          = level;
    audio_.lastUpdateMs   = millis();
    audio_.externalActive = true;
  }

  void setPlaying(bool playing) { meta_.isPlaying = playing; }
  void restartTrack() {
    if (cueCount_ == 0) {
      loadSampleTrack(sampleIdx_);
      return;
    }
    trackOriginMs_ = millis();
    playbackPosMs_ = 0;
    activeCueIdx_  = 0;
    transition_.transitionFromBlank(cues_[0].text, cfg_);
  }

  void nextCue(uint32_t nowMs) {
    if (cueCount_ <= 1) return;
    activeCueIdx_  = (activeCueIdx_ + 1) % cueCount_;
    trackOriginMs_ = nowMs - cues_[activeCueIdx_].timeMs;
    transition_.transitionTo(cues_[activeCueIdx_].text, cfg_);
  }

  bool shouldActivate() const { return !emergencyFallback_ && meta_.hasLyrics && cueCount_ > 0; }
  const TrackMetadata& metadata() const { return meta_; }
  uint8_t cueCount() const { return cueCount_; }

  void update(float dtSec, uint32_t nowMs) {
    dj_.update(dtSec, nowMs, audio_, meta_.isPlaying, cfg_);
    transition_.update(dtSec);

    if (emergencyFallback_ || !meta_.hasLyrics || cueCount_ == 0 || !meta_.isPlaying) return;

    int32_t rawElapsed = (int32_t)(nowMs - trackOriginMs_) + cfg_.syncOffsetMs;
    playbackPosMs_ = (rawElapsed > 0) ? (uint32_t)rawElapsed : 0;

    if (meta_.durationMs > 0 && playbackPosMs_ >= meta_.durationMs) {
      nextSampleTrack();
      return;
    }

    if (cueCount_ > 1) {
      int8_t wanted = findCueForTime(playbackPosMs_);
      if (wanted != activeCueIdx_ && wanted >= 0 && wanted < (int8_t)cueCount_) {
        activeCueIdx_ = wanted;
        transition_.transitionTo(cues_[activeCueIdx_].text, cfg_);
      }
    }
  }

  void render(Adafruit_SSD1306& oled, uint32_t nowMs, bool flush = true) const {
    oled.clearDisplay();
    dj_.render(oled, 28, 35, nowMs);
    for (int16_t y = 2; y < 62; y += 3) oled.drawPixel(57, y, SSD1306_WHITE);

    oled.setTextSize(1);
    oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(60, 1);
    for (uint8_t i = 0; i < 8 && meta_.title[i]; i++) oled.print(meta_.title[i]);
    oled.drawFastHLine(59, 10, 68, SSD1306_WHITE);

    transition_.render(oled, 59, 13, nowMs);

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
  uint8_t              cueCount_          = 0;
  int8_t               activeCueIdx_      = -1;
  uint8_t              sampleIdx_         = DEFAULT_PLAYLIST_IDX;
  bool                 emergencyFallback_ = false;
  uint32_t             trackOriginMs_     = 0;
  uint32_t             playbackPosMs_     = 0;

  CircularVisualizerDJ dj_;
  LyricTransition      transition_;
};

} // namespace Lyrics
