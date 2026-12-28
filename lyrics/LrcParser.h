#pragma once
#include <Arduino.h>
#include <string.h>
#include "LyricsTypes.h"

// ============================================================================
// lyrics/LrcParser.h
// Zero-heap .lrc parser & smart 2-4 word chunker.
//   - Parses [ti:Title], [ar:Artist], and [mm:ss.xx] / [mm:ss.xxx] synced lines
//   - Also accepts plain lines separated by '\n' (auto-timed 2800ms per chunk)
//   - Automatically splits long lines into crisp 2-4 word chunks with smooth
//     interpolated sub-timestamps so Arabic & English stay readable on 128x64!
//   - Conditional activation: returns cue count == 0 for instrumental / empty LRC
// ============================================================================

namespace Lyrics {

class LrcParser {
public:
  // Parse an LRC (or plain multi-line) string into fixed cue array.
  // Returns number of parsed cues (0 means instrumental / no lyrics!).
  static uint8_t parse(const char* rawText,
                       LyricCue* outCues,
                       uint8_t maxCues,
                       TrackMetadata& meta,
                       uint8_t maxWordsPerChunk = 4) {
    if (!rawText || rawText[0] == '\0' || maxCues == 0) {
      meta.hasLyrics = false;
      return 0;
    }

    uint8_t count = 0;
    bool    hasAnyTimestamp = false;
    const char* p = rawText;

    while (*p && count < maxCues) {
      // Skip leading CR/LF/spaces
      while (*p == '\r' || *p == '\n' || *p == ' ' || *p == '\t') p++;
      if (!*p) break;

      // Locate end of line
      const char* lineEnd = p;
      while (*lineEnd && *lineEnd != '\r' && *lineEnd != '\n') lineEnd++;

      // Trim trailing whitespace
      const char* trimEnd = lineEnd;
      while (trimEnd > p && (trimEnd[-1] == ' ' || trimEnd[-1] == '\t')) trimEnd--;

      size_t lineLen = (size_t)(trimEnd - p);
      if (lineLen > 0) {
        // Metadata tags: [ti:...], [ar:...]
        if (lineLen > 5 && p[0] == '[' && trimEnd[-1] == ']') {
          if (strncmp(p, "[ti:", 4) == 0) {
            copyClean(meta.title, TITLE_MAX, p + 4, lineLen - 5);
            p = lineEnd; continue;
          }
          if (strncmp(p, "[ar:", 4) == 0) {
            copyClean(meta.artist, ARTIST_MAX, p + 4, lineLen - 5);
            p = lineEnd; continue;
          }
        }

        // Check for [mm:ss.xx] or [mm:ss] timestamp prefix
        uint32_t tsMs = 0;
        const char* textStart = p;
        bool parsedTs = parseTimestamp(p, trimEnd, tsMs, textStart);

        // Also support lightweight "ms|text" wire format from phone companion
        if (!parsedTs) {
          parsedTs = parsePipeMs(p, trimEnd, tsMs, textStart);
        }

        if (parsedTs) hasAnyTimestamp = true;

        // Trim spaces after timestamp
        while (textStart < trimEnd && (*textStart == ' ' || *textStart == '\t')) textStart++;
        size_t textLen = (size_t)(trimEnd - textStart);

        // Skip empty timestamp markers or pure metadata bracket lines like [al:...]
        if (textLen > 0 && !(textStart[0] == '[' && trimEnd[-1] == ']')) {
          uint32_t baseTime = parsedTs ? tsMs : ((uint32_t)count * 2800UL);
          count = appendChunkedLine(textStart, textLen, baseTime, outCues, count, maxCues, maxWordsPerChunk);
        }
      }
      p = lineEnd;
    }

    // Keep exact .lrc timestamps intact and prevent sub-chunk timestamp overlaps
    if (count > 0 && hasAnyTimestamp) {
      fixOverlappingSubChunks(outCues, count);
    }

    meta.hasLyrics = (count > 0);
    if (count > 0) {
      meta.durationMs = outCues[count - 1].timeMs + 3400UL;
    }
    return count;
  }

private:
  static void copyClean(char* dst, size_t dstCap, const char* src, size_t len) {
    if (dstCap == 0) return;
    while (len > 0 && (*src == ' ' || *src == '\t')) { src++; len--; }
    while (len > 0 && (src[len - 1] == ' ' || src[len - 1] == '\t')) len--;
    size_t n = (len < dstCap - 1) ? len : (dstCap - 1);
    memcpy(dst, src, n);
    dst[n] = '\0';
  }

  static bool isDig(char c) { return c >= '0' && c <= '9'; }

  // Parses "[mm:ss.xx]" or "[mm:ss]"
  static bool parseTimestamp(const char* p, const char* end, uint32_t& outMs, const char*& nextPtr) {
    if (end - p < 7 || p[0] != '[') return false;
    const char* q = p + 1;
    uint32_t mins = 0;
    if (!isDig(*q)) return false;
    while (q < end && isDig(*q)) { mins = mins * 10 + (*q - '0'); q++; }
    if (q >= end || *q != ':') return false;
    q++;
    uint32_t secs = 0;
    if (q >= end || !isDig(*q)) return false;
    while (q < end && isDig(*q)) { secs = secs * 10 + (*q - '0'); q++; }

    uint32_t ms = 0;
    if (q < end && (*q == '.' || *q == ':')) {
      q++;
      uint32_t frac = 0;
      uint8_t digits = 0;
      while (q < end && isDig(*q) && digits < 3) {
        frac = frac * 10 + (*q - '0');
        digits++; q++;
      }
      while (q < end && isDig(*q)) q++; // skip extra precision
      if (digits == 1) ms = frac * 100;
      else if (digits == 2) ms = frac * 10;
      else ms = frac;
    }
    if (q >= end || *q != ']') return false;
    outMs   = mins * 60000UL + secs * 1000UL + ms;
    nextPtr = q + 1;
    return true;
  }

  // Parses "12340|Lyric text" compact companion format
  static bool parsePipeMs(const char* p, const char* end, uint32_t& outMs, const char*& nextPtr) {
    const char* q = p;
    if (q >= end || !isDig(*q)) return false;
    uint32_t val = 0;
    while (q < end && isDig(*q)) { val = val * 10 + (*q - '0'); q++; }
    if (q < end && *q == '|') {
      outMs   = val;
      nextPtr = q + 1;
      return true;
    }
    return false;
  }

  // Splits a long lyric line into crisp 2-4 word chunks for OLED readability
  static uint8_t appendChunkedLine(const char* text, size_t len, uint32_t baseTimeMs,
                                   LyricCue* outCues, uint8_t count, uint8_t maxCues,
                                   uint8_t maxWords) {
    if (maxWords < 2) maxWords = 4;

    // Count total words first
    uint8_t totalWords = 0;
    bool inWord = false;
    for (size_t i = 0; i < len; i++) {
      if (text[i] == ' ' || text[i] == '\t') inWord = false;
      else if (!inWord) { inWord = true; totalWords++; }
    }

    if (totalWords <= maxWords && len < CUE_TEXT_MAX) {
      outCues[count].timeMs = baseTimeMs;
      copyClean(outCues[count].text, CUE_TEXT_MAX, text, len);
      return count + 1;
    }

    // Split into balanced 2-4 word chunks (with ~1600ms tentative sub-step, later clamped)
    size_t pos = 0;
    uint8_t subIdx = 0;
    while (pos < len && count < maxCues) {
      while (pos < len && (text[pos] == ' ' || text[pos] == '\t')) pos++;
      if (pos >= len) break;

      size_t start = pos;
      uint8_t words = 0;
      size_t chunkEnd = start;
      while (pos < len && words < maxWords) {
        size_t wordStart = pos;
        while (pos < len && text[pos] != ' ' && text[pos] != '\t') pos++;
        if (pos - start >= CUE_TEXT_MAX - 1 && words > 0) {
          pos = wordStart;
          break;
        }
        chunkEnd = pos;
        words++;
        while (pos < len && (text[pos] == ' ' || text[pos] == '\t')) pos++;
      }

      outCues[count].timeMs = baseTimeMs + (uint32_t)subIdx * 1550UL;
      copyClean(outCues[count].text, CUE_TEXT_MAX, text + start, chunkEnd - start);
      count++;
      subIdx++;
    }
    return count;
  }

  static void fixOverlappingSubChunks(LyricCue* cues, uint8_t count) {
    for (uint8_t i = 1; i < count; i++) {
      if (cues[i].timeMs <= cues[i - 1].timeMs) {
        cues[i].timeMs = cues[i - 1].timeMs + 1100UL;
      }
    }
  }
};

} // namespace Lyrics
