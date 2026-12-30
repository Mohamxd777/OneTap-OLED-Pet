#pragma once
#include <Arduino.h>
#include <LittleFS.h>
#include <stdarg.h>
#include <time.h>
#include "MailboxCalendarTypes.h"

// ============================================================================
// studio/MailboxCalendarModule.h
// DeskBuddy Evolution Phase 22 (Parts C & D) — Companion Mailbox & Mini Calendar.
//
// Zero cloud dependencies, zero BLE notification listener assumptions,
// zero dedicated OLED inbox/calendar UIs, stored on LittleFS `/svc/*.bin`
// (protecting the 20 KB NVS partition!), and strict NTP time verification!
// ============================================================================

namespace StudioMod {

class MailboxCalendarModule {
public:
  static constexpr const char* MAIL_PATH = "/svc/mail.bin";
  static constexpr const char* CAL_PATH  = "/svc/cal.bin";

  void begin(bool fsReady) {
    fsReady_ = fsReady;
    mail_ = MailboxBlob{}; mail_.checksum = computeMailboxChecksum(mail_);
    cal_  = CalendarBlob{}; cal_.checksum = computeCalendarChecksum(cal_);
    if (fsReady_) {
      if (!LittleFS.exists("/svc")) LittleFS.mkdir("/svc");
      loadMail();
      loadCal();
    }
    Serial.printf("[MAIL/CAL] Ready mail=%u/%u unread=%u cal=%u/%u\n",
                  (unsigned)mail_.count, (unsigned)MAIL_CAPACITY, (unsigned)unreadCount(),
                  (unsigned)cal_.count, (unsigned)CAL_CAPACITY);
  }

  void service(uint32_t nowMs) {
    if ((uint32_t)(nowMs - lastCalCheckMs_) >= 30000UL) {
      lastCalCheckMs_ = nowMs;
      evaluateRemindersNow();
    }
  }

  // --- Mailbox Operations ---
  bool addMessage(const char* sender, const char* text, uint32_t schedDayKey,
                  uint32_t nowMs, uint32_t* outId = nullptr) {
    uint32_t dk = 0;
    readReliableDayKey(&dk);
    if (!addMailInBlob(mail_, sender, text, dk, nowMs / 1000UL, schedDayKey, outId)) return false;
    saveMail();
    return true;
  }

  bool markRead(uint32_t id, bool ack) {
    if (!markMailReadInBlob(mail_, id, ack)) return false;
    saveMail();
    return true;
  }

  bool deleteMessage(uint32_t id) {
    if (!deleteMailInBlob(mail_, id)) return false;
    saveMail();
    return true;
  }

  uint8_t mailCount() const { return mail_.count; }
  uint8_t calCount() const  { return cal_.count; }

  uint8_t unreadCount() const {
    uint8_t u = 0;
    for (uint8_t i = 0; i < mail_.count; i++) if (!mail_.items[i].read) u++;
    return u;
  }

  // --- Calendar Operations ---
  bool addEvent(uint16_t y, uint8_t m, uint8_t d, const char* title, const char* desc,
                bool remOn, uint32_t* outId = nullptr) {
    if (!addCalendarEventInBlob(cal_, y, m, d, title, desc, remOn, outId)) return false;
    evaluateRemindersNow();
    saveCal();
    return true;
  }

  bool setCompleted(uint32_t id, bool done) {
    if (!setCalendarCompleteInBlob(cal_, id, done)) return false;
    saveCal();
    return true;
  }

  bool deleteEvent(uint32_t id) {
    if (!deleteCalendarEventInBlob(cal_, id)) return false;
    saveCal();
    return true;
  }

  uint8_t evaluateRemindersNow() {
    uint32_t dk = 0;
    bool ok = readReliableDayKey(&dk);
    uint8_t trig = evaluateCalendarRemindersInBlob(cal_, ok, dk);
    if (trig > 0) saveCal();
    return trig;
  }

  bool isClockReliable() const {
    uint32_t dk = 0;
    return readReliableDayKey(&dk);
  }

  // --- Zero-Heap Bounded JSON Formatters (Phase 23 APIs) ---
  int formatMailboxJson(char* buf, size_t cap, uint8_t offset = 0, uint8_t limit = 4) const {
    if (limit == 0 || limit > 4) limit = 4;
    size_t pos = 0;
    auto app = [&](const char* fmt, ...) {
      if (pos >= cap) return;
      va_list ap; va_start(ap, fmt);
      int w = vsnprintf(buf + pos, cap - pos, fmt, ap);
      va_end(ap);
      if (w > 0) pos += (size_t)w;
    };
    app("{\"cnt\":%u,\"cap\":%u,\"unread\":%u,\"off\":%u,\"lim\":%u,\"items\":[",
        (unsigned)mail_.count, (unsigned)MAIL_CAPACITY, (unsigned)unreadCount(),
        (unsigned)offset, (unsigned)limit);
    uint8_t emitted = 0;
    for (int i = (int)mail_.count - 1 - (int)offset; i >= 0 && emitted < limit; i--, emitted++) {
      const MailMessage& m = mail_.items[i];
      app("%s{\"id\":%lu,\"from\":\"%s\",\"txt\":\"%s\",\"day\":%lu,\"sch\":%lu,\"rd\":%s,\"ack\":%s}",
          (emitted > 0) ? "," : "", (unsigned long)m.id, m.sender, m.text,
          (unsigned long)m.recvDayKey, (unsigned long)m.schedDayKey,
          m.read ? "true" : "false", m.acked ? "true" : "false");
    }
    app("]}");
    return (int)pos;
  }

  int formatCalendarJson(char* buf, size_t cap, uint8_t offset = 0, uint8_t limit = 4) const {
    if (limit == 0 || limit > 5) limit = 4;
    uint32_t dk = 0;
    bool clkOk = readReliableDayKey(&dk);
    size_t pos = 0;
    auto app = [&](const char* fmt, ...) {
      if (pos >= cap) return;
      va_list ap; va_start(ap, fmt);
      int w = vsnprintf(buf + pos, cap - pos, fmt, ap);
      va_end(ap);
      if (w > 0) pos += (size_t)w;
    };
    app("{\"cnt\":%u,\"cap\":%u,\"timeOk\":%s,\"today\":%lu,\"off\":%u,\"lim\":%u,\"events\":[",
        (unsigned)cal_.count, (unsigned)CAL_CAPACITY, clkOk ? "true" : "false",
        (unsigned long)dk, (unsigned)offset, (unsigned)limit);
    uint8_t emitted = 0;
    for (uint8_t i = offset; i < cal_.count && emitted < limit; i++, emitted++) {
      const CalendarEvent& e = cal_.items[i];
      app("%s{\"id\":%lu,\"y\":%u,\"m\":%u,\"d\":%u,\"t\":\"%s\",\"ds\":\"%s\",\"rem\":%s,\"due\":%s,\"done\":%s}",
          (emitted > 0) ? "," : "", (unsigned long)e.id,
          (unsigned)e.year, (unsigned)e.month, (unsigned)e.day,
          e.title, e.desc, e.remOn ? "true" : "false",
          e.remDue ? "true" : "false", e.completed ? "true" : "false");
    }
    app("]}");
    return (int)pos;
  }

private:
  static bool readReliableDayKey(uint32_t* outDayKey) {
    if (outDayKey) *outDayKey = 0;
    struct tm ti;
    if (!getLocalTime(&ti, 0)) return false;
    int y = ti.tm_year + 1900, m = ti.tm_mon + 1, d = ti.tm_mday;
    if (y < 2024 || y > 2099 || m < 1 || m > 12 || d < 1 || d > 31) return false;
    if (outDayKey) *outDayKey = packDayKey((uint16_t)y, (uint8_t)m, (uint8_t)d);
    return true;
  }

  void loadMail() {
    if (!LittleFS.exists(MAIL_PATH)) return;
    File f = LittleFS.open(MAIL_PATH, FILE_READ);
    if (!f) return;
    if (f.size() == sizeof(MailboxBlob)) {
      f.read(reinterpret_cast<uint8_t*>(&mail_), sizeof(MailboxBlob));
      validateAndRecoverMailboxBlob(mail_);
    }
    f.close();
  }

  void saveMail() {
    if (!fsReady_) return;
    File f = LittleFS.open(MAIL_PATH, FILE_WRITE);
    if (!f) return;
    f.write(reinterpret_cast<const uint8_t*>(&mail_), sizeof(MailboxBlob));
    f.close();
  }

  void loadCal() {
    if (!LittleFS.exists(CAL_PATH)) return;
    File f = LittleFS.open(CAL_PATH, FILE_READ);
    if (!f) return;
    if (f.size() == sizeof(CalendarBlob)) {
      f.read(reinterpret_cast<uint8_t*>(&cal_), sizeof(CalendarBlob));
      validateAndRecoverCalendarBlob(cal_);
    }
    f.close();
  }

  void saveCal() {
    if (!fsReady_) return;
    File f = LittleFS.open(CAL_PATH, FILE_WRITE);
    if (!f) return;
    f.write(reinterpret_cast<const uint8_t*>(&cal_), sizeof(CalendarBlob));
    f.close();
  }

  bool         fsReady_        = false;
  MailboxBlob  mail_;
  CalendarBlob cal_;
  uint32_t     lastCalCheckMs_ = 0;
};

} // namespace StudioMod
