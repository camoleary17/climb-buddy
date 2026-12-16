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
