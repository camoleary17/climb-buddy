#pragma once

#include "history.h"

struct HistoryLine {
  char date[12];
  char best[16];
  bool now;
  bool both;
};

void fillHistoryRow(HistoryLine &line, const History &h, int session) {
  const HistSession &s = h.sessions[session];
  if (session == h.open) {
    snprintf(line.date, sizeof(line.date), "NOW");
    line.now = true;
  } else {
    int y, m, d;
    unpackYmd(ymdSince2020(s.start), y, m, d);
    snprintf(line.date, sizeof(line.date), s.extra ? "%s %d+" : "%s %d", monthName(m), d);
    line.now = false;
  }
  line.both = s.hardBoulder != kGradeUnset && s.hardRope != kGradeUnset;
  if (line.both) {
    char boulder[8], rope[8];
    boulderName(s.hardBoulder, boulder, sizeof(boulder));
    ropeName(s.hardRope, rope, sizeof(rope));
    snprintf(line.best, sizeof(line.best), "%s %s", boulder, rope);
  } else if (s.hardRope != kGradeUnset) {
    ropeName(s.hardRope, line.best, sizeof(line.best));
  } else if (s.hardBoulder != kGradeUnset) {
    boulderName(s.hardBoulder, line.best, sizeof(line.best));
  } else {
    snprintf(line.best, sizeof(line.best), "--");
  }
}
