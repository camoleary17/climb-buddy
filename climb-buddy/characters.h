#pragma once

// The four climbers. Picture data is generated into generated/*_art.h.
// Feet positions are in the 320x180 scene, under the 20px status bar.
// A feet value is where the bottom of the 80x80 sprite sits.

#include "anim.h"
#include "layout.h"
#include "generated/dusty_art.h"
#include "generated/kip_art.h"
#include "generated/craggy_art.h"
#include "generated/momo_art.h"

const int kMoodSad = 0;
const int kMoodOkay = 1;
const int kMoodHappy = 2;

struct Character {
  const char *name;
  const char *blurb;
  const uint16_t *backgrounds[3];
  ArtClip happy;
  ArtClip happyHop;
  ArtClip okay;
  ArtClip okayAlt;
  ArtClip sad;
  ArtClip sadAlt;
  ArtClip sendClimb;
  ArtClip sendCheer;
  int16_t homeX;
  int16_t homeFeet;
  int16_t paceA;
  int16_t paceB;
  bool paceInPlace;   // monkey and boulder bounce near home instead of crossing the scene
  bool canFlip;       // gecko and goat turn around when they walk left
  uint8_t okayStyle;  // 0 blink in place, 1 slow walk, 2 chalk up, 3 sit
  bool hangOnClimb;   // monkey's climb pose hangs from the branch
  const int16_t *climb; // x, feet (or branch) pairs
  uint8_t climbPoints;
  int16_t topX;
  int16_t topFeet;
};

inline ArtClip clipOf(const ArtFrame *frames, uint8_t count) {
  ArtClip clip;
  clip.frames = frames;
  clip.count = count;
  clip.frameMs = 125;
  return clip;
}

const Character kCharacters[] = {
  {
    "Dusty", "Chalk-dusted gecko",
    { dusty_bg_sad, dusty_bg_okay, dusty_bg_happy },
    clipOf(dusty_fr_happy, dusty_n_happy),
    clipOf(dusty_fr_happy_hop, dusty_n_happy_hop),
    clipOf(dusty_fr_okay, dusty_n_okay),
    clipOf(dusty_fr_okay_alt, dusty_n_okay_alt),
    clipOf(dusty_fr_sad, dusty_n_sad),
    clipOf(dusty_fr_sad_alt, dusty_n_sad_alt),
    clipOf(dusty_fr_send_climb, dusty_n_send_climb),
    clipOf(dusty_fr_send_cheer, dusty_n_send_cheer),
    kDustySpot.homeX, kDustySpot.homeFeet, kDustySpot.paceA, kDustySpot.paceB,
    false, true, 0, false,
    kDustyClimb, sizeof(kDustyClimb) / sizeof(kDustyClimb[0]) / 2,
    kDustySpot.topX, kDustySpot.topFeet
  },
  {
    "Kip", "Goat in a red helmet",
    { kip_bg_sad, kip_bg_okay, kip_bg_happy },
    clipOf(kip_fr_happy, kip_n_happy),
    clipOf(kip_fr_happy_hop, kip_n_happy_hop),
    clipOf(kip_fr_okay, kip_n_okay),
    clipOf(kip_fr_okay_alt, kip_n_okay_alt),
    clipOf(kip_fr_sad, kip_n_sad),
    clipOf(kip_fr_sad_alt, kip_n_sad_alt),
    clipOf(kip_fr_send_climb, kip_n_send_climb),
    clipOf(kip_fr_send_cheer, kip_n_send_cheer),
    kKipSpot.homeX, kKipSpot.homeFeet, kKipSpot.paceA, kKipSpot.paceB,
    false, true, 1, false,
    kKipClimb, sizeof(kKipClimb) / sizeof(kKipClimb[0]) / 2,
    kKipSpot.topX, kKipSpot.topFeet
  },
  {
    "Craggy", "Boulder with a chalk bag",
    { craggy_bg_sad, craggy_bg_okay, craggy_bg_happy },
    clipOf(craggy_fr_happy, craggy_n_happy),
    clipOf(craggy_fr_happy_hop, craggy_n_happy_hop),
    clipOf(craggy_fr_okay, craggy_n_okay),
    clipOf(craggy_fr_okay_alt, craggy_n_okay_alt),
    clipOf(craggy_fr_sad, craggy_n_sad),
    clipOf(craggy_fr_sad_alt, craggy_n_sad_alt),
    clipOf(craggy_fr_send_climb, craggy_n_send_climb),
    clipOf(craggy_fr_send_cheer, craggy_n_send_cheer),
    kCraggySpot.homeX, kCraggySpot.homeFeet, kCraggySpot.paceA, kCraggySpot.paceB,
    true, false, 2, false,
    kCraggyClimb, sizeof(kCraggyClimb) / sizeof(kCraggyClimb[0]) / 2,
    kCraggySpot.topX, kCraggySpot.topFeet
  },
  {
    "Momo", "Monkey with an orange headband",
    { momo_bg_sad, momo_bg_okay, momo_bg_happy },
    clipOf(momo_fr_happy, momo_n_happy),
    clipOf(momo_fr_happy_hop, momo_n_happy_hop),
    clipOf(momo_fr_okay, momo_n_okay),
    clipOf(momo_fr_okay_alt, momo_n_okay_alt),
    clipOf(momo_fr_sad, momo_n_sad),
    clipOf(momo_fr_sad_alt, momo_n_sad_alt),
    clipOf(momo_fr_send_climb, momo_n_send_climb),
    clipOf(momo_fr_send_cheer, momo_n_send_cheer),
    kMomoSpot.homeX, kMomoSpot.homeFeet, kMomoSpot.paceA, kMomoSpot.paceB,
    true, false, 3, true,
    kMomoClimb, sizeof(kMomoClimb) / sizeof(kMomoClimb[0]) / 2,
    kMomoSpot.topX, kMomoSpot.topFeet
  },
};

const int kCharacterCount = sizeof(kCharacters) / sizeof(kCharacters[0]);

inline int moodFromHappiness(int happiness) {
  if (happiness > 60) {
    return kMoodHappy;
  }
  if (happiness > 30) {
    return kMoodOkay;
  }
  return kMoodSad;
}
