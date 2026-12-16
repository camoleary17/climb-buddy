#pragma once

// The history list and one session. Two rows show. The rest scroll.

#include "history.h"

const int kHistRowH = 60;
const int kHistRowPitch = 64;
const int kHistVisible = 2;
const int kHistRight = 280;
const int kHistCountGap = 8;
const int kHistSlots = kHistVisible + 1;
const int kDetailPitch = 15;
const int kDetailTop = 66;
const int kDetailView = 124;
const int kDetailVisible = 8;
const int kDetailSlots = kDetailVisible + 1;

// How many lines the open detail built. The drag clamp reads it.
extern int detailTotal;

Rect historyWindowRect() {
  return {kPanelX + kPanelSlice, kTileTop, kPanelW - 2 * kPanelSlice, kHistVisible * kHistRowPitch};
}

int historyScrollMax(int rows) {
  int extra = rows - kHistVisible;
  return extra > 0 ? extra * kHistRowPitch : 0;
}

Rect historyRowRect(int row, int scroll) {
  return {30, kTileTop + row * kHistRowPitch - scroll, 260, kHistRowH};
}

int historyRowAt(int x, int y, int rows, int scroll) {
  Rect window = historyWindowRect();
  for (int i = 0; i < rows; i++) {
    Rect r = historyRowRect(i, scroll);
    if (!rectEmpty(clipRect(r, window)) && inRect(r, x, y)) {
      return i;
    }
  }
  return -1;
}

struct HistoryLine {
  char date[12];
  char attempts[8];
  char sends[8];
  char best[16];
  bool now;
  bool both;
};

struct HistorySheet {
  int rows;
  int scroll;
  int down;
  char page[12];
  HistoryLine lines[kHistSlots];
};

struct DetailLine {
  char label[12];
  char value[8];
  bool gold;
  int x;
};

struct DetailSheet {
  char title[12];
  char span[16];
  bool backDown;
  int scroll;
  int total;
  int lines;
  DetailLine line[kDetailSlots];
};

int detailScrollMax(int lines) {
  int need = lines * kDetailPitch;
  return need > kDetailView ? need - kDetailView : 0;
}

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
  snprintf(line.attempts, sizeof(line.attempts), "%dA", s.attempts);
  snprintf(line.sends, sizeof(line.sends), "%dS", s.sends);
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

struct GradeTally {
  uint8_t grade;
  uint8_t count;
};

void fillDetail(DetailSheet &sheet, const History &h, int session) {
  bool back = sheet.backDown;
  int want = sheet.scroll;
  sheet = {};
  sheet.backDown = back;
  if (session < 0 || session >= h.count) {
    detailTotal = 0;
    return;
  }
  const HistSession &s = h.sessions[session];
  int y, m, d;
  unpackYmd(ymdSince2020(s.start), y, m, d);
  snprintf(sheet.title, sizeof(sheet.title), "%s %d", monthName(m), d);
  if (s.extra) {
    int endY, endM, endD;
    unpackYmd(ymdSince2020(s.start + s.extra), endY, endM, endD);
    snprintf(sheet.span, sizeof(sheet.span), "TO %s %d", monthName(endM), endD);
  }
  GradeTally sends[2][16] = {};
  GradeTally tries[2][16] = {};
  int sendN[2] = {};
  int tryN[2] = {};
  int skipped = 0;
  for (int i = 0; i < s.kept; i++) {
    uint8_t climb = h.climbs[s.from + i];
    if (climbSkipped(climb)) {
      skipped++;
      continue;
    }
    int which = climbIsRope(climb) ? 1 : 0;
    GradeTally *bucket = climbIsSend(climb) ? sends[which] : tries[which];
    int &n = climbIsSend(climb) ? sendN[which] : tryN[which];
    int grade = climbIndex(climb);
    int found = -1;
    for (int j = 0; j < n; j++) {
      if (bucket[j].grade == grade) {
        found = j;
      }
    }
    if (found >= 0) {
      if (bucket[found].count < 255) {
        bucket[found].count++;
      }
    } else if (n < 16) {
      bucket[n].grade = (uint8_t)grade;
      bucket[n].count = 1;
      n++;
    }
  }
  DetailLine all[48];
  int allN = 0;
  auto push = [&](const char *label, const char *value, bool gold, int x) {
    if (allN >= 48) {
      return;
    }
    snprintf(all[allN].label, sizeof(all[allN].label), "%s", label);
    snprintf(all[allN].value, sizeof(all[allN].value), "%s", value ? value : "");
    all[allN].gold = gold;
    all[allN].x = x;
    allN++;
  };
  for (int which = 0; which < 2; which++) {
    if (sendN[which] == 0 && tryN[which] == 0) {
      continue;
    }
    push(which ? "ROPE" : "BOULDER", nullptr, true, 34);
    if (sendN[which]) {
      push("SENDS", nullptr, true, 34);
      for (int a = 0; a < sendN[which]; a++) {
        for (int b = a + 1; b < sendN[which]; b++) {
          if (sends[which][b].grade > sends[which][a].grade) {
            GradeTally swap = sends[which][a];
            sends[which][a] = sends[which][b];
            sends[which][b] = swap;
          }
        }
      }
      for (int i = 0; i < sendN[which]; i++) {
        char name[8], count[8];
        gradeName(which != 0, sends[which][i].grade, name, sizeof(name));
        snprintf(count, sizeof(count), "x%d", sends[which][i].count);
        push(name, count, false, 50);
      }
    }
    if (tryN[which]) {
      push("ATTEMPTS", nullptr, true, 34);
      for (int a = 0; a < tryN[which]; a++) {
        for (int b = a + 1; b < tryN[which]; b++) {
          if (tries[which][b].grade > tries[which][a].grade) {
            GradeTally swap = tries[which][a];
            tries[which][a] = tries[which][b];
            tries[which][b] = swap;
          }
        }
      }
      for (int i = 0; i < tryN[which]; i++) {
        char name[8], count[8];
        gradeName(which != 0, tries[which][i].grade, name, sizeof(name));
        snprintf(count, sizeof(count), "x%d", tries[which][i].count);
        push(name, count, false, 50);
      }
    }
  }
  if (skipped) {
    char count[8];
    snprintf(count, sizeof(count), "%d", skipped);
    push("NO GRADE", count, true, 34);
  }
  detailTotal = allN;
  sheet.total = allN;
  int limit = detailScrollMax(allN);
  if (want < 0) {
    want = 0;
  }
  if (want > limit) {
    want = limit;
  }
  sheet.scroll = want;
  int start = want / kDetailPitch;
  sheet.lines = 0;
  for (int i = start; i < allN && sheet.lines < kDetailSlots; i++) {
    sheet.line[sheet.lines++] = all[i];
  }
}

void drawHistory(M5Canvas &canvas, int theme, const HistorySheet &sheet) {
  drawSheetTitle(canvas, theme, "HISTORY");
  drawBackChip(canvas, theme, sheet.down == -2);
  if (sheet.page[0]) {
    Rect back = backChipRect();
    drawRightText(canvas, back.x - 8, back.y, back.h, sheet.page, 1, kPaper);
  }
  int32_t cx, cy, cw, ch;
  canvas.getClipRect(&cx, &cy, &cw, &ch);
  Rect window = historyWindowRect();
  canvas.setClipRect(window.x, window.y, window.w, window.h);
  int first = sheet.scroll / kHistRowPitch;
  for (int i = 0; i < kHistSlots; i++) {
    int row = first + i;
    if (row >= sheet.rows) {
      break;
    }
    Rect r = historyRowRect(row, sheet.scroll);
    if (rectEmpty(clipRect(r, window))) {
      continue;
    }
    const HistoryLine &line = sheet.lines[i];
    drawRockButton(canvas, theme, r.x, r.y, r.w, r.h, "", sheet.down == row);
    int faceY = r.y + kBtnSlice;
    int faceH = r.h - 2 * kBtnSlice;
    const int scale = 2;
    const int lineH = kGlyphPx * scale;
    int top = faceY + (faceH - 2 * lineH) / 2;
    uint16_t dateInk = line.now ? kName : kPaper;
    drawLeftText(canvas, 40, top, lineH, line.date, scale, dateInk);
    // Sends end at 280. Attempts end 8px before them. 255A and 255S beside
    // SEP 30+ run 8px into the date. One layout.
    int sendsW = pxWidth(canvas, line.sends, scale);
    drawRightText(canvas, kHistRight - sendsW - kHistCountGap, top, lineH, line.attempts, scale, kPaper);
    drawRightText(canvas, kHistRight, top, lineH, line.sends, scale, kPaper);
    drawRightText(canvas, kHistRight, top + lineH, lineH, line.best, scale, kName);
  }
  if (historyScrollMax(sheet.rows) > 0) {
    drawScrollBar(canvas, theme, 291, 66, 120, sheet.scroll, historyScrollMax(sheet.rows), kHistVisible * kHistRowPitch, sheet.rows * kHistRowPitch);
  }
  canvas.setClipRect(cx, cy, cw, ch);
}

void drawDetail(M5Canvas &canvas, int theme, const DetailSheet &sheet) {
  drawSheetTitle(canvas, theme, sheet.title);
  drawBackChip(canvas, theme, sheet.backDown);
  if (sheet.span[0]) {
    drawPx(canvas, 34 + (int)strlen(sheet.title) * kGlyphPx * 2 + 8, inkTopIn(kPanelY + kPanelSlice, kSheetChipH, 1), sheet.span, 1, kPaper);
  }
  int32_t cx, cy, cw, ch;
  canvas.getClipRect(&cx, &cy, &cw, &ch);
  canvas.setClipRect(kPanelX + kPanelSlice, kTileTop, kPanelW - 2 * kPanelSlice, kLogWindowH);
  int top = kDetailTop - (sheet.scroll % kDetailPitch);
  if (sheet.lines > 0 && sheet.scroll < kDetailPitch) {
    canvas.drawFastHLine(34, kDetailTop - 4, 252, scale565(themeFill(theme), 2, 3));
  }
  for (int i = 0; i < sheet.lines; i++) {
    const DetailLine &line = sheet.line[i];
    int y = top + i * kDetailPitch;
    drawLeftText(canvas, line.x, y, kDetailPitch, line.label, 1, line.gold ? kName : kPaper);
    if (line.value[0]) {
      drawRightText(canvas, 286, y, kDetailPitch, line.value, 1, kName);
    }
  }
  if (detailScrollMax(sheet.total) > 0) {
    drawScrollBar(canvas, theme, 291, 66, 120, sheet.scroll, detailScrollMax(sheet.total), kDetailView, sheet.total * kDetailPitch);
  }
  canvas.setClipRect(cx, cy, cw, ch);
}
