#pragma once

// Life stages. A climber grows by logged days. The day's first log that
// protects the day counts it, so a rest counts only while the week still has
// a rest day. More logs that day add nothing, and a day without one takes
// nothing away. A stage once reached is kept. pet.h includes this after the
// structs it uses.

#include "stages.h"

inline void growOnLog(Growth &g, bool firstToday) {
  if (!firstToday) {
    return;
  }
  g.loggedDays += 1;
  int reached = stageFor(g.loggedDays);
  if (reached > g.stage) {
    g.stage = reached;
  }
}
