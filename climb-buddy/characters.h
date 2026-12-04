#pragma once

// The climbers you can pick.
//
// dusty.h, kip.h, crag.h, and momo.h are picture data in the format Piskel
// writes from Export > Others > C file. To change a drawing, export from
// Piskel and replace that file. How they move, and the place they live,
// is in the matching *_scene.h file. See "Adding a character" in the README.
//
// Each file holds 8 frames, in this order:
//   0 sad
//   1 sad, eyes closed
//   2 okay
//   3 okay, eyes closed
//   4 happy
//   5 happy, eyes closed
//   6 celebrate (played when a send is logged)
//   7 celebrate, second frame
//
// Include each picture file from this tab only. Piskel marks the arrays
// static, which means the sketch can see them from here and nowhere else.

#include "dusty.h"
#include "kip.h"
#include "crag.h"
#include "momo.h"

#if DUSTY_FRAME_WIDTH != 32 || DUSTY_FRAME_HEIGHT != 32 || DUSTY_FRAME_COUNT != 8
#error Dusty needs 8 frames of 32 by 32. See "Adding a character" in the README.
#endif
#if KIP_FRAME_WIDTH != 32 || KIP_FRAME_HEIGHT != 32 || KIP_FRAME_COUNT != 8
#error Kip needs 8 frames of 32 by 32. See "Adding a character" in the README.
#endif
#if CRAG_FRAME_WIDTH != 32 || CRAG_FRAME_HEIGHT != 32 || CRAG_FRAME_COUNT != 8
#error Crag needs 8 frames of 32 by 32. See "Adding a character" in the README.
#endif
#if MOMO_FRAME_WIDTH != 32 || MOMO_FRAME_HEIGHT != 32 || MOMO_FRAME_COUNT != 8
#error Momo needs 8 frames of 32 by 32. See "Adding a character" in the README.
#endif

// Where each pose starts in the 8 frames above.
const int kFrameSad = 0;
const int kFrameOkay = 2;
const int kFrameHappy = 4;
const int kFrameCelebrate = 6;

struct Character {
  const char *name;
  const char *blurb;
  // frames[frame number][y * 32 + x] is one Piskel pixel.
  const uint32_t (*frames)[32 * 32];
};

// The picker shows these in order. Copy a line to add a climber.
// kCharacterCount updates itself from the length of the list.
const Character kCharacters[] = {
  { "Dusty", "Chalk-dusted gecko", dusty_data },
  { "Kip", "Goat in a red helmet", kip_data },
  { "Crag", "Boulder with a chalk bag", crag_data },
  { "Momo", "Monkey with an orange headband", momo_data },
};

const int kCharacterCount = sizeof(kCharacters) / sizeof(kCharacters[0]);
