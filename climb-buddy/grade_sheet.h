#pragma once

// The grade sheet. The title, the Boulder/Rope toggle, and Skip stay put.
// The grade grid scrolls under them, three rows at a time.

#include "grades.h"

const int kGradeCols = 4;
const int kGradeW = 62;
const int kGradeH = 38;
const int kGradePitch = 42;
const int kGradeViewH = kGradePitch * 3;
const int kGradeLeft = 30;

inline int gradeRows(bool rope) { return (gradeCount(rope) + kGradeCols - 1) / kGradeCols; }
inline int gradeContentH(bool rope) { return gradeRows(rope) * kGradePitch; }
inline int gradeScrollMax(bool rope) { return gradeContentH(rope) - kGradeViewH; }

inline int gradeScrollFor(bool rope, int index) {
  if (index < 0) {
    return 0;
  }
  int row = index / kGradeCols;
  int scroll = row * kGradePitch - kGradePitch;
  int limit = gradeScrollMax(rope);
  if (scroll < 0) {
    scroll = 0;
  }
  if (scroll > limit) {
    scroll = limit;
  }
  return scroll;
}

Rect gradeWindowRect() {
  return {kPanelX + kPanelSlice, kTileTop, kPanelW - 2 * kPanelSlice, kGradeViewH};
}

Rect gradeRect(int index, int scroll) {
  int col = index % kGradeCols;
  int row = index / kGradeCols;
  return {kGradeLeft + col * (kGradeW + kTileGap), kTileTop + row * kGradePitch - scroll, kGradeW, kGradeH};
}

Rect gradeToggleRect(bool rope) {
  int ropeW = labelledWidth("ROPE");
  int boulderW = 80;
  int right = kPanelX + kPanelW - kPanelSlice - kTileGap;
  int y = kPanelY + kPanelSlice;
  if (rope) {
    return {right - ropeW, y, ropeW, kSheetChipH};
  }
  return {right - ropeW - kTileGap - boulderW, y, boulderW, kSheetChipH};
}

Rect gradeToggleHit(bool rope) { return chipTouchRect(gradeToggleRect(rope)); }

int gradeAt(int x, int y, bool rope, int scroll) {
  Rect window = gradeWindowRect();
  for (int i = 0; i < gradeCount(rope); i++) {
    Rect r = gradeRect(i, scroll);
    if (!rectEmpty(clipRect(r, window)) && inRect(r, x, y)) {
      return i;
    }
  }
  return -1;
}

struct GradeSheet {
  bool send;
  bool rope;
  int scroll;
  int selected;
  int down; // -1 none, -2 boulder, -3 rope, else the grade index
};

bool sameGradeSheet(const GradeSheet &a, const GradeSheet &b) {
  return a.send == b.send && a.rope == b.rope && a.scroll == b.scroll && a.selected == b.selected && a.down == b.down;
}

void drawGrade(M5Canvas &canvas, int theme, const GradeSheet &sheet) {
  drawSheetTitle(canvas, theme, sheet.send ? "SEND" : "ATTEMPT");
  for (int rope = 0; rope < 2; rope++) {
    Rect r = gradeToggleRect(rope != 0);
    bool on = sheet.rope == (rope != 0);
    uint16_t ink = on ? kName : kPaper;
    if (!on) {
      drawRockButton(canvas, theme, r.x, r.y, r.w, r.h, rope ? "ROPE" : "BOULDER", false, ink);
      canvas.fillRect(r.x, r.y, r.w, r.h, scale565(themeFill(theme), 1, 2));
      drawFrame(canvas, theme, false, r.x, r.y, r.w, r.h);
      drawCenteredText(canvas, r.x + kBtnSlice, r.y + kBtnSlice, r.w - 2 * kBtnSlice, r.h - 2 * kBtnSlice, rope ? "ROPE" : "BOULDER", 1, ink);
    } else {
      drawRockButton(canvas, theme, r.x, r.y, r.w, r.h, rope ? "ROPE" : "BOULDER", sheet.down == (rope ? -3 : -2), kName);
    }
  }
  int32_t cx, cy, cw, ch;
  canvas.getClipRect(&cx, &cy, &cw, &ch);
  Rect window = gradeWindowRect();
  canvas.setClipRect(window.x, window.y, window.w, window.h);
  char name[8];
  for (int i = 0; i < gradeCount(sheet.rope); i++) {
    Rect r = gradeRect(i, sheet.scroll);
    if (rectEmpty(clipRect(r, window))) {
      continue;
    }
    gradeName(sheet.rope, i, name, sizeof(name));
    bool picked = i == sheet.selected;
    drawRockButton(canvas, theme, r.x, r.y, r.w, r.h, name, sheet.down == i, picked ? kName : 0);
  }
  drawScrollBar(canvas, theme, 291, 66, kGradeViewH - 8, sheet.scroll, gradeScrollMax(sheet.rope), kGradeViewH, gradeContentH(sheet.rope));
  canvas.setClipRect(cx, cy, cw, ch);
}
