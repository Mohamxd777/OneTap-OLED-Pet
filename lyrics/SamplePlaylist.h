#pragma once
#include <Arduino.h>
#include "LyricsTypes.h"

// ============================================================================
// lyrics/SamplePlaylist.h (v1.0 Phase 1 — Exactly 8 Approved Songs, PROGMEM)
//
// Strictly 8 songs (indices 0..7) stored in Flash (PROGMEM) — zero dynamic
// String allocations, zero Lo-Fi / ninth-slot entry!
//   0: Amal Hayati        — Umm Kulthum
//   1: Hob Eh             — Umm Kulthum
//   2: El Hob Kollo       — Umm Kulthum
//   3: Laylat Hob         — Umm Kulthum (preserved authorized cues)
//   4: Tamally Maak       — Amr Diab    (100% untouched original 8-cue LRC!)
//   5: El Hawa Sultan     — George Wassouf
//   6: Mohtag Le Wogoodak — Mohamed Saeed
//   7: Wahashtini         — Cairokee
// ============================================================================

namespace Lyrics {

struct SampleTrack {
  const char*     title;
  const char*     artist;
  uint16_t        bpm;
  TransitionStyle style;
  const char*     lrc; // Stored in Flash (PROGMEM)
};

// 0) Amal Hayati — Umm Kulthum
static const char LRC_AMAL_HAYATI[] PROGMEM =
  "[00:00.00]وقابلت آمالي\n"
  "[00:03.40]وقابلت الدنيا\n"
  "[00:06.80]وقابلت الحب\n";

// 1) Hob Eh — Umm Kulthum
static const char LRC_HOB_EH[] PROGMEM =
  "[00:00.00]حب ايه اللي\n"
  "[00:03.20]انت جاي تقول\n"
  "[00:06.40]تقول عليه\n";

// 2) El Hob Kollo — Umm Kulthum
static const char LRC_EL_HOB_KOLLO[] PROGMEM =
  "[00:00.00]الحب كله حبيته فيك\n"
  "[00:03.60]الحب كله\n";

// 3) Laylat Hob — Umm Kulthum (reused existing authorized cues unchanged)
static const char LRC_LAYLAT_HOB[] PROGMEM =
  "[00:00.00]♪ ليلة حب هادية\n"
  "[00:03.50]سهر وموسيقى ونور\n"
  "[00:07.00]ايقاع كلاسيك ناعم\n"
  "[00:10.50]يا ليل يا عين\n";

// 4) Tamally Maak — Amr Diab (CRITICAL: preserved 100% unchanged!)
static const char LRC_TAMALLY_MAAK[] PROGMEM =
  "[ti:Tamally Maak]\n"
  "[ar:Amr Diab]\n"
  "[00:00.00]تملي معاك\n"
  "[00:03.00]ولو حتى بعيد عني\n"
  "[00:06.20]في قلبي هواك\n"
  "[00:09.20]تملي معاك\n"
  "[00:12.40]تملي في بالي\n"
  "[00:15.40]وفي قلبي ولا بنساك\n"
  "[00:18.60]تملي واحشني\n"
  "[00:21.80]لو حتى بكون وياك\n";

// 5) El Hawa Sultan — George Wassouf
static const char LRC_EL_HAWA_SULTAN[] PROGMEM =
  "[00:00.00]يا حبيب قلبي\n"
  "[00:03.20]يا حبيبي\n"
  "[00:06.40]يا غرام يحرم عيني\n";

// 6) Mohtag Le Wogoodak — Mohamed Saeed
static const char LRC_MOHTAG[] PROGMEM =
  "[00:00.00]محتاج للوقت\n"
  "[00:03.20]اللي منعنا\n";

// 7) Wahashtini — Cairokee
static const char LRC_WAHASHTINI[] PROGMEM =
  "[00:00.00]قولتلها وحشتيني\n"
  "[00:03.20]قالت وإنت كمان\n";

static const SampleTrack SAMPLE_PLAYLIST[] = {
  {"Amal Hayati",        "Umm Kulthum",    88,  TRANS_MORPH,      LRC_AMAL_HAYATI},
  {"Hob Eh",             "Umm Kulthum",    92,  TRANS_MORPH,      LRC_HOB_EH},
  {"El Hob Kollo",       "Umm Kulthum",    86,  TRANS_CROSSFADE,  LRC_EL_HOB_KOLLO},
  {"Laylat Hob",         "Umm Kulthum",    90,  TRANS_SLIDE_MASK, LRC_LAYLAT_HOB},
  {"Tamally Maak",       "Amr Diab",       116, TRANS_MORPH,      LRC_TAMALLY_MAAK},
  {"El Hawa Sultan",     "George Wassouf", 94,  TRANS_CROSSFADE,  LRC_EL_HAWA_SULTAN},
  {"Mohtag Le Wogoodak", "Mohamed Saeed",  104, TRANS_SLIDE_MASK, LRC_MOHTAG},
  {"Wahashtini",         "Cairokee",       118, TRANS_MORPH,      LRC_WAHASHTINI}
};

static constexpr uint8_t SAMPLE_PLAYLIST_COUNT = 8;
static constexpr uint8_t DEFAULT_PLAYLIST_IDX  = 4; // Tamally Maak
static_assert(sizeof(SAMPLE_PLAYLIST) / sizeof(SAMPLE_PLAYLIST[0]) == SAMPLE_PLAYLIST_COUNT,
              "SAMPLE_PLAYLIST must contain exactly 8 songs (indices 0..7)");

// --- Single Canonical Playlist-Index Validation & Safe Wrap-Around Helpers ---
inline bool isValidPlaylistIndex(int32_t idx) {
  return idx >= 0 && idx < (int32_t)SAMPLE_PLAYLIST_COUNT;
}

inline uint8_t wrapPlaylistIndex(int32_t idx) {
  int32_t cnt = (int32_t)SAMPLE_PLAYLIST_COUNT;
  int32_t r   = idx % cnt;
  if (r < 0) r += cnt;
  return (uint8_t)r;
}

inline uint8_t nextPlaylistIndex(uint8_t cur) {
  return wrapPlaylistIndex((int32_t)wrapPlaylistIndex(cur) + 1);
}

inline uint8_t prevPlaylistIndex(uint8_t cur) {
  return wrapPlaylistIndex((int32_t)wrapPlaylistIndex(cur) - 1);
}

inline uint8_t randomPlaylistIndex(uint8_t avoidIdx) {
  uint8_t safeAvoid = wrapPlaylistIndex(avoidIdx);
  uint8_t offset    = (uint8_t)random(1, SAMPLE_PLAYLIST_COUNT);
  return wrapPlaylistIndex((int32_t)safeAvoid + (int32_t)offset);
}

inline uint8_t sanitizePersistedIndex(int32_t savedIdx, uint8_t fallbackIdx = DEFAULT_PLAYLIST_IDX) {
  if (isValidPlaylistIndex(savedIdx)) return (uint8_t)savedIdx;
  return wrapPlaylistIndex(fallbackIdx);
}

} // namespace Lyrics
