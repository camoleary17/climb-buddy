#pragma once

// The last 30 sessions, appended to the pet save. One blob, so a power cut
// keeps the pet and the history together. A version 2 pet loads with an empty
// history. History version 1 stored each session in 8 bytes. Version 2 stores
// 10, with a mark after the hardest rope grade. Version 1 unpacks with mark 0,
// which is not a midnight minute. Any other history version drops the history
// and leaves the pet alone.

#include <string.h>

#include "grades.h"
#include "calendar.h"

const int kHistBytes = 640;
const int kHistSessions = 30;
const uint8_t kHistVersion1 = 1;
const uint8_t kHistVersion = 2;
const uint8_t kGradeUnset = 0xFF;
const uint8_t kNoSession = 0xFF;
// Bit 15 is an outdoor session. Bit 14 means bits 0-10 are the minute of the
// day, 0 through 1439. Bits 11-13 stay 0. Minute 0 counts only when bit 14 is set.
const uint16_t kHistOutdoor = 1u << 15;
const uint16_t kHistMinuteValid = 1u << 14;
const uint16_t kHistMinuteMask = 0x7FFu;

struct HistSession {
  uint16_t start;
  uint8_t extra;
  uint8_t attempts;
  uint8_t sends;
  uint8_t hardBoulder;
  uint8_t hardRope;
  uint16_t mark;
  uint8_t kept;
  uint16_t from;
};

struct History {
  uint8_t rope;
  uint8_t lastBoulder;
  uint8_t lastRope;
  uint8_t count;
  uint8_t open;
  HistSession sessions[kHistSessions];
  uint8_t climbs[kHistBytes];
  int climbCount;
};

extern History history;
extern History undoHistory;

inline void historyClear(History &h) {
  memset(&h, 0, sizeof(h));
  h.lastBoulder = kGradeUnset;
  h.lastRope = kGradeUnset;
  h.open = kNoSession;
  for (int i = 0; i < kHistSessions; i++) {
    h.sessions[i].hardBoulder = kGradeUnset;
    h.sessions[i].hardRope = kGradeUnset;
  }
}

inline int historyUsed(const History &h) {
  return 6 + 10 * h.count + h.climbCount;
}

inline uint16_t historyKeptMark(uint16_t mark) {
  return (uint16_t)(mark & (kHistOutdoor | kHistMinuteValid | kHistMinuteMask));
}

inline void historyPack(const History &h, uint8_t *out) {
  memset(out, 0, kHistBytes);
  out[0] = kHistVersion;
  out[1] = h.rope;
  out[2] = h.lastBoulder;
  out[3] = h.lastRope;
  out[4] = h.count;
  out[5] = h.open;
  int at = 6;
  for (int i = 0; i < h.count; i++) {
    const HistSession &s = h.sessions[i];
    if (at + 10 + s.kept > kHistBytes) {
      out[4] = (uint8_t)i;
      out[5] = kNoSession;
      return;
    }
    uint16_t mark = historyKeptMark(s.mark);
    out[at++] = (uint8_t)s.start;
    out[at++] = (uint8_t)(s.start >> 8);
    out[at++] = s.extra;
    out[at++] = s.attempts;
    out[at++] = s.sends;
    out[at++] = s.kept;
    out[at++] = s.hardBoulder;
    out[at++] = s.hardRope;
    out[at++] = (uint8_t)mark;
    out[at++] = (uint8_t)(mark >> 8);
    if (s.kept) {
      memcpy(out + at, h.climbs + s.from, s.kept);
      at += s.kept;
    }
  }
}

inline void historyUnpack(History &h, const uint8_t *in) {
  historyClear(h);
  if (in[0] != kHistVersion1 && in[0] != kHistVersion) {
    return;
  }
  const int record = in[0] == kHistVersion1 ? 8 : 10;
  h.rope = in[1] ? 1 : 0;
  h.lastBoulder = in[2];
  h.lastRope = in[3];
  int count = in[4];
  int open = in[5];
  if (count < 0 || count > kHistSessions) {
    historyClear(h);
    return;
  }
  int at = 6;
  int pool = 0;
  for (int i = 0; i < count; i++) {
    if (at + record > kHistBytes) {
      historyClear(h);
      return;
    }
    HistSession &s = h.sessions[i];
    s.start = (uint16_t)(in[at] | (in[at + 1] << 8));
    s.extra = in[at + 2];
    s.attempts = in[at + 3];
    s.sends = in[at + 4];
    s.kept = in[at + 5];
    s.hardBoulder = in[at + 6];
    s.hardRope = in[at + 7];
    s.mark = record == 10 ? historyKeptMark((uint16_t)(in[at + 8] | (in[at + 9] << 8))) : 0;
    at += record;
    if (at + s.kept > kHistBytes) {
      historyClear(h);
      return;
    }
    s.from = (uint16_t)pool;
    if (s.kept) {
      memcpy(h.climbs + pool, in + at, s.kept);
      pool += s.kept;
      at += s.kept;
    }
  }
  h.count = (uint8_t)count;
  h.climbCount = pool;
  h.open = (open < count) ? (uint8_t)open : kNoSession;
}

inline bool historySame(const History &a, const History &b) {
  uint8_t left[kHistBytes];
  uint8_t right[kHistBytes];
  historyPack(a, left);
  historyPack(b, right);
  return memcmp(left, right, kHistBytes) == 0;
}

inline void historyDropClimbs(History &h, int index, int n) {
  HistSession &s = h.sessions[index];
  if (n > s.kept) {
    n = s.kept;
  }
  int from = s.from;
  memmove(h.climbs + from, h.climbs + from + n, h.climbCount - from - n);
  s.kept = (uint8_t)(s.kept - n);
  h.climbCount -= n;
  for (int i = index + 1; i < h.count; i++) {
    h.sessions[i].from = (uint16_t)(h.sessions[i].from - n);
  }
}

inline void historyDropOldest(History &h) {
  if (h.count == 0) {
    return;
  }
  historyDropClimbs(h, 0, h.sessions[0].kept);
  memmove(&h.sessions[0], &h.sessions[1], (h.count - 1) * sizeof(HistSession));
  h.count--;
  if (h.open == 0) {
    h.open = kNoSession;
  } else if (h.open != kNoSession) {
    h.open--;
  }
}

inline void historyMakeRoom(History &h, int climbs) {
  while (h.count > 0 && historyUsed(h) + climbs > kHistBytes) {
    if (h.count == 1) {
      if (h.sessions[0].kept == 0) {
        break;
      }
      historyDropClimbs(h, 0, 1);
    } else {
      historyDropOldest(h);
    }
  }
}

inline uint8_t *historyClimb(History &h, int session, int nth) {
  return h.climbs + h.sessions[session].from + nth;
}

inline void historyRetough(History &h, int index) {
  HistSession &s = h.sessions[index];
  s.hardBoulder = kGradeUnset;
  s.hardRope = kGradeUnset;
  for (int i = 0; i < s.kept; i++) {
    uint8_t climb = h.climbs[s.from + i];
    if (!climbIsSend(climb) || climbSkipped(climb)) {
      continue;
    }
    uint8_t &hard = climbIsRope(climb) ? s.hardRope : s.hardBoulder;
    int grade = climbIndex(climb);
    if (hard == kGradeUnset || grade > hard) {
      hard = (uint8_t)grade;
    }
  }
}

inline void historyNoteDay(History &h, int today) {
  if (h.open == kNoSession || today == 0) {
    return;
  }
  HistSession &s = h.sessions[h.open];
  int start = ymdSince2020(s.start);
  if (today > start) {
    int span = daysBetween(start, today);
    if (span > s.extra) {
      s.extra = (uint8_t)(span > 255 ? 255 : span);
    }
  }
}

// The sketch copies the RTC into these. A new session keeps that minute.
extern int clockHour;
extern int clockMinute;

inline void historyAdd(History &h, bool send, bool rope, int index, int today) {
  h.rope = rope ? 1 : 0;
  if (index != kGradeSkip) {
    (rope ? h.lastRope : h.lastBoulder) = (uint8_t)index;
  }
  if (h.open == kNoSession) {
    if (h.count >= kHistSessions) {
      historyDropOldest(h);
    }
    historyMakeRoom(h, 11);
    if (h.count >= kHistSessions || historyUsed(h) + 10 > kHistBytes) {
      return;
    }
    h.open = h.count;
    HistSession &born = h.sessions[h.count++];
    born = {};
    born.start = today == 0 ? 0 : (uint16_t)daysSince2020(today);
    born.hardBoulder = kGradeUnset;
    born.hardRope = kGradeUnset;
    born.from = (uint16_t)h.climbCount;
    // born.mark is 0 here. Bit 14 makes bits 0-10 the minute it began.
    // Minute 0 is midnight only once that bit is set. Outdoor stays clear.
    int minute = clockHour * 60 + clockMinute;
    if (minute < 0) {
      minute = 0;
    }
    if (minute > 1439) {
      minute = 1439;
    }
    born.mark = (uint16_t)(kHistMinuteValid + minute);
  }
  historyNoteDay(h, today);
  HistSession &s = h.sessions[h.open];
  if (send) {
    if (s.sends < 255) {
      s.sends++;
    }
  } else if (s.attempts < 255) {
    s.attempts++;
  }
  if (send && index != kGradeSkip) {
    uint8_t &hard = rope ? s.hardRope : s.hardBoulder;
    if (hard == kGradeUnset || index > hard) {
      hard = (uint8_t)index;
    }
  }
  historyMakeRoom(h, 1);
  if (s.kept < 255 && historyUsed(h) + 1 <= kHistBytes) {
    h.climbs[h.climbCount++] = packClimb(send, rope, index);
    s.kept++;
  }
}

inline void historyDropLast(History &h, int index) {
  HistSession &s = h.sessions[index];
  if (s.kept == 0) {
    return;
  }
  int last = s.from + s.kept - 1;
  memmove(h.climbs + last, h.climbs + last + 1, h.climbCount - last - 1);
  s.kept--;
  h.climbCount--;
  for (int i = index + 1; i < h.count; i++) {
    h.sessions[i].from--;
  }
}

inline void historyUndo(History &h) {
  if (h.open == kNoSession) {
    return;
  }
  HistSession &s = h.sessions[h.open];
  if (s.kept > 0) {
    uint8_t climb = h.climbs[s.from + s.kept - 1];
    historyDropLast(h, h.open);
    if (climbIsSend(climb)) {
      if (s.sends > 0) {
        s.sends--;
      }
    } else if (s.attempts > 0) {
      s.attempts--;
    }
    historyRetough(h, h.open);
  }
  if (s.attempts == 0 && s.sends == 0) {
    h.count--;
    h.open = kNoSession;
    h.climbCount = s.from;
  }
}

inline void historyClose(History &h) {
  if (h.open == kNoSession) {
    return;
  }
  HistSession &s = h.sessions[h.open];
  if (s.attempts == 0 && s.sends == 0) {
    historyUndo(h);
    return;
  }
  h.open = kNoSession;
}

// Flips outdoor on the open session. Minute bits stay. A closed session, and
// no session, stay as they are.
inline bool historyFlipOutdoor(History &h) {
  if (h.open >= h.count) {
    return false;
  }
  HistSession &s = h.sessions[h.open];
  s.mark = (uint16_t)(historyKeptMark(s.mark) ^ kHistOutdoor);
  return true;
}

// Row 0 is the open session when there is one, then closed sessions newest first.
inline int historyRows(const History &h) { return h.count; }

inline int historySessionAt(const History &h, int row) {
  if (row < 0 || row >= h.count) {
    return -1;
  }
  if (h.open != kNoSession) {
    if (row == 0) {
      return h.open;
    }
    row--;
  }
  int newest = h.count - 1;
  if (h.open != kNoSession && newest == h.open) {
    newest--;
  }
  return newest - row;
}

// Attempts at this grade since its newest send, or since any other grade.
// Retained climbs only, newest first: row 0, then the rest, and within a
// session from the last kept byte backward. A skip does not count and does
// not stop the walk. A send of this grade, or any other grade, stops it.
// Dropped sessions are already gone.
inline int historySameTries(const History &h, bool rope, int index) {
  if (index == kGradeSkip) {
    return 0;
  }
  int tries = 0;
  for (int row = 0; row < historyRows(h); row++) {
    int session = historySessionAt(h, row);
    if (session < 0) {
      break;
    }
    const HistSession &s = h.sessions[session];
    for (int i = (int)s.kept - 1; i >= 0; i--) {
      uint8_t climb = h.climbs[s.from + i];
      if (climbSkipped(climb)) {
        continue;
      }
      if (climbIsRope(climb) != rope || climbIndex(climb) != index || climbIsSend(climb)) {
        return tries;
      }
      tries++;
    }
  }
  return tries;
}
