#pragma once

// Momo the monkey lives on a limestone tower in the trees, Tonsai-style.
// Idle: swings between two vines. Happy swings faster and higher. Sad hangs still.
// Attempt: a bigger swing that does not stick the next branch.
// Send: swings up to the higher branch, then the canopy repeats.

#include "scene.h"

bool momoClimbing = false;
uint32_t momoClimbStart = 0;
bool momoTrying = false;
uint32_t momoTryStart = 0;

void momoNotify(bool send) {
  if (send) {
    momoClimbing = true;
    momoClimbStart = millis();
    momoTrying = false;
  } else if (!momoClimbing) {
    momoTrying = true;
    momoTryStart = millis();
  }
}

void drawVine(M5Canvas &canvas, int x, int y0, int y1, int mood, uint32_t now) {
  uint16_t vine = moodColor(mood, rgb565(36, 120, 48), rgb565(40, 96, 52), rgb565(40, 70, 48));
  int swayAmount = mood == MOOD_HAPPY ? 6 : mood == MOOD_SAD ? 1 : 3;
  for (int y = y0; y < y1; y += 6) {
    int sway = 0;
    if (mood != MOOD_SAD) {
      sway = (int)((y / 6 + now / 80) % (uint32_t)(swayAmount * 2 + 1)) - swayAmount;
    }
    canvas.fillRect(x + sway, y, 4, 6, vine);
  }
}

void momoDraw(M5Canvas &canvas, int mood, uint32_t now) {
  uint16_t sky = moodColor(mood, rgb565(110, 200, 196), rgb565(120, 170, 168), rgb565(116, 128, 128));
  canvas.fillRect(0, 0, 320, kSceneH, sky);

  uint16_t leaf = moodColor(mood, rgb565(28, 110, 52), rgb565(32, 90, 52), rgb565(36, 70, 48));
  canvas.fillEllipse(30, 18, 40, 16, leaf);
  canvas.fillEllipse(120, 12, 50, 16, leaf);
  canvas.fillEllipse(230, 20, 46, 18, leaf);
  canvas.fillEllipse(300, 14, 36, 14, leaf);

  // Limestone tower with small pockets.
  uint16_t tower = moodColor(mood, rgb565(186, 184, 150), rgb565(160, 158, 136), rgb565(130, 130, 120));
  uint16_t pocket = moodColor(mood, rgb565(120, 124, 100), rgb565(110, 112, 96), rgb565(90, 92, 84));
  canvas.fillRoundRect(188, 24, 92, 168, 10, tower);
  canvas.fillEllipse(214, 60, 8, 6, pocket);
  canvas.fillEllipse(246, 96, 10, 7, pocket);
  canvas.fillEllipse(220, 140, 8, 6, pocket);

  uint16_t branch = rgb565(96, 62, 36);
  canvas.fillRect(0, kHighFeet - 8, 210, 8, branch);
  canvas.fillRect(20, kLowFeet - 8, 250, 8, branch);
  drawVine(canvas, 36, 8, kLowFeet, mood, now);
  drawVine(canvas, 250, 8, kLowFeet, mood, now);

  bool trying = false;
  if (momoTrying) {
    if (now - momoTryStart > 520) {
      momoTrying = false;
    } else {
      trying = true;
    }
  }

  bool faceLeft = false;
  int x = 40;
  int feet = kLowFeet;
  int frame = idleFrame(mood, now);

  if (momoClimbing) {
    bool done = false;
    uint32_t duration = mood == MOOD_HAPPY ? 640 : mood == MOOD_SAD ? 1200 : 900;
    feet = climbFeet(kLowFeet, kHighFeet, momoClimbStart, now, duration, done);
    x = 150;
    frame = celebrateFrame(now);
    if (done) {
      momoClimbing = false;
    }
  } else if (mood == MOOD_SAD && !trying) {
    x = 28;
    feet = kLowFeet + 6;
  } else {
    int step = mood == MOOD_HAPPY || trying ? 7 : 18;
    int span = trying ? 160 : 130;
    int along = walkX(now, step, span, faceLeft);
    x = 16 + along;
    // A swing is higher at the ends and lower in the middle.
    int mid = span / 2;
    int dist = along - mid;
    if (dist < 0) {
      dist = -dist;
    }
    int lift = dist / (mood == MOOD_HAPPY || trying ? 3 : 5);
    feet = kLowFeet - lift + (mood == MOOD_SAD ? 6 : moodBob(mood, now));
  }

  drawFrame(canvas, momo_data[frame], x, feet - kSpritePx, faceLeft);
}
