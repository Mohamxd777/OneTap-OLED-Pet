#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

// ============================================================================
// studio/MailboxCalendarTypes.h
// DeskBuddy Evolution Phase 22 (Parts C & D) — Companion Mailbox & Mini Calendar.
//
// Pure C++17 portable types, validation, duplicate protection, exact calendar
// date verification (incl. leap years), and unreliable-clock reminder guard!
// ============================================================================

namespace StudioMod {

// --- Part C: Companion Mailbox ---
static constexpr uint32_t MAIL_MAGIC          = 0x4D414931UL; // 'MAI1'
static constexpr uint8_t  MAIL_VERSION        = 1;
static constexpr uint8_t  MAIL_CAPACITY       = 8;
static constexpr uint8_t  MAIL_TEXT_MAX       = 64;           // 63 chars + NUL
static constexpr uint8_t  MAIL_SENDER_MAX     = 16;
static constexpr uint32_t MAIL_DEDUP_SEC      = 60UL;

struct MailMessage {
  uint32_t id          = 0;
  uint32_t recvDayKey  = 0; // YYYYMMDD if reliable clock, else 0
  uint32_t uptimeSec   = 0;
  uint32_t schedDayKey = 0; // Optional scheduled display date YYYYMMDD (0 = none)
  uint32_t textHash    = 0;
  uint8_t  read        = 0;
  uint8_t  acked       = 0;
  uint8_t  used        = 0;
  uint8_t  reserved    = 0;
  char     sender[MAIL_SENDER_MAX] = {};
  char     text[MAIL_TEXT_MAX]     = {};
};

struct MailboxBlob {
  uint32_t    magic    = MAIL_MAGIC;
  uint8_t     version  = MAIL_VERSION;
  uint8_t     count    = 0;
  uint16_t    reserved = 0;
  uint32_t    nextId   = 0;
  MailMessage items[MAIL_CAPACITY] = {};
  uint32_t    checksum = 0;
};

inline bool validateTextStrict(const char* txt, size_t maxLenInclNul) {
  if (!txt || txt[0] == '\0') return false;
  size_t len = 0;
  bool hasVisible = false;
  while (txt[len] != '\0') {
    if (len + 1U >= maxLenInclNul) return false; // Strictly reject oversized payloads!
    unsigned char c = (unsigned char)txt[len];
    if (c < 0x20 || c == 0x7F || c == '"' || c == '\\') return false;
    if (c != ' ') hasVisible = true;
    len++;
  }
  return hasVisible;
}

inline uint32_t hashMailStr(const char* s) {
  uint32_t h = 2166136261UL;
  if (!s) return h;
  for (size_t i = 0; s[i] != '\0'; i++) {
    h ^= (unsigned char)s[i];
    h *= 16777619UL;
  }
  return h;
}

inline uint32_t computeMailboxChecksum(const MailboxBlob& b) {
  const uint8_t* p = reinterpret_cast<const uint8_t*>(&b);
  uint32_t h = 2166136261UL;
  for (size_t i = 0; i < offsetof(MailboxBlob, checksum); i++) {
    h ^= p[i]; h *= 16777619UL;
  }
  return h;
}

inline bool validateAndRecoverMailboxBlob(MailboxBlob& b) {
  bool ok = (b.magic == MAIL_MAGIC) && (b.version == MAIL_VERSION) &&
            (b.count <= MAIL_CAPACITY) && (b.checksum == computeMailboxChecksum(b));
  if (!ok) {
    b = MailboxBlob{};
    b.checksum = computeMailboxChecksum(b);
    return false;
  }
  return true;
}

inline bool addMailInBlob(MailboxBlob& b, const char* sender, const char* text,
                          uint32_t recvDayKey, uint32_t nowSec, uint32_t schedDayKey,
                          uint32_t* outId = nullptr) {
  if (outId) *outId = 0;
  if (!validateTextStrict(text, MAIL_TEXT_MAX)) return false;
  uint32_t h = hashMailStr(text);

  // Duplicate suppression within 60s
  for (uint8_t i = 0; i < b.count && i < MAIL_CAPACITY; i++) {
    if (b.items[i].textHash == h) {
      uint32_t dt = (nowSec >= b.items[i].uptimeSec) ? (nowSec - b.items[i].uptimeSec) : 0UL;
      if (dt < MAIL_DEDUP_SEC) return false;
    }
  }

  // Bounded FIFO eviction when full (prefers oldest read/acked message first)
  if (b.count >= MAIL_CAPACITY) {
    uint8_t victim = 0;
    for (uint8_t i = 0; i < MAIL_CAPACITY; i++) {
      if (b.items[i].read || b.items[i].acked) { victim = i; break; }
    }
    for (uint8_t i = victim; i + 1U < MAIL_CAPACITY; i++) b.items[i] = b.items[i + 1U];
    b.count = MAIL_CAPACITY - 1U;
  }

  MailMessage m{};
  m.id          = ++b.nextId;
  m.recvDayKey  = recvDayKey;
  m.uptimeSec   = nowSec;
  m.schedDayKey = schedDayKey;
  m.textHash    = h;
  m.read        = 0;
  m.acked       = 0;
  m.used        = 1;
  if (sender && validateTextStrict(sender, MAIL_SENDER_MAX)) {
    strncpy(m.sender, sender, MAIL_SENDER_MAX - 1);
  } else {
    strncpy(m.sender, "Companion", MAIL_SENDER_MAX - 1);
  }
  strncpy(m.text, text, MAIL_TEXT_MAX - 1);

  b.items[b.count++] = m;
  b.checksum = computeMailboxChecksum(b);
  if (outId) *outId = m.id;
  return true;
}

inline bool markMailReadInBlob(MailboxBlob& b, uint32_t id, bool ack) {
  for (uint8_t i = 0; i < b.count && i < MAIL_CAPACITY; i++) {
    if (b.items[i].id == id) {
      b.items[i].read = 1;
      if (ack) b.items[i].acked = 1;
      b.checksum = computeMailboxChecksum(b);
      return true;
    }
  }
  return false;
}

inline bool deleteMailInBlob(MailboxBlob& b, uint32_t id) {
  for (uint8_t i = 0; i < b.count && i < MAIL_CAPACITY; i++) {
    if (b.items[i].id == id) {
      for (uint8_t j = i; j + 1U < b.count; j++) b.items[j] = b.items[j + 1U];
      b.count--;
      b.items[b.count] = MailMessage{};
      b.checksum = computeMailboxChecksum(b);
      return true;
    }
  }
  return false;
}

// --- Part D: Mini Calendar ---
static constexpr uint32_t CAL_MAGIC     = 0x43414C31UL; // 'CAL1'
static constexpr uint8_t  CAL_VERSION   = 1;
static constexpr uint8_t  CAL_CAPACITY  = 10;
static constexpr uint8_t  CAL_TITLE_MAX = 24;
static constexpr uint8_t  CAL_DESC_MAX  = 40;

struct CalendarEvent {
  uint32_t id        = 0;
  uint16_t year      = 0; // 2024..2099
  uint8_t  month     = 0; // 1..12
  uint8_t  day       = 0; // 1..31
  uint8_t  remOn     = 0; // Reminder requested
  uint8_t  remDue    = 0; // Triggered ONLY when reliable clock >= event date!
  uint8_t  completed = 0;
  uint8_t  used      = 0;
  char     title[CAL_TITLE_MAX] = {};
  char     desc[CAL_DESC_MAX]   = {};
};

struct CalendarBlob {
  uint32_t      magic    = CAL_MAGIC;
  uint8_t       version  = CAL_VERSION;
  uint8_t       count    = 0;
  uint16_t      reserved = 0;
  uint32_t      nextId   = 0;
  CalendarEvent items[CAL_CAPACITY] = {};
  uint32_t      checksum = 0;
};

inline bool isLeapYear(uint16_t y) {
  return ((y % 4U == 0) && (y % 100U != 0)) || (y % 400U == 0);
}

inline uint8_t daysInMonth(uint16_t y, uint8_t m) {
  static constexpr uint8_t DM[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
  if (m < 1 || m > 12) return 0;
  if (m == 2 && isLeapYear(y)) return 29;
  return DM[m - 1];
}

inline bool isValidCalendarDate(uint16_t y, uint8_t m, uint8_t d) {
  if (y < 2024 || y > 2099 || m < 1 || m > 12) return false;
  return d >= 1 && d <= daysInMonth(y, m);
}

inline uint32_t packDayKey(uint16_t y, uint8_t m, uint8_t d) {
  return (uint32_t)y * 10000UL + (uint32_t)m * 100UL + (uint32_t)d;
}

inline uint32_t computeCalendarChecksum(const CalendarBlob& b) {
  const uint8_t* p = reinterpret_cast<const uint8_t*>(&b);
  uint32_t h = 2166136261UL;
  for (size_t i = 0; i < offsetof(CalendarBlob, checksum); i++) {
    h ^= p[i]; h *= 16777619UL;
  }
  return h;
}

inline bool validateAndRecoverCalendarBlob(CalendarBlob& b) {
  bool ok = (b.magic == CAL_MAGIC) && (b.version == CAL_VERSION) &&
            (b.count <= CAL_CAPACITY) && (b.checksum == computeCalendarChecksum(b));
  if (ok) {
    for (uint8_t i = 0; i < b.count; i++) {
      if (!isValidCalendarDate(b.items[i].year, b.items[i].month, b.items[i].day)) { ok = false; break; }
    }
  }
  if (!ok) {
    b = CalendarBlob{};
    b.checksum = computeCalendarChecksum(b);
    return false;
  }
  return true;
}

inline bool addCalendarEventInBlob(CalendarBlob& b, uint16_t y, uint8_t m, uint8_t d,
                                   const char* title, const char* desc, bool remOn,
                                   uint32_t* outId = nullptr) {
  if (outId) *outId = 0;
  if (!isValidCalendarDate(y, m, d)) return false;
  if (!validateTextStrict(title, CAL_TITLE_MAX)) return false;
  if (desc && desc[0] != '\0' && !validateTextStrict(desc, CAL_DESC_MAX)) return false;
  if (b.count >= CAL_CAPACITY) return false; // Strict bounded capacity

  CalendarEvent ev{};
  ev.id        = ++b.nextId;
  ev.year      = y;
  ev.month     = m;
  ev.day       = d;
  ev.remOn     = remOn ? 1 : 0;
  ev.remDue    = 0;
  ev.completed = 0;
  ev.used      = 1;
  strncpy(ev.title, title, CAL_TITLE_MAX - 1);
  if (desc && desc[0] != '\0') strncpy(ev.desc, desc, CAL_DESC_MAX - 1);

  b.items[b.count++] = ev;
  b.checksum = computeCalendarChecksum(b);
  if (outId) *outId = ev.id;
  return true;
}

// Evaluates reminders ONLY when `timeReliable == true` and `todayDayKey` is valid!
inline uint8_t evaluateCalendarRemindersInBlob(CalendarBlob& b, bool timeReliable, uint32_t todayDayKey) {
  if (!timeReliable || todayDayKey < 20240101UL || todayDayKey > 20991231UL) return 0;
  uint8_t triggered = 0;
  for (uint8_t i = 0; i < b.count && i < CAL_CAPACITY; i++) {
    CalendarEvent& e = b.items[i];
    if (e.remOn && !e.completed && !e.remDue) {
      if (todayDayKey >= packDayKey(e.year, e.month, e.day)) {
        e.remDue = 1;
        triggered++;
      }
    }
  }
  if (triggered > 0) b.checksum = computeCalendarChecksum(b);
  return triggered;
}

inline bool setCalendarCompleteInBlob(CalendarBlob& b, uint32_t id, bool done) {
  for (uint8_t i = 0; i < b.count && i < CAL_CAPACITY; i++) {
    if (b.items[i].id == id) {
      b.items[i].completed = done ? 1 : 0;
      if (done) b.items[i].remDue = 0;
      b.checksum = computeCalendarChecksum(b);
      return true;
    }
  }
  return false;
}

inline bool deleteCalendarEventInBlob(CalendarBlob& b, uint32_t id) {
  for (uint8_t i = 0; i < b.count && i < CAL_CAPACITY; i++) {
    if (b.items[i].id == id) {
      for (uint8_t j = i; j + 1U < b.count; j++) b.items[j] = b.items[j + 1U];
      b.count--;
      b.items[b.count] = CalendarEvent{};
      b.checksum = computeCalendarChecksum(b);
      return true;
    }
  }
  return false;
}

} // namespace StudioMod
