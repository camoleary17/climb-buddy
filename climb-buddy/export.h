#pragma once

// The retained sessions and their climbs, as CSV. One line at a time, each
// line with its newline, and each line under 120 bytes. Nothing here is saved.
// traceLine compiles out when the trace is off, so the dump does not use it.

#include <stdio.h>
#include <Arduino.h>

#include "history.h"

inline void exportDate(uint16_t start, char *buf, size_t n) {
  if (start == 0) {
    buf[0] = 0;
    return;
  }
  int y, m, d;
  unpackYmd(ymdSince2020(start), y, m, d);
  snprintf(buf, n, "%04d-%02d-%02d", y, m, d);
}

inline void exportMinute(uint16_t mark, char *buf, size_t n) {
  if ((mark & kHistMinuteValid) == 0) {
    buf[0] = 0;
    return;
  }
  int minute = mark & kHistMinuteMask;
  snprintf(buf, n, "%02d:%02d", minute / 60, minute % 60);
}

inline void exportHardGrade(bool rope, uint8_t index, char *buf, size_t n) {
  if (index == kGradeUnset) {
    buf[0] = 0;
    return;
  }
  gradeName(rope, index, buf, n);
}

inline void exportClimbGrade(uint8_t climb, char *buf, size_t n) {
  if (climbSkipped(climb)) {
    snprintf(buf, n, "SKIP");
    return;
  }
  gradeName(climbIsRope(climb), climbIndex(climb), buf, n);
}

inline int exportHistory(const History &h, void (*write)(const char *bytes, size_t n, void *ctx), void *ctx) {
  const char sessionHead[] = "session,date,span,attempts,sends,boulder,rope,outdoor,minute,session_id\n";
  const char climbHead[] = "climb,date,send,discipline,grade,session_id,activity_date\n";
  int climbs = 0;
  char line[96];
  write(sessionHead, sizeof(sessionHead) - 1, ctx);
  for (int i = 0; i < h.count; i++) {
    const HistSession &s = h.sessions[i];
    char date[16];
    char boulder[8];
    char rope[8];
    char minute[8];
    exportDate(s.start, date, sizeof(date));
    exportHardGrade(false, s.hardBoulder, boulder, sizeof(boulder));
    exportHardGrade(true, s.hardRope, rope, sizeof(rope));
    exportMinute(s.mark, minute, sizeof(minute));
    int outdoor = (s.mark & kHistOutdoor) != 0 ? 1 : 0;
    int wrote = snprintf(line, sizeof(line), "session,%s,%d,%d,%d,%s,%s,%d,%s,%d\n", date, (int)s.extra, (int)s.attempts,
                         (int)s.sends, boulder, rope, outdoor, minute, i+1);
    if (wrote > 0 && wrote < (int)sizeof(line)) {
      write(line, (size_t)wrote, ctx);
    }
  }
  write(climbHead, sizeof(climbHead) - 1, ctx);
  for (int i = 0; i < h.count; i++) {
    const HistSession &s = h.sessions[i];
    char date[16];
    exportDate(s.start, date, sizeof(date));
    for (int nth = 0; nth < s.kept; nth++) {
      uint8_t climb = h.climbs[s.from + nth];
      if (isActivity(climb)) continue;
      char grade[8];
      exportClimbGrade(climb, grade, sizeof(grade));
      // Preserve the session date column. Only the journal has exact dates
      // for multi-day sessions. Leave unknown dates blank.
      char activity[16];
      bool known = (i == h.open || canReopen(h,i)) && nth >= h.journal.first;
      exportDate(known ? h.activityDates[nth] : s.extra ? 0 : s.start,activity,sizeof(activity));
      int wrote = snprintf(line, sizeof(line), "climb,%s,%d,%s,%s,%d,%s\n", date, climbIsSend(climb) ? 1 : 0,
                           climbIsRope(climb) ? "rope" : "boulder", grade, i+1, activity);
      ++climbs;
      if (wrote > 0 && wrote < (int)sizeof(line)) {
        write(line, (size_t)wrote, ctx);
      }
    }
  }
  return climbs;
}

// The USB port the trace uses. Start it here so a dump still goes out when
// the trace is compiled out, then write each line.
inline void exportSerialWrite(const char *bytes, size_t n, void *ctx) {
  if (Serial.write((const uint8_t *)bytes, n) != n) *static_cast<bool *>(ctx) = false;
}

inline int exportToSerial(const History &h) {
  static bool started = false;
  if (!started) {
    Serial.setTxBufferSize(1024);
    Serial.begin(115200);
    started = true;
  }
  bool ok = true;
  int count = exportHistory(h, exportSerialWrite, &ok);
  return ok ? count : -2;
}
