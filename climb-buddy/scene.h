#pragma once

// Shared pieces for every climber's scene.
// The actual places live in dusty_scene.h, kip_scene.h, crag_scene.h, and momo_scene.h.
//
// Drawing goes into an off-screen picture (an M5Canvas), then the whole
// picture is copied to the screen at once. That is double buffering:
// you never see a half-drawn frame, so the animation does not flicker.

#include "pixels.h"
#include "characters.h"

const int MOOD_SAD = 0;
const int MOOD_OKAY = 1;
const int MOOD_HAPPY = 2;

// The scene stops above the ATTEMPT / SEND bar.
const int kSceneH = 192;

// Feet positions. The picture is drawn so its bottom sits on the feet line.
const int kLowFeet = 180;
const int kHighFeet = 108;

inline int moodFromHappiness(int happiness) {
  // Same cutoffs as the first text-face version.
  if (happiness > 60) {
    return MOOD_HAPPY;
  }
  if (happiness > 30) {
    return MOOD_OKAY;
  }
  return MOOD_SAD;
}

inline uint16_t moodColor(int mood, uint16_t happy, uint16_t okay, uint16_t sad) {
  if (mood == MOOD_HAPPY) {
    return happy;
  }
  if (mood == MOOD_OKAY) {
    return okay;
  }
  return sad;
}

// Which face to show. Happy blinks often, sad blinks slowly.
inline int idleFrame(int mood, uint32_t now) {
  int base = kFrameSad;
  uint32_t every = 2400;
  if (mood == MOOD_HAPPY) {
    base = kFrameHappy;
    every = 700;
  } else if (mood == MOOD_OKAY) {
    base = kFrameOkay;
    every = 1400;
  }
  bool blink = (now % every) > every - 140;
  return base + (blink ? 1 : 0);
}

inline int celebrateFrame(uint32_t now) {
  return kFrameCelebrate + ((now / 110) & 1);
}

// Walk back and forth. stepMs is milliseconds per pixel (smaller is faster).
// faceLeft is set when the climber is heading back toward the left.
inline int walkX(uint32_t now, int stepMs, int span, bool &faceLeft) {
  if (span < 1) {
    span = 1;
  }
  if (stepMs < 1) {
    stepMs = 1;
  }
  uint32_t trip = (uint32_t)span * 2;
  uint32_t t = (now / (uint32_t)stepMs) % trip;
  if (t <= (uint32_t)span) {
    faceLeft = false;
    return (int)t;
  }
  faceLeft = true;
  return (int)(trip - t);
}

// Happy bounces. Okay bobs a little. Sad sinks into a slump.
inline int moodBob(int mood, uint32_t now) {
  if (mood == MOOD_SAD) {
    return 8;
  }
  if (mood == MOOD_HAPPY) {
    return ((now / 110) & 1) ? -6 : 0;
  }
  return ((now / 280) & 1) ? -2 : 0;
}

// A short hop used for attempts. Returns how many pixels up, and clears active when done.
inline int hopUp(uint32_t start, uint32_t now, int height, uint32_t duration, bool &active) {
  uint32_t t = now - start;
  if (t >= duration) {
    active = false;
    return 0;
  }
  uint32_t half = duration / 2;
  if (half < 1) {
    half = 1;
  }
  if (t < half) {
    return (int)(t * (uint32_t)height / half);
  }
  return (int)((duration - t) * (uint32_t)height / half);
}

// Move from one feet-line to a higher one, then hold there until duration ends.
// done becomes true after duration, so the caller can snap the scene back.
inline int climbFeet(int fromFeet, int toFeet, uint32_t start, uint32_t now, uint32_t duration, bool &done) {
  uint32_t t = now - start;
  if (t >= duration) {
    done = true;
    return fromFeet;
  }
  done = false;
  uint32_t moveTime = duration * 7 / 10;
  if (moveTime < 1) {
    moveTime = 1;
  }
  if (t >= moveTime) {
    return toFeet;
  }
  return fromFeet + (toFeet - fromFeet) * (int)t / (int)moveTime;
}

inline void drawSun(M5Canvas &canvas, int x, int y, int r) {
  canvas.fillEllipse(x, y, r, r, rgb565(255, 210, 64));
}

inline void drawCloud(M5Canvas &canvas, int x, int y) {
  uint16_t puff = rgb565(244, 248, 252);
  canvas.fillEllipse(x, y, 18, 8, puff);
  canvas.fillEllipse(x + 16, y + 2, 12, 7, puff);
}

inline void drawRain(M5Canvas &canvas, uint32_t now) {
  // Light streak with a dark edge so the drops show on a grey sky.
  uint16_t drop = rgb565(236, 242, 248);
  uint16_t shade = rgb565(62, 70, 82);
  for (int i = 0; i < 28; i++) {
    int x = (i * 37 + 9) % 320;
    int y = (int)((i * 48 + now / 4) % (kSceneH + 20)) - 16;
    canvas.drawLine(x, y, x - 4, y + 16, shade);
    canvas.drawLine(x + 1, y, x - 3, y + 16, drop);
  }
}

inline void drawLedge(M5Canvas &canvas, int x, int y, int w, uint16_t top, uint16_t face) {
  canvas.fillRect(x, y, w, 14, face);
  canvas.fillRect(x, y, w, 4, top);
  canvas.fillRect(x + 18, y - 3, 14, 3, top);
  if (w > 80) {
    canvas.fillRect(x + w - 46, y - 3, 16, 3, top);
  }
}
