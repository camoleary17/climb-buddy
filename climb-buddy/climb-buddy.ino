/*
  climb-buddy

  A climbing pet for the M5Stack Core2.
  Pick a climber, then log attempts and sends by tapping the screen.
  Each climber has their own place and moves around in it.

  Tabs:
    characters.h     the list of climbers, and the Piskel picture files
    pixels.h         how a picture is drawn
    scene.h          shared sky, rain, walking, and climbing helpers
    dusty_scene.h    sandstone wall
    kip_scene.h      mountain ledges
    crag_scene.h     forest boulders and a crash pad
    momo_scene.h     jungle tower and vines
*/

#include <M5Unified.h>
#include <Preferences.h>
#include "scene.h"
#include "dusty_scene.h"
#include "kip_scene.h"
#include "crag_scene.h"
#include "momo_scene.h"

// Happiness runs from 0 to 100. The pet starts in the middle.
int happiness = 50;

int characterIndex = 0;
int pickIndex = 0;
bool picking = false;

// Off-screen picture. We draw the whole frame here, then copy it to the display.
M5Canvas canvas(&M5.Display);

const int kScreenW = 320;
const int kMidX = 160;
const int kButtonY = 192;
const int kButtonH = 48;
const uint16_t kHoldMs = 600;

const uint16_t kBar = rgb565(28, 34, 44);
const uint16_t kBarInk = rgb565(244, 241, 234);
const uint16_t kPick = rgb565(36, 120, 72);

bool pressArmed = false;
int pressX = 0;
uint32_t nextFrameAt = 0;

void centerText(const char *text, int x, int y, int w, uint16_t color) {
  canvas.setTextSize(2);
  canvas.setTextColor(color);
  int textWidth = strlen(text) * 12;
  canvas.setCursor(x + (w - textWidth) / 2, y);
  canvas.print(text);
}

void drawBarLabel(const char *text, int x, int w, uint16_t bg) {
  canvas.fillRect(x, kButtonY, w, kButtonH, bg);
  centerText(text, x, kButtonY + 16, w, kBarInk);
}

void drawHud() {
  canvas.fillRect(0, kButtonY, kScreenW, kButtonH, kBar);
  if (picking) {
    const Character &who = kCharacters[pickIndex];
    char line[40];
    snprintf(line, sizeof(line), "%s  %d/%d", who.name, pickIndex + 1, kCharacterCount);
    int textWidth = strlen(line) * 12;
    int x = (kScreenW - textWidth) / 2;
    canvas.fillRoundRect(x - 8, 4, textWidth + 16, 22, 4, kBar);
    canvas.setTextSize(2);
    canvas.setTextColor(kBarInk);
    canvas.setCursor(x, 8);
    canvas.print(line);

    int gap = 4;
    int buttonW = (kScreenW - gap * 2) / 3;
    drawBarLabel("PREV", 0, buttonW, kBar);
    drawBarLabel("PICK", buttonW + gap, buttonW, kPick);
    drawBarLabel("NEXT", (buttonW + gap) * 2, kScreenW - (buttonW + gap) * 2, kBar);
    return;
  }

  char line[24];
  snprintf(line, sizeof(line), "Happiness: %d", happiness);
  int textWidth = strlen(line) * 12;
  canvas.fillRoundRect(6, 4, textWidth + 12, 22, 4, kBar);
  canvas.setTextSize(2);
  canvas.setTextColor(kBarInk);
  canvas.setCursor(12, 8);
  canvas.print(line);

  const char *name = kCharacters[characterIndex].name;
  int nameWidth = strlen(name) * 12;
  canvas.fillRoundRect(kScreenW - nameWidth - 18, 4, nameWidth + 12, 22, 4, kBar);
  canvas.setCursor(kScreenW - nameWidth - 12, 8);
  canvas.print(name);

  drawBarLabel("ATTEMPT", 0, 158, kBar);
  drawBarLabel("SEND", 162, 158, kBar);
}

void drawWorld(uint32_t now) {
  int mood = picking ? MOOD_HAPPY : moodFromHappiness(happiness);
  int who = picking ? pickIndex : characterIndex;
  if (who == 0) {
    dustyDraw(canvas, mood, now);
  } else if (who == 1) {
    kipDraw(canvas, mood, now);
  } else if (who == 2) {
    cragDraw(canvas, mood, now);
  } else {
    momoDraw(canvas, mood, now);
  }
  if (mood == MOOD_SAD && !picking) {
    drawRain(canvas, now);
  }
  drawHud();
  canvas.pushSprite(0, 0);
}

void notifyClimb(bool send) {
  if (characterIndex == 0) {
    dustyNotify(send);
  } else if (characterIndex == 1) {
    kipNotify(send);
  } else if (characterIndex == 2) {
    cragNotify(send);
  } else {
    momoNotify(send);
  }
}

// Preferences stores the choice in the board's flash (NVS).
// It is still there after the power goes off. Happiness is not saved yet.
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
  notifyClimb(send);
}

void onPickButton(int x) {
  if (x < 107) {
    pickIndex = (pickIndex + kCharacterCount - 1) % kCharacterCount;
  } else if (x < 214) {
    characterIndex = pickIndex;
    saveCharacter(characterIndex);
    picking = false;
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

  // The canvas lives in PSRAM (the extra 8MB on the Core2) so a full
  // 320x240 picture does not eat the chip's main memory.
  canvas.setColorDepth(16);
  canvas.setPsram(true);
  if (!canvas.createSprite(kScreenW, 240)) {
    canvas.setPsram(false);
    canvas.createSprite(kScreenW, 240);
  }
  canvas.setTextWrap(false);

  int saved = loadCharacter();
  if (saved >= 0 && saved < kCharacterCount) {
    characterIndex = saved;
    pickIndex = saved;
    picking = false;
  } else {
    picking = true;
    pickIndex = 0;
  }
  drawWorld(millis());
}

// loop() runs over and over for as long as the board is on.
void loop() {
  // M5.update() reads the touch screen. Call it every time around loop().
  M5.update();

  // getDetail() is the latest touch.
  // We wait until the finger lifts before logging a climb, so a hold
  // can open the picker without also counting as an attempt or a send.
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
    }
    if (t.wasReleased() && pressArmed) {
      pressArmed = false;
      logClimb(pressX);
    }
  }

  // About 30 frames a second is plenty for these little moves,
  // and it leaves time for the touch screen to be read in between.
  uint32_t now = millis();
  if (now < nextFrameAt) {
    return;
  }
  nextFrameAt = now + 33;
  drawWorld(now);
}
