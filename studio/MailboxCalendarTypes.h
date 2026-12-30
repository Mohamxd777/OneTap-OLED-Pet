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

inline bool setMailReadInBlob(MailboxBlob& b, uint32_t id, bool isRead, bool ack) {
  for (uint8_t i = 0; i < b.count && i < MAIL_CAPACITY; i++) {
    if (b.items[i].id == id) {
      b.items[i].read  = isRead ? 1 : 0;
      b.items[i].acked = (isRead && ack) ? 1 : (isRead ? b.items[i].acked : 0);
      b.checksum = computeMailboxChecksum(b);
      return true;
    }
  }
  return false;
}

inline bool markMailReadInBlob(MailboxBlob& b, uint32_t id, bool ack) {
  return setMailReadInBlob(b, id, true, ack);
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
static constexpr uint32_t CAL_MAGIC       = 0x43414C31UL; // 'CAL1'
static constexpr uint8_t  CAL_VERSION_V1  = 1;
static constexpr uint8_t  CAL_VERSION     = 2;
static constexpr uint8_t  CAL_CAPACITY    = 10;
static constexpr uint8_t  CAL_TITLE_MAX   = 24;
static constexpr uint8_t  CAL_DESC_MAX    = 40;
static constexpr uint8_t  CAL_HOUR_ALLDAY = 255;

// Legacy v1 structs preserved strictly for lossless LittleFS migration!
struct CalendarEventV1 {
  uint32_t id;
  uint16_t year;
  uint8_t  month;
  uint8_t  day;
  uint8_t  remOn;
  uint8_t  remDue;
  uint8_t  completed;
  uint8_t  used;
  char     title[CAL_TITLE_MAX];
  char     desc[CAL_DESC_MAX];
};

struct CalendarBlobV1 {
  uint32_t        magic;
  uint8_t         version;
  uint8_t         count;
  uint16_t        reserved;
  uint32_t        nextId;
  CalendarEventV1 items[CAL_CAPACITY];
  uint32_t        checksum;
};

struct CalendarEvent {
  uint32_t id        = 0;
  uint16_t year      = 0; // 2024..2099
  uint8_t  month     = 0; // 1..12
  uint8_t  day       = 0; // 1..31
  uint8_t  hour      = CAL_HOUR_ALLDAY; // 0..23 or 255 (all-day / midnight)
  uint8_t  minute    = 0; // 0..59
  uint8_t  remOn     = 0; // Reminder requested
  uint8_t  remDue    = 0; // Triggered ONLY when reliable clock >= event date/time!
  uint8_t  notified  = 0; // 1 = Physical OLED + SoundEngine alert already delivered (survives reboot!)
  uint8_t  completed = 0;
  uint8_t  used      = 0;
  uint8_t  reserved  = 0;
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

inline bool isValidCalendarTime(uint8_t hr, uint8_t mn) {
  if (hr == CAL_HOUR_ALLDAY) return mn == 0;
  return hr <= 23U && mn <= 59U;
}

inline uint32_t packDayKey(uint16_t y, uint8_t m, uint8_t d) {
  return (uint32_t)y * 10000UL + (uint32_t)m * 100UL + (uint32_t)d;
}

inline uint32_t computeCalendarV1Checksum(const CalendarBlobV1& b) {
  const uint8_t* p = reinterpret_cast<const uint8_t*>(&b);
  uint32_t h = 2166136261UL;
  for (size_t i = 0; i < offsetof(CalendarBlobV1, checksum); i++) {
    h ^= p[i]; h *= 16777619UL;
  }
  return h;
}

inline uint32_t computeCalendarChecksum(const CalendarBlob& b) {
  const uint8_t* p = reinterpret_cast<const uint8_t*>(&b);
  uint32_t h = 2166136261UL;
  for (size_t i = 0; i < offsetof(CalendarBlob, checksum); i++) {
    h ^= p[i]; h *= 16777619UL;
  }
  return h;
}

inline bool migrateCalendarV1ToV2(const CalendarBlobV1& v1, CalendarBlob& out) {
  out = CalendarBlob{};
  if (v1.magic != CAL_MAGIC || v1.version != CAL_VERSION_V1 ||
      v1.count > CAL_CAPACITY || v1.checksum != computeCalendarV1Checksum(v1)) {
    out.checksum = computeCalendarChecksum(out);
    return false;
  }
  out.count  = v1.count;
  out.nextId = v1.nextId;
  for (uint8_t i = 0; i < v1.count; i++) {
    const CalendarEventV1& s = v1.items[i];
    if (!isValidCalendarDate(s.year, s.month, s.day)) {
      out = CalendarBlob{}; out.checksum = computeCalendarChecksum(out); return false;
    }
    CalendarEvent& d = out.items[i];
    d.id        = s.id;
    d.year      = s.year;
    d.month     = s.month;
    d.day       = s.day;
    d.hour      = CAL_HOUR_ALLDAY;
    d.minute    = 0;
    d.remOn     = s.remOn ? 1 : 0;
    d.remDue    = s.remDue ? 1 : 0;
    d.notified  = s.remDue ? 1 : 0; // Do not blast old pre-migration events on boot
    d.completed = s.completed ? 1 : 0;
    d.used      = 1;
    strncpy(d.title, s.title, CAL_TITLE_MAX - 1);
    strncpy(d.desc,  s.desc,  CAL_DESC_MAX - 1);
  }
  out.checksum = computeCalendarChecksum(out);
  return true;
}

inline bool validateAndRecoverCalendarBlob(CalendarBlob& b) {
  bool ok = (b.magic == CAL_MAGIC) && (b.version == CAL_VERSION) &&
            (b.count <= CAL_CAPACITY) && (b.checksum == computeCalendarChecksum(b));
  if (ok) {
    for (uint8_t i = 0; i < b.count; i++) {
      if (!isValidCalendarDate(b.items[i].year, b.items[i].month, b.items[i].day) ||
          !isValidCalendarTime(b.items[i].hour, b.items[i].minute)) { ok = false; break; }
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
                                   uint32_t* outId = nullptr,
                                   uint8_t hr = CAL_HOUR_ALLDAY, uint8_t mn = 0) {
  if (outId) *outId = 0;
  if (!isValidCalendarDate(y, m, d)) return false;
  if (!isValidCalendarTime(hr, mn)) return false;
  if (!validateTextStrict(title, CAL_TITLE_MAX)) return false;
  if (desc && desc[0] != '\0' && !validateTextStrict(desc, CAL_DESC_MAX)) return false;
  if (b.count >= CAL_CAPACITY) return false; // Strict bounded capacity

  CalendarEvent ev{};
  ev.id        = ++b.nextId;
  ev.year      = y;
  ev.month     = m;
  ev.day       = d;
  ev.hour      = hr;
  ev.minute    = (hr == CAL_HOUR_ALLDAY) ? 0 : mn;
  ev.remOn     = remOn ? 1 : 0;
  ev.remDue    = 0;
  ev.notified  = 0;
  ev.completed = 0;
  ev.used      = 1;
  strncpy(ev.title, title, CAL_TITLE_MAX - 1);
  if (desc && desc[0] != '\0') strncpy(ev.desc, desc, CAL_DESC_MAX - 1);

  b.items[b.count++] = ev;
  b.checksum = computeCalendarChecksum(b);
  if (outId) *outId = ev.id;
  return true;
}

inline bool editCalendarEventInBlob(CalendarBlob& b, uint32_t id, uint16_t y, uint8_t m, uint8_t d,
                                    const char* title, const char* desc, bool remOn,
                                    uint8_t hr = CAL_HOUR_ALLDAY, uint8_t mn = 0) {
  if (!isValidCalendarDate(y, m, d) || !isValidCalendarTime(hr, mn)) return false;
  if (!validateTextStrict(title, CAL_TITLE_MAX)) return false;
  if (desc && desc[0] != '\0' && !validateTextStrict(desc, CAL_DESC_MAX)) return false;
  for (uint8_t i = 0; i < b.count && i < CAL_CAPACITY; i++) {
    if (b.items[i].id == id) {
      CalendarEvent& ev = b.items[i];
      bool scheduleChanged = (ev.year != y || ev.month != m || ev.day != d ||
                              ev.hour != hr || ev.minute != ((hr == CAL_HOUR_ALLDAY) ? 0 : mn));
      ev.year   = y;
      ev.month  = m;
      ev.day    = d;
      ev.hour   = hr;
      ev.minute = (hr == CAL_HOUR_ALLDAY) ? 0 : mn;
      ev.remOn  = remOn ? 1 : 0;
      if (scheduleChanged || !remOn) {
        ev.remDue   = 0;
        ev.notified = 0; // Allow re-scheduling cleanly when user edits date/time!
      }
      memset(ev.title, 0, sizeof(ev.title));
      memset(ev.desc,  0, sizeof(ev.desc));
      strncpy(ev.title, title, CAL_TITLE_MAX - 1);
      if (desc && desc[0] != '\0') strncpy(ev.desc, desc, CAL_DESC_MAX - 1);
      b.checksum = computeCalendarChecksum(b);
      return true;
    }
  }
  return false;
}

// Evaluates reminders ONLY when `timeReliable == true` and compares date + optional HH:MM!
inline uint8_t evaluateCalendarRemindersWithTimeInBlob(CalendarBlob& b, bool timeReliable,
                                                       uint32_t todayDayKey,
                                                       uint8_t nowHour, uint8_t nowMin) {
  if (!timeReliable || todayDayKey < 20240101UL || todayDayKey > 20991231UL) return 0;
  if (nowHour > 23U || nowMin > 59U) return 0;
  uint8_t triggered = 0;
  uint16_t nowMins = (uint16_t)nowHour * 60U + (uint16_t)nowMin;
  for (uint8_t i = 0; i < b.count && i < CAL_CAPACITY; i++) {
    CalendarEvent& e = b.items[i];
    if (e.remOn && !e.completed && !e.remDue) {
      uint32_t evKey = packDayKey(e.year, e.month, e.day);
      bool dueNow = false;
      if (todayDayKey > evKey) {
        dueNow = true; // Past/missed event (persists due state once until acknowledged/completed)
      } else if (todayDayKey == evKey) {
        if (e.hour == CAL_HOUR_ALLDAY) dueNow = true;
        else dueNow = (nowMins >= ((uint16_t)e.hour * 60U + (uint16_t)e.minute));
      }
      if (dueNow) {
        e.remDue = 1;
        triggered++;
      }
    }
  }
  if (triggered > 0) b.checksum = computeCalendarChecksum(b);
  return triggered;
}

// Backward-compatible wrapper (all-day comparison at 23:59)
inline uint8_t evaluateCalendarRemindersInBlob(CalendarBlob& b, bool timeReliable, uint32_t todayDayKey) {
  return evaluateCalendarRemindersWithTimeInBlob(b, timeReliable, todayDayKey, 23, 59);
}

// Atomically claims the next due, un-notified physical reminder so it NEVER duplicates across reboots!
inline bool claimNextPhysicalReminderInBlob(CalendarBlob& b, CalendarEvent& outEv) {
  for (uint8_t i = 0; i < b.count && i < CAL_CAPACITY; i++) {
    CalendarEvent& e = b.items[i];
    if (e.remOn && e.remDue && !e.completed && !e.notified) {
      e.notified = 1;
      outEv = e;
      b.checksum = computeCalendarChecksum(b);
      return true;
    }
  }
  return false;
}

inline bool setCalendarCompleteInBlob(CalendarBlob& b, uint32_t id, bool done) {
  for (uint8_t i = 0; i < b.count && i < CAL_CAPACITY; i++) {
    if (b.items[i].id == id) {
      b.items[i].completed = done ? 1 : 0;
      if (done) { b.items[i].remDue = 0; b.items[i].notified = 1; }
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
