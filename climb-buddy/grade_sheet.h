#pragma once

#include "grades.h"

// Both scales use double-size lettering. Rope grades need the wider cells.
inline int gradesPerPage(bool rope) { return rope ? 6 : 8; }
inline Rect gradeBox(bool rope, int slot) {
  int columns = gradesPerPage(rope) / 2;
  int pitch = rope ? 104 : 75;
  return {(rope ? 7 : 12) + slot % columns * pitch, 100 + slot / columns * 47, pitch - 6, 40};
}
