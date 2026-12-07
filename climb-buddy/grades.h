#pragma once

// Boulder VB..V17 and rope 5.0..5.15d. A climb is one byte: bit 7 is a send,
// bit 6 is rope, and bits 0-5 are the grade index. 63 means the grade was skipped.

#include <stdio.h>

const int kGradeSkip = 63;
const int kBoulderCount = 19;
const int kRopeCount = 34;

inline int gradeCount(bool rope) { return rope ? kRopeCount : kBoulderCount; }

inline uint8_t packClimb(bool send, bool rope, int index) {
  return (uint8_t)((send ? 0x80 : 0) | (rope ? 0x40 : 0) | (index & 0x3F));
}

inline bool climbIsSend(uint8_t climb) { return (climb & 0x80) != 0; }
inline bool climbIsRope(uint8_t climb) { return (climb & 0x40) != 0; }
inline int climbIndex(uint8_t climb) { return climb & 0x3F; }
inline bool climbSkipped(uint8_t climb) { return climbIndex(climb) == kGradeSkip; }

// Index 0 is VB, then V0 at 1 through V17 at 18.
inline void boulderName(int index, char *buf, size_t n) {
  if (index <= 0) {
    snprintf(buf, n, "VB");
  } else {
    snprintf(buf, n, "V%d", index - 1);
  }
}

// Index 0 is 5.0. 5.10a starts at 10. 5.15d is 33.
inline void ropeName(int index, char *buf, size_t n) {
  if (index < 10) {
    snprintf(buf, n, "5.%d", index);
    return;
  }
  int letter = (index - 10) % 4;
  int number = 10 + (index - 10) / 4;
  snprintf(buf, n, "5.%d%c", number, 'a' + letter);
}

inline void gradeName(bool rope, int index, char *buf, size_t n) {
  if (rope) {
    ropeName(index, buf, n);
  } else {
    boulderName(index, buf, n);
  }
}
