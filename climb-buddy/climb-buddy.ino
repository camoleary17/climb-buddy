/*
  climb-buddy

  A climbing pet for the M5Stack Core2.
  Pick a climber, then log attempts and sends by tapping the screen.

  The pictures are generated from art/ by tools/convert_art.py.
  How a climber moves is in play.h. The list of climbers is in characters.h.
*/

#include <M5Unified.h>
#include <Preferences.h>
#include "play.h"

int happiness = 50;
int characterIndex = 0;
int pickIndex = 0;
bool picking = false;

M5Canvas canvas(&M5.Display);

const int kMidX = 160;
const uint16_t kHoldMs = 500;

bool pressArmed = false;
int pressX = 0;
uint32_t nextFrameAt = 0;

int loadCharacter() {
  Preferences prefs;
  if (!prefs.begin("climb-buddy", true)) {
    return -1;
  }
  int index = prefs.getInt("character", -1);
  prefs.end();
  return index;
}

void saveCharacter(int index) {
  Preferences prefs;
  if (!prefs.begin("climb-buddy", false)) {
    return;
  }
  prefs.putInt("character", index);
  prefs.end();
}

void logClimb(int x) {
  bool send = x >= kMidX;
  if (send) {
    happiness += 10;
  } else {
    happiness += 2;
  }
  if (happiness > 100) {
    happiness = 100;
  }
  if (send) {
    beginSend();
  } else {
    noteAttempt(characterIndex, happiness, millis());
  }
}

void onPickButton(int x) {
  if (x < 107) {
    pickIndex = (pickIndex + kCharacterCount - 1) % kCharacterCount;
  } else if (x < 214) {
    characterIndex = pickIndex;
    saveCharacter(characterIndex);
    picking = false;
    cancelAction();
  } else {
    pickIndex = (pickIndex + 1) % kCharacterCount;
  }
}

// setup() runs once, when the Core2 powers on or resets.
void setup() {
  M5.begin();
  M5.Display.setTextWrap(false);
  // A short tap logs a climb. A longer press opens the picker instead.
  M5.Touch.setHoldThresh(kHoldMs);

  // Draw into this off-screen picture, then copy it to the display in one
  // step so the animation does not flicker. It lives in PSRAM.
  canvas.setColorDepth(16);
  canvas.setPsram(true);
  if (!canvas.createSprite(kScreenW, kScreenH)) {
    canvas.setPsram(false);
    canvas.createSprite(kScreenW, kScreenH);
  }
  canvas.setTextWrap(false);

  int saved = loadCharacter();
  if (saved >= 0 && saved < kCharacterCount) {
    characterIndex = saved;
    pickIndex = saved;
  } else {
    picking = true;
    pickIndex = 0;
  }
  drawWorld(canvas, picking ? pickIndex : characterIndex, happiness, picking, millis());
}

// loop() runs over and over for as long as the board is on.
void loop() {
  M5.update();

  // getDetail() is the latest touch.
  // Wait until the finger lifts before logging a climb, so a hold can open
  // the picker without also counting as an attempt or a send.
  auto t = M5.Touch.getDetail();
  if (picking) {
    if (t.wasPressed() && t.y >= kButtonY) {
      onPickButton(t.x);
    }
  } else {
    if (t.wasPressed()) {
      pressArmed = true;
      pressX = t.x;
    }
    if (t.wasHold() && pressArmed) {
      pressArmed = false;
      pickIndex = characterIndex;
      picking = true;
      cancelAction();
    }
    if (t.wasReleased() && pressArmed) {
      pressArmed = false;
      logClimb(pressX);
    }
  }

  uint32_t now = millis();
  if (now < nextFrameAt) {
    return;
  }
  nextFrameAt = now + 33;
  drawWorld(canvas, picking ? pickIndex : characterIndex, happiness, picking, now);
}
