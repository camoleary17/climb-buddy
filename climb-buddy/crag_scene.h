#pragma once

// Crag the boulder creature lives at a forest bouldering spot.
// Idle: waddles along the crash pad. Happy rolls faster. Sad sits.
// Attempt: a little chalk-up hop that stays on the pad.
// Send: tops out on the mossy boulder, celebrates, then the problem resets.

#include "scene.h"

bool cragClimbing = false;
uint32_t cragClimbStart = 0;
bool cragHopping = false;
uint32_t cragHopStart = 0;

void cragNotify(bool send) {
  if (send) {
    cragClimbing = true;
    cragClimbStart = millis();
    cragHopping = false;
  } else if (!cragClimbing) {
    cragHopping = true;
    cragHopStart = millis();
  }
}

void cragDraw(M5Canvas &canvas, int mood, uint32_t now) {
  uint16_t sky = moodColor(mood, rgb565(150, 198, 214), rgb565(140, 170, 176), rgb565(120, 128, 124));
  canvas.fillRect(0, 0, 320, kSceneH, sky);

  uint16_t canopy = moodColor(mood, rgb565(46, 120, 58), rgb565(48, 100, 60), rgb565(48, 72, 56));
  uint16_t trunk = rgb565(92, 64, 40);
  canvas.fillEllipse(40, 36, 50, 28, canopy);
  canvas.fillEllipse(160, 24, 70, 26, canopy);
  canvas.fillEllipse(280, 40, 56, 30, canopy);
  canvas.fillRect(28, 40, 16, 150, trunk);
  canvas.fillRect(250, 48, 18, 144, trunk);

  // The boulder they are trying, with a mossy cap.
  uint16_t rock = moodColor(mood, rgb565(120, 124, 118), rgb565(110, 112, 108), rgb565(96, 98, 96));
  uint16_t moss = moodColor(mood, rgb565(70, 140, 64), rgb565(60, 110, 58), rgb565(54, 84, 56));
  canvas.fillEllipse(196, 128, 78, 52, rock);
  canvas.fillEllipse(180, 108, 36, 16, moss);
  canvas.fillEllipse(220, 116, 18, 10, moss);

  // Crash pad along the ground.
  uint16_t pad = moodColor(mood, rgb565(36, 104, 186), rgb565(40, 90, 150), rgb565(48, 70, 100));
  uint16_t padTop = moodColor(mood, rgb565(90, 160, 220), rgb565(80, 130, 180), rgb565(70, 100, 130));
  canvas.fillRect(16, kLowFeet - 8, 288, 28, pad);
  canvas.fillRect(28, kLowFeet - 2, 264, 10, padTop);

  bool faceLeft = false;
  int x = 70;
  int feet = kLowFeet;
  int frame = idleFrame(mood, now);

  if (cragClimbing) {
    bool done = false;
    uint32_t duration = mood == MOOD_HAPPY ? 700 : mood == MOOD_SAD ? 1300 : 960;
    feet = climbFeet(kLowFeet, 118, cragClimbStart, now, duration, done);
    x = 150;
    faceLeft = false;
    frame = celebrateFrame(now);
    if (done) {
      cragClimbing = false;
    }
  } else if (mood == MOOD_SAD) {
    x = 78;
    feet = kLowFeet + moodBob(mood, now);
  } else {
    int step = mood == MOOD_HAPPY ? 14 : 28;
    x = 24 + walkX(now, step, 120, faceLeft);
    // Extra squash on the "down" step so the waddle reads as a roll.
    int roll = moodBob(mood, now);
    if (mood == MOOD_HAPPY && ((now / 110) & 1)) {
      roll += 3;
    }
    feet = kLowFeet + roll;
  }

  if (cragHopping && !cragClimbing) {
    bool still = true;
    int hop = hopUp(cragHopStart, now, 12, 460, still);
    if (!still) {
      cragHopping = false;
    }
    feet -= hop;
  }

  drawFrame(canvas, crag_data[frame], x, feet - kSpritePx, faceLeft);
}
