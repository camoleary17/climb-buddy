#pragma once

// Moves a climber around the painted background and draws the bars.
// Poses are swapped on a timer. That looks a little stiff until more
// frames are added. See "Adding frames" in the README.

#include <math.h>
#include <M5Unified.h>
#include "characters.h"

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

int gAct = kActIdle;
uint32_t gActStart = 0;
int gActX = 0;
bool gActFlip = false;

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

void drawButtons(M5Canvas &canvas, bool picking) {
  canvas.fillRect(0, kButtonY, kScreenW, kScreenH - kButtonY, kInk);
  canvas.setTextSize(2);
  canvas.setTextColor(kPaper);
  if (picking) {
    const char *labels[] = {"PREV", "PICK", "NEXT"};
    uint16_t outlines[] = {kAttempt, kSend, kName};
    for (int i = 0; i < 3; i++) {
      int x = 8 + i * 104;
      canvas.fillRoundRect(x, kButtonY + 6, 96, 26, 5, kButton);
      canvas.drawRoundRect(x, kButtonY + 6, 96, 26, 5, outlines[i]);
      int textWidth = strlen(labels[i]) * 12;
      canvas.setCursor(x + (96 - textWidth) / 2, kButtonY + 12);
      canvas.print(labels[i]);
    }
    return;
  }
  const char *labels[] = {"ATTEMPT", "SEND"};
  uint16_t outlines[] = {kAttempt, kSend};
  for (int i = 0; i < 2; i++) {
    int x = 14 + i * 160;
    canvas.fillRoundRect(x, kButtonY + 8, 132, 24, 5, kButton);
    canvas.drawRoundRect(x, kButtonY + 8, 132, 24, 5, outlines[i]);
    int textWidth = strlen(labels[i]) * 12;
    canvas.setCursor(x + (132 - textWidth) / 2, kButtonY + 12);
    canvas.print(labels[i]);
  }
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
    clip = (tick < 20) ? &who.sad : &who.sadAlt;
    feet += ((tick / 6) % 2) ? 1 : 0;
    return;
  }
  if (mood == kMoodOkay) {
    if (who.okayStyle == 1) {
      float phase = (now % 5000) / 5000.0f;
      float wave = 0.5f - 0.5f * cosf(phase * 6.2831853f);
      int span = (who.paceB - who.paceA) - 40;
      x = who.paceA + 20 + (int)(span * wave);
      flip = sinf(phase * 6.2831853f) <= 0;
      clip = ((tick / 2) % 2) ? &who.okayAlt : &who.okay;
      return;
    }
    bool alt = false;
    if (who.okayStyle == 3) {
      alt = tick >= 16;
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
  bool movingRight = sinf(phase * 6.2831853f) > 0;
  if (who.paceInPlace) {
    x = who.homeX + (int)(10 * sinf(phase * 6.2831853f));
  } else {
    x = who.paceA + (int)((who.paceB - who.paceA) * wave);
    flip = !movingRight;
  }
  int hopPhase = tick % 4;
  float hop = fabsf(sinf(3.1415926f * hopPhase / 4.0f)) * 7.0f;
  feet = who.homeFeet - (int)hop;
  clip = (hopPhase == 1 || hopPhase == 2) ? &who.happyHop : &who.happy;
}

void climbPlace(const Character &who, uint32_t now, int &x, int &y, bool &flip) {
  uint32_t elapsed = now - gActStart;
  int frame = (int)(elapsed / kTickMs);
  if (frame > 13) {
    frame = 13;
  }
  float u = (frame / 13.0f) * (who.climbPoints - 1);
  int index = (int)u;
  if (index > who.climbPoints - 2) {
    index = who.climbPoints - 2;
  }
  float blend = u - index;
  int x0 = who.climb[index * 2];
  int y0 = who.climb[index * 2 + 1];
  int x1 = who.climb[(index + 1) * 2];
  int y1 = who.climb[(index + 1) * 2 + 1];
  x = x0 + (int)((x1 - x0) * blend);
  y = y0 + (int)((y1 - y0) * blend);
  x += (int)(2 * sinf(frame * 1.7f));
  flip = who.canFlip && who.climb[(who.climbPoints - 1) * 2] < who.climb[0];
}

void drawWorld(M5Canvas &canvas, int whoIndex, int happiness, bool picking, uint32_t now) {
  const Character &who = kCharacters[whoIndex];
  int mood = picking ? kMoodHappy : moodFromHappiness(happiness);

  if (gAct == kActClimb && now - gActStart >= kClimbMs) {
    gAct = kActCheer;
    gActStart = now;
  } else if (gAct == kActCheer && now - gActStart >= kCheerMs) {
    gAct = kActIdle;
  } else if (gAct == kActTry && now - gActStart >= kTryMs) {
    gAct = kActIdle;
  }

  bool sending = !picking && (gAct == kActClimb || gAct == kActCheer);
  const uint16_t *background = who.backgrounds[sending ? kMoodHappy : mood];
  canvas.pushImage(0, kSceneTop, kBgW, kBgH, background);

  int x = who.homeX;
  int anchor = who.homeFeet;
  bool flip = false;
  bool hang = false;
  const ArtClip *clip = &who.happy;
  bool showHeart = false;

  if (picking || gAct == kActIdle) {
    idlePlace(who, mood, now, x, anchor, flip, clip);
    showHeart = !picking && mood == kMoodHappy && (tickOf(now) % 16) >= 8 && (tickOf(now) % 16) <= 13;
  } else if (gAct == kActTry) {
    uint32_t t = now - gActStart;
    int hop = (t < 250) ? (int)(t * 10 / 250) : (int)((kTryMs - t) * 10 / 250);
    x = gActX;
    anchor = who.homeFeet - hop;
    flip = gActFlip;
    clip = &who.happyHop;
  } else if (gAct == kActClimb) {
    climbPlace(who, now, x, anchor, flip);
    hang = who.hangOnClimb;
    clip = &who.sendClimb;
  } else {
    int cheerTick = (int)((now - gActStart) / kTickMs);
    float hop = fabsf(sinf(3.1415926f * cheerTick / 6.0f)) * 6.0f;
    x = who.topX;
    anchor = who.topFeet - (int)hop;
    clip = &who.sendCheer;
  }

  const ArtFrame &frame = clipFrame(*clip, now);
  placeSprite(canvas, frame, x, anchor, flip, hang);

  if (!picking && !sending && mood == kMoodSad) {
    drawRain(canvas, now);
  }
  if (showHeart) {
    int rise = (tickOf(now) % 16) - 8;
    drawHeart(canvas, x + 12, kSceneTop + who.homeFeet - 68 - rise * 2);
  }
  if (!picking && gAct == kActCheer) {
    drawConfetti(canvas, x, anchor, (int)((now - gActStart) / kTickMs));
  }

  drawStatus(canvas, who, happiness);
  drawButtons(canvas, picking);
  canvas.pushSprite(0, 0);
}

void beginTry(int x, bool flip) {
  if (gAct == kActClimb || gAct == kActCheer) {
    return;
  }
  gAct = kActTry;
  gActStart = millis();
  gActX = x;
  gActFlip = flip;
}

void beginSend() {
  gAct = kActClimb;
  gActStart = millis();
}

void noteAttempt(int whoIndex, int happiness, uint32_t now) {
  int x = 0;
  int feet = 0;
  bool flip = false;
  const ArtClip *clip = 0;
  idlePlace(kCharacters[whoIndex], moodFromHappiness(happiness), now, x, feet, flip, clip);
  beginTry(x, flip);
}

void cancelAction() {
  gAct = kActIdle;
}
