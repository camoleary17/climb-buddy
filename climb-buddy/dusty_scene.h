#pragma once

// Dusty the gecko lives on a sun-warmed sandstone wall.
// Idle: scurries along a crack. Happy is quick, with a little tail-bob. Sad basks and barely moves.
// Attempt: a short scramble that slips back down.
// Send: races up to the next crack. The wall then repeats.

#include "scene.h"

bool dustyClimbing = false;
uint32_t dustyClimbStart = 0;
bool dustyHopping = false;
uint32_t dustyHopStart = 0;

void dustyNotify(bool send) {
  if (send) {
    dustyClimbing = true;
    dustyClimbStart = millis();
    dustyHopping = false;
  } else if (!dustyClimbing) {
    dustyHopping = true;
    dustyHopStart = millis();
  }
}

void dustyDraw(M5Canvas &canvas, int mood, uint32_t now) {
  // A strip of sky, then the sandstone wall under it.
  uint16_t sky = moodColor(mood, rgb565(255, 196, 110), rgb565(214, 176, 130), rgb565(128, 128, 132));
  canvas.fillRect(0, 0, 320, 36, sky);
  if (mood == MOOD_HAPPY) {
    drawSun(canvas, 208, 18, 10);
  }

  // Stacked sandstone bands. Two dark cracks are the routes Dusty runs.
  uint16_t bandA = moodColor(mood, rgb565(214, 156, 90), rgb565(186, 142, 96), rgb565(140, 124, 104));
  uint16_t bandB = moodColor(mood, rgb565(196, 132, 72), rgb565(168, 120, 78), rgb565(122, 108, 92));
  uint16_t crack = moodColor(mood, rgb565(92, 58, 40), rgb565(84, 60, 48), rgb565(70, 64, 60));
  for (int i = 0; i < 7; i++) {
    canvas.fillRect(0, 36 + i * 23, 320, 23, (i & 1) ? bandA : bandB);
  }
  canvas.fillRect(0, kHighFeet - 6, 320, 6, crack);
  canvas.fillRect(0, kLowFeet - 6, 320, 6, crack);
  // A few chips in the wall so it is not a flat stripe.
  canvas.fillRect(40, 40, 10, 6, crack);
  canvas.fillRect(220, 70, 16, 5, crack);
  canvas.fillRect(120, 130, 12, 5, crack);

  bool faceLeft = false;
  int x = 80;
  int feet = kLowFeet;
  int frame = idleFrame(mood, now);

  if (dustyClimbing) {
    bool done = false;
    uint32_t duration = mood == MOOD_HAPPY ? 480 : mood == MOOD_SAD ? 1000 : 700;
    feet = climbFeet(kLowFeet, kHighFeet, dustyClimbStart, now, duration, done);
    x = 40 + (now / 30) % 10;
    frame = celebrateFrame(now);
    if (done) {
      dustyClimbing = false;
    }
  } else if (mood == MOOD_SAD) {
    x = 90;
    feet = kLowFeet + moodBob(mood, now);
  } else {
    // Happy scurries. Okay strolls the same crack.
    int step = mood == MOOD_HAPPY ? 6 : 16;
    x = 8 + walkX(now, step, 190, faceLeft);
    feet = kLowFeet + moodBob(mood, now);
  }

  if (dustyHopping && !dustyClimbing) {
    bool still = true;
    int hop = hopUp(dustyHopStart, now, 16, 360, still);
    if (!still) {
      dustyHopping = false;
    }
    feet -= hop;
    x += ((now / 40) & 1) ? 5 : -3;
  }

  drawFrame(canvas, dusty_data[frame], x, feet - kSpritePx, faceLeft);
}
