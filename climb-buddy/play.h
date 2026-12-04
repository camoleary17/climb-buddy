#pragma once

// Moves a climber around the painted background and draws the bars.
// Poses are swapped on a timer. That looks a little stiff until more
// frames are added. See "Adding frames" in the README.

#include <math.h>
#include <M5Unified.h>
#include "characters.h"
#include "generated/ui_art.h"

const int kScreenW = 320;
const int kScreenH = 240;
const int kSceneTop = 20;
const int kButtonY = 200;
const int kTickMs = 125;
const uint32_t kClimbMs = 14 * kTickMs;
const uint32_t kCheerMs = 18 * kTickMs;
const uint32_t kTryMs = 500;

const int kActIdle = 0;
const int kActTry = 1;
const int kActClimb = 2;
const int kActCheer = 3;
const int kActRest = 4;
const int kActBoost = 5;

const int kOverlayNone = 0;
const int kOverlayLog = 1;
const int kOverlaySummary = 2;
const int kOverlayClock = 3;

int gAct = kActIdle;
uint32_t gActStart = 0;

const uint16_t kInk = rgb565(24, 28, 38);
const uint16_t kPaper = rgb565(236, 236, 226);
const uint16_t kName = rgb565(255, 214, 120);
const uint16_t kTrack = rgb565(60, 64, 78);
const uint16_t kButton = rgb565(44, 50, 66);
const uint16_t kAttempt = rgb565(90, 150, 230);
const uint16_t kSend = rgb565(90, 200, 120);

void blitSprite(M5Canvas &canvas, const uint16_t *pixels, int x, int y, bool flip) {
  if (!flip && x >= 0 && y >= 0 && x + kSpriteW <= kScreenW && y + kSpriteH <= kScreenH) {
    canvas.pushImage(x, y, kSpriteW, kSpriteH, pixels, kClear);
    return;
  }
  canvas.startWrite();
  for (int row = 0; row < kSpriteH; row++) {
    int dy = y + row;
    if ((unsigned)dy >= (unsigned)kScreenH) {
      continue;
    }
    for (int col = 0; col < kSpriteW; col++) {
      uint16_t color = pixels[row * kSpriteW + col];
      if (color == kClear) {
        continue;
      }
      int dx = x + (flip ? (kSpriteW - 1 - col) : col);
      if ((unsigned)dx >= (unsigned)kScreenW) {
        continue;
      }
      canvas.drawPixel(dx, dy, color);
    }
  }
  canvas.endWrite();
}

void placeSprite(M5Canvas &canvas, const ArtFrame &frame, int centerX, int anchorY, bool flip, bool hang) {
  int top = hang ? anchorY - frame.top : anchorY - kSpriteH;
  blitSprite(canvas, frame.pixels, centerX - (kSpriteW / 2), kSceneTop + top, flip);
}

void drawHeart(M5Canvas &canvas, int x, int y) {
  const char *rows[] = {".##.##.", "#######", ".#####.", "..###..", "...#..."};
  uint16_t red = rgb565(240, 80, 110);
  for (int row = 0; row < 5; row++) {
    for (int col = 0; rows[row][col] != 0; col++) {
      if (rows[row][col] == '#') {
        canvas.drawPixel(x + col, y + row, red);
      }
    }
  }
}

void drawConfetti(M5Canvas &canvas, int centerX, int feetY, int tick) {
  uint16_t colors[] = {
    rgb565(255, 214, 90), rgb565(255, 120, 140), rgb565(120, 210, 255),
    rgb565(150, 235, 130), rgb565(255, 255, 255)
  };
  uint32_t rng = 3;
  for (int i = 0; i < 22; i++) {
    rng = rng * 1664525u + 1013904223u;
    int ang = (int)(rng % 140) - 160;
    rng = rng * 1664525u + 1013904223u;
    int speed = 3 + (int)(rng % 3);
    int x = centerX + (ang * speed * tick) / 80;
    int y = (feetY - 30) + ((ang > 0 ? ang : -ang) * speed * tick) / 220 + (tick * tick) / 5;
    canvas.fillRect(x, kSceneTop + y, 2, 2, colors[i % 5]);
  }
}

void drawRain(M5Canvas &canvas, uint32_t now) {
  uint16_t drop = rgb565(214, 226, 242);
  uint16_t shade = rgb565(70, 80, 96);
  uint32_t tick = now / kTickMs;
  for (int i = 0; i < 36; i++) {
    int x = (i * 37 + 11) % 340 - 10;
    int y = (int)((i * 53 + tick * (9 + (i % 4))) % 190) - 6;
    int sx = x;
    int sy = kSceneTop + y;
    canvas.drawLine(sx, sy, sx - 2, sy + 6, shade);
    canvas.drawLine(sx + 1, sy, sx - 1, sy + 6, drop);
  }
}

void drawStatus(M5Canvas &canvas, const Character &who, int happiness) {
  canvas.fillRect(0, 0, kScreenW, kSceneTop, kInk);
  canvas.setTextSize(1);
  canvas.setTextColor(kPaper);
  canvas.setCursor(4, 6);
  canvas.print("HAPPY");

  int barX = 40;
  canvas.fillRect(barX, 6, 82, 8, kTrack);
  uint16_t fill = rgb565(110, 140, 200);
  if (happiness >= 60) {
    fill = rgb565(232, 72, 96);
  } else if (happiness >= 35) {
    fill = rgb565(240, 180, 60);
  }
  int width = (79 * happiness) / 100;
  if (width > 0) {
    canvas.fillRect(barX + 1, 7, width, 6, fill);
  }
  canvas.setCursor(barX + 86, 6);
  canvas.printf("%d", happiness);

  int nameWidth = strlen(who.name) * 6;
  canvas.setTextColor(kName);
  canvas.setCursor(kScreenW - 6 - nameWidth, 6);
  canvas.print(who.name);
}

const uint16_t *rockFor(int theme) {
  if (theme == 1) return kip_rock;
  if (theme == 2) return craggy_rock;
  if (theme == 3) return momo_rock;
  return dusty_rock;
}

uint16_t scale565(uint16_t color, int numer, int denom) {
  int r = ((color >> 11) & 31) * numer / denom;
  int g = ((color >> 5) & 63) * numer / denom;
  int b = (color & 31) * numer / denom;
  if (r > 31) r = 31;
  if (g > 63) g = 63;
  if (b > 31) b = 31;
  return (uint16_t)((r << 11) | (g << 5) | b);
}

void printOutlined(M5Canvas &canvas, int x, int y, const char *text, int size, uint16_t fill) {
  canvas.setTextSize(size);
  canvas.setTextColor(rgb565(24, 16, 12));
  for (int dy = -1; dy <= 1; dy++) {
    for (int dx = -1; dx <= 1; dx++) {
      if (dx == 0 && dy == 0) continue;
      canvas.setCursor(x + dx, y + dy);
      canvas.print(text);
    }
  }
  canvas.setTextColor(fill);
  canvas.setCursor(x, y);
  canvas.print(text);
}

// A chiseled slab. pressed shifts the face down and darkens it.
void drawRockSlab(M5Canvas &canvas, int theme, int x, int y, int w, int h, bool pressed) {
  const uint16_t *tile = rockFor(theme);
  int shift = pressed ? 2 : 0;
  canvas.fillRect(x, y, w, h, kInk);
  canvas.startWrite();
  for (int row = 0; row < h - shift; row++) {
    for (int col = 0; col < w; col++) {
      uint16_t color = tile[((row & 31) * kUiTile) + (col & 31)];
      if (pressed) {
        color = scale565(color, 3, 4);
      } else if (row < 2) {
        color = scale565(color, 5, 4);
      } else if (row >= h - shift - 2) {
        color = scale565(color, 1, 2);
      }
      canvas.drawPixel(x + col, y + shift + row, color);
    }
  }
  // Craggy's moss sits on the rim of the whole slab, not inside the tile,
  // so a tall panel does not grow a grid of green stripes.
  if (theme == 2) {
    for (int row = 0; row < h - shift; row++) {
      for (int col = 0; col < w; col++) {
        bool edge = col < 3 || col >= w - 3 || row < 3 || row >= (h - shift) - 3;
        if (!edge) continue;
        int green = 96 + ((col * 3 + row) % 5) * 8;
        uint16_t color = rgb565(48, green, 42);
        if (pressed) {
          color = scale565(color, 3, 4);
        } else if (row < 2) {
          color = scale565(color, 5, 4);
        } else if (row >= h - shift - 2) {
          color = scale565(color, 1, 2);
        }
        canvas.drawPixel(x + col, y + shift + row, color);
      }
    }
  }
  canvas.endWrite();
}

void drawRockButton(M5Canvas &canvas, int theme, int x, int y, int w, int h, const char *label, bool pressed) {
  drawRockSlab(canvas, theme, x, y, w, h, pressed);
  int textWidth = strlen(label) * 12;
  int textX = x + (w - textWidth) / 2;
  int textY = y + (h - 16) / 2 + (pressed ? 2 : 0);
  printOutlined(canvas, textX, textY, label, 2, kPaper);
}

void drawButtons(M5Canvas &canvas, int theme, bool picking, int pressed) {
  canvas.fillRect(0, kButtonY, kScreenW, kScreenH - kButtonY, kInk);
  const char *labels[3];
  if (picking) {
    labels[0] = "PREV";
    labels[1] = "PICK";
    labels[2] = "NEXT";
  } else {
    labels[0] = "ATTEMPT";
    labels[1] = "LOG";
    labels[2] = "SEND";
  }
  for (int i = 0; i < 3; i++) {
    int x = 4 + i * 106;
    int w = (i == 2) ? (kScreenW - x - 4) : 100;
    drawRockButton(canvas, theme, x, kButtonY + 4, w, 32, labels[i], pressed == i + 1);
  }
}

void drawRockPanel(M5Canvas &canvas, int theme, int x, int y, int w, int h) {
  drawRockSlab(canvas, theme, x, y, w, h, false);
}

void drawLogMenu(M5Canvas &canvas, int theme) {
  const char *items[] = {"Warm-up", "Training", "Endurance", "Rest", "End session", "Done"};
  int x = 36;
  int y = 36;
  int w = 248;
  int h = 156;
  drawRockPanel(canvas, theme, x, y, w, h);
  printOutlined(canvas, x + 16, y + 8, "Log", 2, kName);
  canvas.setTextSize(1);
  for (int i = 0; i < 6; i++) {
    int rowY = y + 32 + i * 20;
    printOutlined(canvas, x + 16, rowY, items[i], 1, kPaper);
  }
}

void drawSummary(M5Canvas &canvas, int theme, int attempts, int sends, int warm, int train, int endure, int rest, int gained) {
  int x = 28;
  int y = 32;
  int w = 264;
  int h = 160;
  drawRockPanel(canvas, theme, x, y, w, h);
  printOutlined(canvas, x + 12, y + 6, "Session", 2, kName);
  canvas.setTextSize(1);
  char line[40];
  const char *labels[] = {"Attempts", "Sends", "Warm-ups", "Training", "Endurance", "Rest"};
  int values[] = {attempts, sends, warm, train, endure, rest};
  for (int i = 0; i < 6; i++) {
    snprintf(line, sizeof(line), "%s  %d", labels[i], values[i]);
    printOutlined(canvas, x + 12, y + 28 + i * 16, line, 1, kPaper);
  }
  snprintf(line, sizeof(line), "Today +%d", gained);
  printOutlined(canvas, x + 12, y + 28 + 6 * 16, line, 1, kName);
  printOutlined(canvas, x + 12, y + h - 16, "Tap to close", 1, kPaper);
}

void drawZzz(M5Canvas &canvas, int x, int y, uint32_t now) {
  int bob = (int)((now / 120) % 6);
  printOutlined(canvas, x, y - bob, "z", 1, kPaper);
  printOutlined(canvas, x + 8, y - 8 - bob, "z", 1, kPaper);
  printOutlined(canvas, x + 16, y - 16 - bob, "Z", 1, kPaper);
}

void drawClock(M5Canvas &canvas, int theme, int year, int month, int day, int hour, int minute) {
  int x = 28;
  int y = 28;
  drawRockPanel(canvas, theme, x, y, 264, 156);
  printOutlined(canvas, x + 12, y + 6, "Set clock", 2, kName);
  canvas.setTextSize(1);
  char line[40];
  snprintf(line, sizeof(line), "Year  %d", year);
  printOutlined(canvas, x + 12, y + 32, line, 1, kPaper);
  snprintf(line, sizeof(line), "Month %d", month);
  printOutlined(canvas, x + 12, y + 50, line, 1, kPaper);
  snprintf(line, sizeof(line), "Day   %d", day);
  printOutlined(canvas, x + 12, y + 68, line, 1, kPaper);
  snprintf(line, sizeof(line), "Hour  %d", hour);
  printOutlined(canvas, x + 12, y + 86, line, 1, kPaper);
  snprintf(line, sizeof(line), "Min   %d", minute);
  printOutlined(canvas, x + 12, y + 104, line, 1, kPaper);
  printOutlined(canvas, x + 12, y + 128, "Left -   Right +   SAVE", 1, kName);
}

int tickOf(uint32_t now) {
  return (int)((now / kTickMs) % 32);
}

void idlePlace(const Character &who, int mood, uint32_t now, int &x, int &feet, bool &flip, const ArtClip *&clip) {
  int tick = tickOf(now);
  flip = false;
  x = who.homeX;
  feet = who.homeFeet;
  if (mood == kMoodSad) {
    if (who.okayStyle == 3) {
      bool slump = tick < 22;
      clip = slump ? &who.sadAlt : &who.sad;
      feet += (slump && ((tick / 6) % 2)) ? 1 : 0;
    } else {
      clip = (tick < 20) ? &who.sad : &who.sadAlt;
      feet += ((tick / 6) % 2) ? 1 : 0;
    }
    return;
  }
  if (mood == kMoodOkay) {
    if (who.okayStyle == 1) {
      float phase = (now % 4000) / 4000.0f;
      float wave = 0.5f - 0.5f * cosf(phase * 6.2831853f);
      x = who.paceA + (int)((who.paceB - who.paceA) * wave);
      flip = sinf(phase * 6.2831853f) <= 0.0f;
      clip = ((tick / 2) % 2) ? &who.okayAlt : &who.okay;
      return;
    }
    bool alt = false;
    if (who.okayStyle == 3) {
      alt = tick < 20;
    } else if (who.okayStyle == 2) {
      alt = tick >= 18 && tick <= 27;
    } else {
      alt = (tick % 16) >= 12;
    }
    clip = alt ? &who.okayAlt : &who.okay;
    return;
  }

  float phase = (now % 4000) / 4000.0f;
  float wave = 0.5f - 0.5f * cosf(phase * 6.2831853f);
  bool movingRight = sinf(phase * 6.2831853f) > 0.0f;
  if (who.paceInPlace) {
    int sway = who.hopTenths < 10 ? 4 : 10;
    x = who.homeX + (int)(sway * sinf(phase * 6.2831853f));
  } else {
    x = who.paceA + (int)((who.paceB - who.paceA) * wave);
    // Dusty's drawing faces left. Kip's faces right. Both turn toward the way they walk.
    flip = who.facesLeft ? movingRight : !movingRight;
  }
  int hopPhase = tick % 4;
  float hop = fabsf(sinf(3.1415926f * hopPhase / 4.0f)) * 7.0f * who.hopTenths / 10.0f;
  feet = who.homeFeet - (int)hop;
  clip = (hopPhase == 1 || hopPhase == 2) ? &who.happyHop : &who.happy;
}

struct Step {
  int x;
  int y;
  bool flip;
  bool hang;
  bool confetti;
  const ArtClip *clip;
};

int climbX(const Character &who, int index) { return who.climb[index * 2]; }
int climbY(const Character &who, int index) { return who.climb[index * 2 + 1]; }

int mix(int a, int b, int t, int span) {
  if (span <= 0) {
    return b;
  }
  return a + (b - a) * t / span;
}

const ArtClip *goatHopClip(const Character &who, int step, int steps) {
  if (steps == 5) {
    const ArtClip *poses[] = {&who.crouch, &who.leap, &who.scramble, &who.scrambleAlt, &who.land};
    return poses[step];
  }
  const ArtClip *poses[] = {&who.crouch, &who.leap, &who.scrambleAlt, &who.land};
  return poses[step];
}

void goatHop(const Character &who, int step, int steps, int arc, int ax, int ay, int bx, int by, Step &out) {
  int last = steps - 1;
  float u = (float)step / (float)last;
  if (step == 0) {
    out.x = ax;
    out.y = ay;
  } else if (step == last) {
    out.x = bx;
    out.y = by;
  } else {
    out.x = ax + (int)((bx - ax) * u);
    out.y = ay + (int)((by - ay) * u) - (int)(arc * sinf(3.1415926f * u));
  }
  out.flip = bx < ax;
  out.hang = false;
  out.confetti = false;
  out.clip = goatHopClip(who, step, steps);
}

// One frame of an attempt or a send. Returns false when the sequence is over.
bool actionStep(const Character &who, int whoIndex, int act, int frame, Step &out) {
  out.flip = false;
  out.hang = false;
  out.confetti = false;
  int sx = who.homeX;
  int sy = who.homeFeet;

  if (whoIndex == 0 && act == kActTry) {
    if (frame < 8) {
      out.x = mix(sx, climbX(who, 0), frame, 7);
      out.y = sy;
      out.clip = (frame % 2) ? &who.happy : &who.okay;
      return true;
    }
    frame -= 8;
    if (frame < 7) {
      const ArtClip *poses[] = {
        &who.cling, &who.clingReachR, &who.clingReachL, &who.clingJam, &who.clingJam, &who.clingSlip, &who.clingSlip
      };
      const int up[] = {0, 6, 12, 18, 18, 8, 0};
      out.x = climbX(who, 0);
      out.y = climbY(who, 0) - up[frame];
      out.clip = poses[frame];
      return true;
    }
    frame -= 7;
    if (frame < 6) {
      out.x = mix(climbX(who, 0), sx + 20, frame, 5);
      out.y = sy;
      out.flip = true;
      out.clip = frame < 3 ? &who.sad : &who.okay;
      return true;
    }
    return false;
  }

  if (whoIndex == 3 && act == kActTry) {
    if (frame < 6) {
      out.x = sx;
      out.y = sy;
      out.clip = frame < 4 ? &who.okay : &who.happy;
      return true;
    }
    frame -= 6;
    if (frame < 7) {
      const ArtClip *poses[] = {
        &who.hang, &who.hangReachR, &who.hangReachL, &who.hangStrain, &who.hangStrain, &who.hangOne, &who.hangSad
      };
      const int drop[] = {0, -8, -16, -16, -14, -4, 6};
      out.x = climbX(who, 0);
      out.y = climbY(who, 0) + drop[frame];
      out.hang = true;
      out.clip = poses[frame];
      return true;
    }
    frame -= 7;
    if (frame < 6) {
      out.x = sx;
      out.y = sy;
      out.clip = frame < 3 ? &who.sadAlt : &who.okay;
      return true;
    }
    return false;
  }

  if (whoIndex == 2 && act == kActTry) {
    if (frame < 8) {
      out.x = mix(sx, climbX(who, 0) - 24, frame, 7);
      out.y = sy;
      out.clip = &who.okay;
      return true;
    }
    frame -= 8;
    if (frame < 6) {
      const int dx[] = {0, 4, 8, 10, 8, 4};
      const int dy[] = {0, -8, -14, -14, -6, 0};
      out.x = climbX(who, 1) - 16 + dx[frame];
      out.y = climbY(who, 1) + dy[frame] + 2;
      out.clip = frame == 5 ? &who.okayAlt : &who.sendClimb;
      return true;
    }
    frame -= 6;
    if (frame < 6) {
      out.x = mix(climbX(who, 1) - 12, sx + 20, frame, 5);
      out.y = sy;
      out.clip = frame < 3 ? &who.sad : &who.okay;
      return true;
    }
    return false;
  }

  if (whoIndex == 1 && act == kActTry) {
    int bx = climbX(who, 0);
    int by = climbY(who, 0);
    int l4x = climbX(who, 1);
    int l4y = climbY(who, 1);
    int n1x = climbX(who, 2);
    int n1y = climbY(who, 2);
    if (frame < 5) {
      out.x = mix(sx, bx, frame, 4);
      out.y = sy;
      out.flip = true;
      out.clip = (frame % 2) ? &who.okayAlt : &who.okay;
      return true;
    }
    frame -= 5;
    if (frame < 5) {
      goatHop(who, frame, 5, 9, bx, by, l4x, l4y, out);
      return true;
    }
    frame -= 5;
    if (frame == 0) {
      out.x = l4x;
      out.y = l4y;
      out.clip = &who.happy;
      return true;
    }
    frame -= 1;
    if (frame < 5) {
      goatHop(who, frame, 5, 9, l4x, l4y, n1x, n1y, out);
      return true;
    }
    frame -= 5;
    if (frame < 2) {
      out.x = n1x + 1;
      out.y = n1y - 1;
      out.flip = true;
      out.clip = frame == 0 ? &who.land : &who.scramble;
      return true;
    }
    frame -= 2;
    if (frame < 3) {
      const int dx[] = {-3, -7, -10};
      const int dy[] = {6, 16, 26};
      out.x = n1x + dx[frame];
      out.y = n1y + dy[frame];
      out.flip = true;
      out.clip = &who.slip;
      return true;
    }
    frame -= 3;
    if (frame == 0) {
      out.x = l4x + 2;
      out.y = l4y;
      out.clip = &who.land;
      return true;
    }
    frame -= 1;
    if (frame < 6) {
      out.x = l4x;
      out.y = l4y;
      out.flip = (frame % 2) == 0;
      out.clip = &who.dazed;
      return true;
    }
    frame -= 6;
    if (frame < 4) {
      goatHop(who, frame, 4, 6, l4x, l4y, sx, sy, out);
      return true;
    }
    frame -= 4;
    if (frame < 3) {
      out.x = sx;
      out.y = sy;
      out.flip = true;
      out.clip = &who.okay;
      return true;
    }
    return false;
  }

  if (whoIndex == 0 && act == kActClimb) {
    if (frame < 5) {
      out.x = mix(sx, climbX(who, 0), frame, 4);
      out.y = sy - ((frame % 2) ? 3 : 0);
      out.clip = (frame % 2) ? &who.happyHop : &who.happy;
      return true;
    }
    frame -= 5;
    if (frame < 12) {
      float u = frame / 11.0f * 2.0f;
      int index = (int)u;
      if (index > 1) {
        index = 1;
      }
      float blend = u - index;
      int x0 = climbX(who, index);
      int y0 = climbY(who, index);
      int x1 = climbX(who, index + 1);
      int y1 = climbY(who, index + 1);
      out.x = x0 + (int)((x1 - x0) * blend);
      out.y = y0 + (int)((y1 - y0) * blend);
      const ArtClip *poses[] = {&who.cling, &who.clingReachR, &who.clingReachL, &who.clingJam};
      out.clip = (frame % 4 == 3) ? &who.clingReachR : poses[frame % 4];
      return true;
    }
    frame -= 12;
    if (frame == 0) {
      out.x = climbX(who, 3);
      out.y = climbY(who, 3);
      out.clip = &who.clingTop;
      return true;
    }
    if (frame == 1) {
      out.x = climbX(who, 3);
      out.y = climbY(who, 3) - 14;
      out.clip = &who.clingTop;
      return true;
    }
    frame -= 2;
    if (frame < 18) {
      float hop = fabsf(sinf(3.1415926f * frame / 6.0f)) * 5.0f;
      out.x = who.topX;
      out.y = who.topFeet - (int)hop;
      out.clip = &who.sendCheer;
      out.confetti = true;
      return true;
    }
    return false;
  }

  if (whoIndex == 3 && act == kActClimb) {
    if (frame == 0) {
      out.x = sx;
      out.y = sy;
      out.clip = &who.happy;
      return true;
    }
    if (frame == 1) {
      out.x = sx;
      out.y = sy - 8;
      out.clip = &who.happyHop;
      return true;
    }
    frame -= 2;
    if (frame < 12) {
      float u = frame / 11.0f * 2.0f;
      int index = (int)u;
      if (index > 1) {
        index = 1;
      }
      float blend = u - index;
      int x0 = climbX(who, index);
      int y0 = climbY(who, index);
      int x1 = climbX(who, index + 1);
      int y1 = climbY(who, index + 1);
      out.x = x0 + (int)((x1 - x0) * blend) + (int)(2 * sinf(frame * 1.3f));
      out.y = y0 + (int)((y1 - y0) * blend);
      const ArtClip *poses[] = {&who.hang, &who.hangReachR, &who.hang, &who.hangReachL};
      out.hang = true;
      out.clip = poses[frame % 4];
      return true;
    }
    frame -= 12;
    if (frame == 0) {
      out.x = climbX(who, 3);
      out.y = climbY(who, 3);
      out.hang = true;
      out.clip = &who.hangTop;
      return true;
    }
    if (frame == 1) {
      out.x = climbX(who, 3);
      out.y = climbY(who, 3) - 4;
      out.hang = true;
      out.clip = &who.hangTop;
      return true;
    }
    frame -= 2;
    if (frame < 18) {
      float hop = fabsf(sinf(3.1415926f * frame / 6.0f)) * 4.0f;
      out.x = who.topX;
      out.y = who.topFeet - (int)hop;
      out.clip = &who.sendCheer;
      out.confetti = true;
      return true;
    }
    return false;
  }

  if (whoIndex == 1 && act == kActClimb) {
    if (frame < 4) {
      out.x = mix(sx, climbX(who, 0), frame, 3);
      out.y = sy;
      out.flip = true;
      out.clip = (frame % 2) ? &who.okayAlt : &who.okay;
      return true;
    }
    frame -= 4;
    int segments = who.climbPoints - 1;
    if (frame < segments * 6) {
      int segment = frame / 6;
      int step = frame % 6;
      int ax = climbX(who, segment);
      int ay = climbY(who, segment);
      int bx = climbX(who, segment + 1);
      int by = climbY(who, segment + 1);
      if (step < 5) {
        goatHop(who, step, 5, 9, ax, ay, bx, by, out);
      } else {
        out.x = bx;
        out.y = by;
        out.flip = bx < ax;
        out.clip = &who.happy;
      }
      return true;
    }
    frame -= segments * 6;
    if (frame < 18) {
      float hop = fabsf(sinf(3.1415926f * frame / 6.0f)) * 4.0f;
      out.x = who.topX;
      out.y = who.topFeet - (int)hop;
      out.clip = &who.cheer2;
      out.confetti = true;
      return true;
    }
    return false;
  }

  if (whoIndex == 2 && act == kActClimb) {
    if (frame < 14) {
      float u = frame / 13.0f * (who.climbPoints - 1);
      int index = (int)u;
      if (index > who.climbPoints - 2) {
        index = who.climbPoints - 2;
      }
      float blend = u - index;
      out.x = climbX(who, index) + (int)((climbX(who, index + 1) - climbX(who, index)) * blend);
      out.y = climbY(who, index) + (int)((climbY(who, index + 1) - climbY(who, index)) * blend);
      out.x += (int)(2 * sinf(frame * 1.7f));
      out.clip = &who.sendClimb;
      return true;
    }
    frame -= 14;
    if (frame < 18) {
      float hop = fabsf(sinf(3.1415926f * frame / 6.0f)) * 6.0f;
      out.x = who.topX;
      out.y = who.topFeet - (int)hop;
      out.clip = &who.sendCheer;
      out.confetti = true;
      return true;
    }
    return false;
  }

  return false;
}

struct Summary {
  int attempts;
  int sends;
  int warm;
  int train;
  int endure;
  int rest;
  int gained;
};

void drawWorld(M5Canvas &canvas, int whoIndex, int happiness, bool picking, uint32_t now, int overlay, int pressed, const Summary &summary, int year, int month, int day, int hour, int minute) {
  const Character &who = kCharacters[whoIndex];
  int mood = picking ? kMoodHappy : moodFromHappiness(happiness);
  int frameNo = (int)((now - gActStart) / kTickMs);
  Step step = {};
  step.clip = &who.happy;
  bool scripted = gAct == kActTry || gAct == kActClimb;
  bool acting = !picking && scripted && actionStep(who, whoIndex, gAct, frameNo, step);
  if (!picking && scripted && !acting) {
    gAct = kActIdle;
  }
  if ((gAct == kActRest || gAct == kActBoost) && now - gActStart > 1200) {
    gAct = kActIdle;
  }

  bool sending = !picking && gAct != kActIdle;
  const uint16_t *background = who.backgrounds[sending ? kMoodHappy : mood];
  canvas.pushImage(0, kSceneTop, kBgW, kBgH, background);

  int x = who.homeX;
  int anchor = who.homeFeet;
  bool flip = false;
  bool hang = false;
  const ArtClip *clip = &who.happy;
  bool showHeart = false;
  bool showConfetti = false;

  if (gAct == kActRest && !picking) {
    x = who.homeX;
    anchor = who.homeFeet;
    clip = &who.okay;
  } else if (gAct == kActBoost && !picking) {
    int hop = ((now - gActStart) / 120) % 2 ? 6 : 0;
    x = who.homeX;
    anchor = who.homeFeet - hop;
    clip = &who.happyHop;
  } else if (acting) {
    x = step.x;
    anchor = step.y;
    flip = step.flip;
    hang = step.hang;
    clip = step.clip;
    showConfetti = step.confetti;
  } else {
    idlePlace(who, mood, now, x, anchor, flip, clip);
    showHeart = !picking && mood == kMoodHappy && (tickOf(now) % 16) >= 8 && (tickOf(now) % 16) <= 13;
  }

  const ArtFrame &frame = clipFrame(*clip, now);
  placeSprite(canvas, frame, x, anchor, flip, hang);

  if (!picking && gAct == kActIdle && mood == kMoodSad) {
    drawRain(canvas, now);
  }
  if (showHeart) {
    int rise = (tickOf(now) % 16) - 8;
    drawHeart(canvas, x + 12, kSceneTop + who.homeFeet - who.heartLift - rise * 2);
  }
  if (showConfetti) {
    drawConfetti(canvas, x, anchor, frameNo);
  }
  if (gAct == kActRest && !picking) {
    drawZzz(canvas, x + 18, kSceneTop + who.homeFeet - 70, now);
  }

  drawStatus(canvas, who, happiness);
  if (overlay == kOverlayLog) {
    drawLogMenu(canvas, whoIndex);
  } else if (overlay == kOverlaySummary) {
    drawSummary(canvas, whoIndex, summary.attempts, summary.sends, summary.warm, summary.train, summary.endure, summary.rest, summary.gained);
  } else if (overlay == kOverlayClock) {
    drawClock(canvas, whoIndex, year, month, day, hour, minute);
  }
  drawButtons(canvas, whoIndex, picking, pressed);
  canvas.pushSprite(0, 0);
}

void beginTry() {
  if (gAct != kActIdle) {
    return;
  }
  gAct = kActTry;
  gActStart = millis();
}

void beginBoost() {
  gAct = kActBoost;
  gActStart = millis();
}

void beginRest() {
  gAct = kActRest;
  gActStart = millis();
}

void beginSend() {
  gAct = kActClimb;
  gActStart = millis();
}

void cancelAction() {
  gAct = kActIdle;
}
