/*
  climb-buddy

  A small climbing pet for the M5Stack Core2.
  Tap the left half of the screen to log an attempt (+2 happiness).
  Tap the right half to log a send (+10 happiness).
  The face changes as happiness goes up.
*/

#include <M5Unified.h>

// Happiness runs from 0 to 100. The pet starts in the middle.
int happiness = 50;

// Draw the face, the happiness number, and the two labels.
void drawPet() {
  M5.Display.fillScreen(BLACK);
  M5.Display.setTextSize(3);
  M5.Display.setCursor(110, 70);
  M5.Display.print(happiness > 60 ? "^_^" : happiness > 30 ? "o_o" : "T_T");
  M5.Display.setTextSize(2);
  M5.Display.setCursor(60, 140);
  M5.Display.printf("Happiness: %d", happiness);
  M5.Display.setCursor(20, 210);
  M5.Display.print("ATTEMPT        SEND");
}

// setup() runs once, when the Core2 powers on or resets.
void setup() {
  // M5.begin() starts the screen, touch, and the rest of the board.
  M5.begin();
  drawPet();
}

// loop() runs over and over for as long as the board is on.
void loop() {
  // M5.update() reads the touch screen. Call it every time around loop().
  M5.update();

  // getDetail() is the latest touch.
  // wasPressed() is true only for the moment a finger first lands,
  // so one tap is counted once instead of over and over.
  auto t = M5.Touch.getDetail();
  if (t.wasPressed()) {
    // The screen is 320 pixels wide. x is how far across the tap landed.
    // Left half is an attempt. Right half is a send.
    if (t.x < 160) {
      happiness += 2;
    } else {
      happiness += 10;
    }

    // Keep happiness from going past 100.
    if (happiness > 100) {
      happiness = 100;
    }

    drawPet();
  }
}
