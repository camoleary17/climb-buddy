#pragma once

// The hardest boulder and the hardest rope still in the sessions history
// holds. hardBoulder and hardRope live on each session, so the line is their
// max. Nothing is stored: historyDropOldest can lower it. kGradeUnset is not
// a grade, and an attempt never sets one.

#include "history.h"

struct PersonalBest {
  int boulder;
  int rope;
};

inline PersonalBest personalBest(const History &h) {
  PersonalBest best = {-1, -1};
  int n = h.count;
  if (n < 0) {
    n = 0;
  }
  if (n > kHistSessions) {
    n = kHistSessions;
  }
  for (int i = 0; i < n; i++) {
    int boulder = h.sessions[i].hardBoulder;
    int rope = h.sessions[i].hardRope;
    if (boulder != kGradeUnset && boulder < kBoulderCount && boulder > best.boulder) {
      best.boulder = boulder;
    }
    if (rope != kGradeUnset && rope < kRopeCount && rope > best.rope) {
      best.rope = rope;
    }
  }
  return best;
}

// A send of index beats the record for that discipline in h. Ask with the
// history from before historyAdd, which stores the hard grade. A skip, or an
// index outside the list, is not a grade. The record is -1 when that
// discipline has no best yet, so any real grade beats it.
inline bool beatsPersonalBest(const History &h, bool rope, int index) {
  if (index == kGradeSkip || index < 0 || index >= gradeCount(rope)) {
    return false;
  }
  PersonalBest best = personalBest(h);
  return index > (rope ? best.rope : best.boulder);
}
