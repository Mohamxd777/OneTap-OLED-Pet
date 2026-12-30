#pragma once
#include <stdint.h>
#include <stddef.h>

// ============================================================================
// smartdesk/SmartDeskTypes.h
// DeskBuddy Phase 13 — Device-First Smart Desk Profiles & BLE Media Types.
//
// Host-testable (zero Arduino dependency!) so CI regression tests directly
// verify all 4 Desk Profiles, 6 Consumer Control HID media actions,
// profile bounds validation, and DeskProfileBlob checksum/recovery.
// ============================================================================

namespace SmartDeskMod {

// --- 1. Configurable Desk Profiles (never reset progression/customization!) ---
enum DeskProfileId : uint8_t {
  DESK_WORK   = 0, // Calm deep-work companion, subtle audio, Pomodoro shortcut
  DESK_STUDY  = 1, // Steady study companion, calm autonomous life, Pomodoro/Quotes
  DESK_GAMING = 2, // High-energy companion, full retro audio, Lively life, Arcade shortcut
  DESK_RELAX  = 3, // Cozy dimmed OLED, soft audio, Calm life, Clock/Music shortcut
  DESK_PROFILE_COUNT = 4
};

struct DeskProfileConfig {
  DeskProfileId id;
  const char*   name;
  const char*   caption;       // Short desk reaction caption shown on switch
  bool          autoMood;      // Preferred Home auto-mood cycling
  bool          dimScreen;     // Preferred OLED dimming
  bool          quietLifeAudio;// Preferred Autonomous Life audio restraint
  uint8_t       lifeMode;      // 1 = LIFE_CALM, 2 = LIFE_LIVELY
  uint8_t       homeEmotion;   // Base emotion index (0=Normal, 7=Sleepy, 12=Cool)
  const char*   quickToolName; // Primary paired utility name
};

static const DeskProfileConfig DESK_PROFILES[DESK_PROFILE_COUNT] = {
  { DESK_WORK,   "Work",   "Deep work mode",  false, false, true,  1, 0,  "Pomodoro"  },
  { DESK_STUDY,  "Study",  "Study sprint!",   true,  false, true,  1, 0,  "Pomodoro"  },
  { DESK_GAMING, "Gaming", "Game on!",        true,  false, false, 2, 12, "Arcade"    },
  { DESK_RELAX,  "Relax",  "Chill desk mode", true,  true,  true,  1, 7,  "DeskClock" }
};

inline bool isValidDeskProfile(int32_t id) {
  return id >= 0 && id < (int32_t)DESK_PROFILE_COUNT;
}

inline const char* deskProfileName(DeskProfileId id) {
  return ((uint8_t)id < DESK_PROFILE_COUNT) ? DESK_PROFILES[(uint8_t)id].name : "Work";
}

// --- 2. Supported BLE Consumer Control HID Media Actions (Consumer Page 0x0C ONLY!) ---
// Bitmasks match music.h kConsumerReportMap verbatim (ZERO Keyboard HID!).
enum DeskMediaAction : uint8_t {
  DMEDIA_PLAY_PAUSE = 0, // Bit 3 (0xCD)
  DMEDIA_NEXT       = 1, // Bit 4 (0xB5)
  DMEDIA_PREV       = 2, // Bit 5 (0xB6)
  DMEDIA_VOL_UP     = 3, // Bit 0 (0xE9)
  DMEDIA_VOL_DOWN   = 4, // Bit 1 (0xEA)
  DMEDIA_MUTE       = 5, // Bit 2 (0xE2)
  DMEDIA_COUNT      = 6
};

inline uint8_t deskMediaBitmask(DeskMediaAction act) {
  switch (act) {
    case DMEDIA_PLAY_PAUSE: return (uint8_t)(1U << 3);
    case DMEDIA_NEXT:       return (uint8_t)(1U << 4);
    case DMEDIA_PREV:       return (uint8_t)(1U << 5);
    case DMEDIA_VOL_UP:     return (uint8_t)(1U << 0);
    case DMEDIA_VOL_DOWN:   return (uint8_t)(1U << 1);
    case DMEDIA_MUTE:       return (uint8_t)(1U << 2);
    default:                return 0;
  }
}

inline const char* deskMediaLabel(DeskMediaAction act) {
  switch (act) {
    case DMEDIA_PLAY_PAUSE: return "PLAY/PAUSE";
    case DMEDIA_NEXT:       return "NEXT >>";
    case DMEDIA_PREV:       return "<< PREV";
    case DMEDIA_VOL_UP:     return "VOL +";
    case DMEDIA_VOL_DOWN:   return "VOL -";
    case DMEDIA_MUTE:       return "MUTE";
    default:                return "NONE";
  }
}

// --- 3. Compact Checksummed Profile Blob (Stored inside EXISTING "mini_agent" NVS!) ---
static constexpr uint8_t DESK_SCHEMA_VERSION = 1;

struct DeskProfileBlob {
  uint8_t  version   = DESK_SCHEMA_VERSION;
  uint8_t  profileId = (uint8_t)DESK_WORK;
  uint8_t  flags     = 0;
  uint8_t  reserved0 = 0;
  uint32_t checksum  = 0;
};

inline uint32_t computeDeskChecksum(const DeskProfileBlob& b) {
  const uint8_t* p = reinterpret_cast<const uint8_t*>(&b);
  size_t len = sizeof(DeskProfileBlob) - sizeof(b.checksum);
  uint32_t h = 2166136261UL;
  for (size_t i = 0; i < len; i++) {
    h ^= p[i];
    h *= 16777619UL;
  }
  return h;
}

inline bool validateAndRecoverDeskBlob(DeskProfileBlob& b) {
  if (b.version == DESK_SCHEMA_VERSION &&
      isValidDeskProfile(b.profileId) &&
      b.checksum == computeDeskChecksum(b)) {
    return true;
  }
  b = DeskProfileBlob{};
  b.checksum = computeDeskChecksum(b);
  return false;
}

// Result code returned by SmartDeskUI to request opening an existing DeskBuddy utility
enum DeskLaunchRequest : uint8_t {
  DLAUNCH_NONE = 0,
  DLAUNCH_EXIT,
  DLAUNCH_POMODORO,
  DLAUNCH_STOPWATCH,
  DLAUNCH_CLOCK,
  DLAUNCH_MUSIC,
  DLAUNCH_ARCADE
};

} // namespace SmartDeskMod
