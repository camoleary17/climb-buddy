#pragma once

// Climb days in today's Monday week. A climb day is the date a session
// started, and a later day the same session merely runs through is not one.
// Two sessions on one date still count once. mondayOf is the Monday the
// streak and the rest days already use. The target on the scene is
// kWeekClimbDays.

#include "history.h"
#include "pet.h"

const int kWeekClimbDays = 3;

struct WeekClimb {
  int count;
  // Bit 0 is Monday, through bit 6 on Sunday.
  uint8_t days;
};

inline WeekClimb weekClimbCount(const History &h, int today) {
  WeekClimb week = {};
  if (today == 0) {
    return week;
  }
  int monday = mondayOf(today);
  for (int i = 0; i < h.count; i++) {
    int day = daysBetween(monday, ymdSince2020(h.sessions[i].start));
    if (day < 0 || day > 6) {
      continue;
    }
    week.days = (uint8_t)(week.days | (uint8_t)(1u << day));
  }
  for (int day = 0; day < 7; day++) {
    if ((week.days & (uint8_t)(1u << day)) != 0) {
      week.count += 1;
    }
  }
  return week;
}
