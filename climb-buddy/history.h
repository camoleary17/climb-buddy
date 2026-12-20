#pragma once

// The last 30 sessions, appended to the pet save. One blob, so a power cut
// keeps the pet and the history together. A version 2 pet loads with an empty
// history.

#include <string.h>

#include "grades.h"
#include "calendar.h"
#include "pet.h"
#include "training.h"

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

// The open log is replayable from its starting pet. Older firmware did
// not record dates per entry, so its existing rows remain read-only.
struct Journal {
  Pet initial;
  uint16_t dates[255];
  uint8_t first;
  uint8_t rope, boulderGrade, ropeGrade;
  // Uses a formerly zero padding byte in version 4. Only the newest
  // session can be reopened, until another entry needs the journal.
  uint8_t reopenable;
};
static_assert(sizeof(Journal) == 632, "journal storage changed");

// Newest first. Entry numbers only refer to the current replay journal.
// Closed workouts keep their own dates and scores after session eviction.
struct WorkoutLog {
  static constexpr int capacity = 30;
  static constexpr uint8_t archived = 255;
  uint32_t count;
  WorkoutRecord rows[capacity];

  void add(WorkoutRecord record) {
    if (count < capacity) ++count;
    memmove(rows+1,rows,(count-1)*sizeof(*rows));
    rows[0] = record;
  }
  void archive() {
    for (unsigned i=0; i<count; ++i) rows[i].entry = archived;
  }
  void edit(int entry, int replacement) {
    unsigned kept = 0;
    for (unsigned i=0; i<count; ++i) {
      WorkoutRecord row = rows[i];
      if (row.entry == entry && replacement != 41) continue;
      if (replacement < 0 && row.entry != archived && row.entry > entry) --row.entry;
      rows[kept++] = row;
    }
    if (kept < count) rows[kept] = {};
    count = kept;
  }
  bool valid() const {
    if (count > capacity) return false;
    for (unsigned i=0; i<count; ++i) {
      const WorkoutRecord &r = rows[i];
      if (r.protocol > Protocol::Arc || r.minute >= 1440 || !r.sets || r.sets>10 ||
          !r.reps || r.reps>60) return false;
      Workout plan;
      plan.usePlan(r);
      if (!plan.valid() || (!plan.circuit() && plan.totalSeconds()!=int(r.seconds))) return false;
    }
    return true;
  }
};
static_assert(sizeof(WorkoutLog)==484, "Workout log layout changed");

struct History {
  WorkoutLog workouts;
  Journal journal;
  // Display dates may differ from the days used to replay rewards after
  // correcting the clock with KEEP DATES. Only the current journal needs them.
  uint16_t activityDates[255];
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
  return memcmp(left, right, kHistBytes) == 0 &&
         memcmp(&a.workouts, &b.workouts, sizeof(WorkoutLog)) == 0 &&
         memcmp(&a.journal, &b.journal, sizeof(Journal)) == 0 &&
         memcmp(a.activityDates, b.activityDates, sizeof(a.activityDates)) == 0;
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

// Grades 40..43 are outside both scales. They encode the four activities.
inline bool isActivity(uint8_t item) { return item >= 40 && item <= 43; }
inline LogKind entryKind(uint8_t item) {
  if (isActivity(item)) return (LogKind)((int)LogKind::WarmUp + item - 40);
  return climbIsSend(item) ? LogKind::Send : LogKind::Attempt;
}

inline int openEntries(const History &h) {
  return h.open == kNoSession ? 0 : h.sessions[h.open].kept;
}

inline void historyClose(History &h) {
  h.journal.reopenable = openEntries(h) > h.journal.first;
  h.open = kNoSession;
}

inline bool canReopen(const History &h, int index) {
  return h.open == kNoSession && index >= 0 && index == h.count - 1 &&
         h.journal.reopenable == 1 && h.sessions[index].kept > h.journal.first;
}

// Only restore session counters. The saved pet already received the rewards.
inline bool reopenLatest(History &h, Pet &p, int index) {
  if (!canReopen(h, index)) return false;
  const HistSession &s = h.sessions[index];
  p.session = h.journal.initial.session;
  for (int i = h.journal.first; i < s.kept; ++i) {
    switch (entryKind(h.climbs[s.from+i])) {
      case LogKind::Attempt: ++p.session.attempts; break;
      case LogKind::Send: ++p.session.sends; break;
      case LogKind::WarmUp: ++p.session.warm; break;
      case LogKind::Training: ++p.session.train; break;
      case LogKind::Endurance: ++p.session.endure; break;
      case LogKind::Rest: ++p.session.rest; break;
    }
  }
  h.open = index;
  h.journal.reopenable = 0;
  return true;
}

inline void countEntry(History &h, HistSession &s, uint8_t item) {
  if (isActivity(item)) return;
  bool rope = climbIsRope(item);
  h.rope = rope;
  if (climbIsSend(item)) ++s.sends;
  else ++s.attempts;
  if (climbSkipped(item)) return;
  uint8_t grade = climbIndex(item);
  (rope ? h.lastRope : h.lastBoulder) = grade;
  uint8_t &hard = rope ? s.hardRope : s.hardBoulder;
  if (climbIsSend(item) && (hard == kGradeUnset || grade > hard)) hard = grade;
}

inline void updateActivityRange(History &h) {
  int n = openEntries(h);
  if (!n) return;
  for (unsigned i=0; i<h.workouts.count; ++i) {
    WorkoutRecord &r = h.workouts.rows[i];
    if (r.entry < n) r.day = h.activityDates[r.entry];
  }
  HistSession &s = h.sessions[h.open];
  // Migrated entries have no individual dates. Preserve their original range.
  int first = h.journal.first;
  int lo = first ? s.start : h.activityDates[0];
  int hi = first ? s.start + s.extra : lo;
  for (int i = first; i < n; ++i) {
    lo = std::min(lo, (int)h.activityDates[i]);
    hi = std::max(hi, (int)h.activityDates[i]);
  }
  s.start = lo;
  s.extra = std::min(255, hi - lo);
}

extern int clockHour, clockMinute;
inline void historyAdd(History &h, const Pet &before, uint8_t item) {
  if (h.open == kNoSession) {
    h.workouts.archive();
    h.journal = {};
    memset(h.activityDates, 0, sizeof(h.activityDates));
    if (h.count == kHistSessions) historyDropOldest(h);
    historyMakeRoom(h, 11);
    h.open = h.count++;
    HistSession &born = h.sessions[h.open];
    born = {};
    born.mark = kHistMinuteValid | (clockHour*60 + clockMinute);
    born.start = daysSince2020(before.progress.ymd);
    born.hardBoulder = born.hardRope = kGradeUnset;
    born.from = h.climbCount;
  }
  // Eviction shifts the open session. Take its reference only after reserving.
  historyMakeRoom(h, 1);
  HistSession &s = h.sessions[h.open];
  Journal &j = h.journal;
  if (s.kept == j.first) {
    j.initial = before;
    j.rope = h.rope;
    j.boulderGrade = h.lastBoulder;
    j.ropeGrade = h.lastRope;
  }
  h.activityDates[s.kept] = daysSince2020(before.progress.ymd);
  j.dates[s.kept] = h.activityDates[s.kept];
  ++s.kept;
  updateActivityRange(h);
  h.climbs[h.climbCount++] = item;
  countEntry(h, s, item);
}

// Reapply in chronological order so capped rewards, energy, streaks and
// overnight changes are identical to logging the corrected entries originally.
inline bool reviseEntry(History &h, Pet &p, int index, int replacement) {
  Journal &j = h.journal;
  if (index < j.first || index >= openEntries(h)) return false;
  h.workouts.edit(index,replacement);
  HistSession &s = h.sessions[h.open];
  auto entries = h.climbs + s.from;
  if (replacement < 0) {
    int move = s.kept - index - 1;
    memmove(entries + index, entries + index + 1, move);
    memmove(j.dates + index, j.dates + index + 1, move * sizeof(uint16_t));
    memmove(h.activityDates + index, h.activityDates + index + 1, move * sizeof(uint16_t));
    h.activityDates[s.kept-1] = 0;
    --h.climbCount;
    j.dates[--s.kept] = 0;
  } else {
    entries[index] = replacement;
  }
  int today = p.progress.ymd;
  p = j.initial;
  s.sends = s.attempts = 0;
  s.hardBoulder = s.hardRope = kGradeUnset;
  for (int i = 0; i < j.first; ++i) countEntry(h, s, entries[i]);
  h.rope = j.rope;
  h.lastBoulder = j.boulderGrade;
  h.lastRope = j.ropeGrade;
  for (int i = j.first; i < s.kept; ++i) {
    int day = ymdSince2020(j.dates[i]);
    rollToToday(p, day);
    applyLog(p, entryKind(entries[i]), day);
    countEntry(h, s, entries[i]);
  }
  rollToToday(p, today);
  if (!s.kept) {
    --h.count;
    h.open = kNoSession;
    h.journal = {};
  } else updateActivityRange(h);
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

inline bool historyFlipOutdoor(History &h) {
  if (h.open >= h.count) {
    return false;
  }
  HistSession &s = h.sessions[h.open];
  s.mark = (uint16_t)(historyKeptMark(s.mark) ^ kHistOutdoor);
  return true;
}

// Row 0 is the open session when there is one, then closed sessions newest first.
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
      if (isActivity(climb) || climbSkipped(climb)) {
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
