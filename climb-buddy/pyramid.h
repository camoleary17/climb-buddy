#pragma once

// Sends per grade in the climb bytes history still holds. Each byte is one
// climb in a retained session (at most the sessions the history keeps). A
// climb byte has no day of its own, so the tally is not a window of days.
// Attempts are not sends, and a skipped grade is not a bucket.

#include "history.h"

extern History history;

struct GradeSends {
  int boulder[kBoulderCount];
  int rope[kRopeCount];
};

inline void countGradeSends(const History &h, GradeSends &out) {
  memset(&out, 0, sizeof(out));
  int sessions = h.count;
  if (sessions > kHistSessions) {
    sessions = kHistSessions;
  }
  if (sessions < 0) {
    sessions = 0;
  }
  for (int s = 0; s < sessions; s++) {
    const HistSession &session = h.sessions[s];
    for (int i = 0; i < session.kept; i++) {
      int at = (int)session.from + i;
      if (at < 0 || at >= h.climbCount || at >= kHistBytes) {
        break;
      }
      uint8_t climb = h.climbs[at];
      if (!climbIsSend(climb) || climbSkipped(climb)) {
        continue;
      }
      int index = climbIndex(climb);
      if (climbIsRope(climb)) {
        if (index < kRopeCount) {
          out.rope[index]++;
        }
      } else if (index < kBoulderCount) {
        out.boulder[index]++;
      }
    }
  }
}

inline int pyramidFilled(const GradeSends &sends) {
  int n = 0;
  for (int i = 0; i < kBoulderCount; i++) {
    n += sends.boulder[i] > 0;
  }
  for (int i = 0; i < kRopeCount; i++) {
    n += sends.rope[i] > 0;
  }
  return n;
}

// nth filled grade in sheet order: boulder VB..V17, then rope 5.0..5.15d.
inline bool pyramidGrade(const GradeSends &sends, int nth, char *name, size_t nameN, int &count) {
  int seen = 0;
  for (int rope = 0; rope < 2; rope++) {
    int limit = rope ? kRopeCount : kBoulderCount;
    const int *bucket = rope ? sends.rope : sends.boulder;
    for (int i = 0; i < limit; i++) {
      if (bucket[i] <= 0) {
        continue;
      }
      if (seen == nth) {
        gradeName(rope != 0, i, name, nameN);
        count = bucket[i];
        return true;
      }
      seen++;
    }
  }
  return false;
}
