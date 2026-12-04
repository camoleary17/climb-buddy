#pragma once

#include <stdint.h>

// Where each climber stands, walks, and climbs.
//
// These numbers are in the 320x180 background picture, not the full
// 320x240 screen. The status bar takes the top 20 pixels and the buttons
// take the bottom 40, and the background is drawn between them.
//
// homeX, homeFeet: center of the sprite, and the line their feet stand on.
// paceA, paceB: left and right ends of a walk.
// climb: x, y pairs from the ground up to the high spot. For Momo the y
// values are the branch they hang from, not their feet.
// topX, topFeet: where the cheer pose lands.
//
// Dusty's canyon, Momo's branches, and Craggy's crash pad are being
// redrawn. When a new PNG arrives, put it in art/backgrounds/ with the
// same name (320x180), change the numbers in this file if the footholds
// moved, then run:
//
//   python3 tools/convert_art.py
//
// The PNG file names stay gecko, goat, boulder, and monkey.
// boulder is Craggy.

struct Spot {
  int16_t homeX;
  int16_t homeFeet;
  int16_t paceA;
  int16_t paceB;
  int16_t topX;
  int16_t topFeet;
};

const int16_t kDustyClimb[] = {160, 163, 132, 152, 102, 136, 76, 124};
const Spot kDustySpot = {160, 163, 130, 200, 66, 122};

const int16_t kKipClimb[] = {200, 114, 208, 100, 214, 86, 220, 76};
const Spot kKipSpot = {170, 114, 110, 250, 222, 76};

const int16_t kCraggyClimb[] = {170, 150, 185, 118, 198, 90, 210, 66};
const Spot kCraggySpot = {95, 152, 80, 120, 214, 64};

const int16_t kMomoClimb[] = {84, 96, 72, 84, 62, 74, 78, 72, 98, 74};
const Spot kMomoSpot = {80, 143, 70, 100, 112, 69};
