#pragma once
#include <Arduino.h>

// ============================================================================
// lyrics/SamplePlaylist.h
// Built-in 3-track mock/sample playlist in Flash (PROGMEM) for instant testing:
//   Track 0: Arabic synced LRC  ("Tamally Maak" - Amr Diab style)
//   Track 1: English synced LRC ("Blinding Lights" - synth vibe)
//   Track 2: Instrumental Track (NO lyrics -> tests Conditional Activation!)
// ============================================================================

namespace Lyrics {

struct SampleTrack {
  const char* title;
  const char* artist;
  const char* lrc; // empty string "" means instrumental (no lyrics)
};

static const char SAMPLE_ARABIC_LRC[] PROGMEM =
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

static const char SAMPLE_ENGLISH_LRC[] PROGMEM =
  "[ti:Blinding Lights]\n"
  "[ar:The Weeknd]\n"
  "[00:00.00]I said ooh\n"
  "[00:02.60]I'm blinded by the lights\n"
  "[00:05.60]No I can't sleep\n"
  "[00:08.40]until I feel your touch\n"
  "[00:11.60]Hey hey hey\n"
  "[00:14.20]DJ drop the beat!\n";

static const char SAMPLE_INSTRUMENTAL_LRC[] PROGMEM = "";

static const SampleTrack SAMPLE_PLAYLIST[] = {
  {"Tamally Maak",    "Amr Diab",   SAMPLE_ARABIC_LRC},
  {"Blinding Lights", "The Weeknd", SAMPLE_ENGLISH_LRC},
  {"Lo-Fi Chill",     "Instrumental", SAMPLE_INSTRUMENTAL_LRC}
};

static constexpr uint8_t SAMPLE_PLAYLIST_COUNT = sizeof(SAMPLE_PLAYLIST) / sizeof(SAMPLE_PLAYLIST[0]);

} // namespace Lyrics
