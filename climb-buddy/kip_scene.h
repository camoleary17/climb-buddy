#pragma once

// Kip the goat lives on a mountain.
// Idle: walks back and forth on a ledge. Happy is a fast bounce, okay is a calm walk,
// sad just stands there in the rain.
// Attempt: a hop that does not reach the next ledge.
// Send: climbs onto the ledge above, celebrates, then the mountain repeats
// so there is always another ledge.

#include "scene.h"

bool kipClimbing = false;
uint32_t kipClimbStart = 0;
bool kipHopping = false;
uint32_t kipHopStart = 0;

void kipNotify(bool send) {
  if (send) {
    kipClimbing = true;
    kipClimbStart = millis();
    kipHopping = false;
  } else if (!kipClimbing) {
    kipHopping = true;
    kipHopStart = millis();
  }
}

void kipDraw(M5Canvas &canvas, int mood, uint32_t now) {
  uint16_t sky = moodColor(mood, rgb565(126, 196, 234), rgb565(156, 182, 196), rgb565(116, 124, 132));
  canvas.fillRect(0, 0, 320, kSceneH, sky);

  if (mood == MOOD_HAPPY) {
    drawSun(canvas, 274, 36, 16);
    drawCloud(canvas, 40, 40);
    drawCloud(canvas, 180, 28);
  } else if (mood == MOOD_OKAY) {
    drawCloud(canvas, 60, 36);
  }

  uint16_t farRock = moodColor(mood, rgb565(150, 158, 168), rgb565(132, 138, 146), rgb565(104, 110, 116));
  uint16_t nearRock = moodColor(mood, rgb565(104, 112, 122), rgb565(92, 98, 108), rgb565(78, 82, 90));
  canvas.fillTriangle(-20, 200, 110, 46, 230, 200, farRock);
  canvas.fillTriangle(70, 200, 200, 26, 360, 200, nearRock);
  if (mood == MOOD_HAPPY) {
    canvas.fillTriangle(176, 64, 200, 26, 226, 64, rgb565(244, 248, 252));
  }

  uint16_t ledgeTop = moodColor(mood, rgb565(168, 132, 84), rgb565(140, 116, 84), rgb565(110, 100, 84));
  uint16_t ledgeFace = moodColor(mood, rgb565(110, 84, 56), rgb565(96, 78, 56), rgb565(78, 68, 56));
  drawLedge(canvas, 24, kHighFeet, 250, ledgeTop, ledgeFace);
  drawLedge(canvas, 0, kLowFeet, 320, ledgeTop, ledgeFace);

  bool faceLeft = false;
  int x = 100;
  int feet = kLowFeet;
  int frame = idleFrame(mood, now);

  if (kipClimbing) {
    bool done = false;
    uint32_t duration = mood == MOOD_HAPPY ? 620 : mood == MOOD_SAD ? 1200 : 860;
    feet = climbFeet(kLowFeet, kHighFeet, kipClimbStart, now, duration, done);
    x = 70 + (kHighFeet - feet) / 2;
    faceLeft = false;
    frame = celebrateFrame(now);
    if (done) {
      kipClimbing = false;
    }
  } else if (mood == MOOD_SAD) {
    x = 108;
    feet = kLowFeet + moodBob(mood, now);
  } else {
    int step = mood == MOOD_HAPPY ? 8 : 20;
    x = 16 + walkX(now, step, 170, faceLeft);
    feet = kLowFeet + moodBob(mood, now);
  }

  if (kipHopping && !kipClimbing) {
    bool still = true;
    int hop = hopUp(kipHopStart, now, mood == MOOD_HAPPY ? 30 : 18, 420, still);
    if (!still) {
      kipHopping = false;
    }
    feet -= hop;
  }

  drawFrame(canvas, kip_data[frame], x, feet - kSpritePx, faceLeft);
}
