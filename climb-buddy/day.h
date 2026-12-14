#pragma once

// What is saved across restarts.

#include <M5Unified.h>
#include <Preferences.h>
#include "pet.h"
#include "history.h"
#include "trace.h"

// One blob, one commit: a power cut keeps either the whole old save or the
// whole new one. Firmware before the blob saved each field under its own key.
// Version 2 is the 120-byte pet. Version 3 is that image plus a 640-byte
// history tail; the version byte is the only change inside the first 120
// bytes, so a version 2 pet loads with its progress and an empty history.
// Version 4 adds the week's protected-rest count, so the pet image is 124
// bytes and the history tail starts later. History records are unchanged.
// A version 3 save loads with that count at 0.
const uint8_t kSaveVersion = 2;
const uint8_t kSaveVersion3 = 3;
const uint8_t kSaveVersion4 = 4;

// The version 2 and 3 pet, without the rest-day count.
struct StatsV3 {
  int streak;
  int bestStreak;
  int totalAttempts;
  int totalSends;
  int totalLogs;
  int weekStartYmd;
  int weekGain;
  int bestWeek;
};

struct PetV3 {
  int happiness;
  Progress progress;
  Session session;
  Growth growth;
  StatsV3 stats;
  Energy energy;
};

struct SavedV3 {
  uint8_t version;
  PetV3 pet;
  World world;
};
static_assert(sizeof(SavedV3) == 120, "version 3 image changed size");

struct Saved {
  uint8_t version;
  Pet pet;
  World world;
};
// The bytes on flash. A change of layout needs a new kSaveVersion.
static_assert(sizeof(Saved) == 124, "Saved changed size");
static_assert(sizeof(Pet) == sizeof(PetV3) + sizeof(int), "rest count is one int on the pet");

const int kStateBytes = sizeof(Saved) + kHistBytes;
const int kSaveV3Bytes = sizeof(SavedV3) + kHistBytes;

// Version 1 kept one pet: the climber's happiness, day, and session.
struct SavedV1 {
  uint8_t version;
  int happiness;
  Progress progress;
  Session session;
};
static_assert(sizeof(SavedV1) == 68, "SavedV1 changed size");

// Field by field, so the padding stays the 0 it was set to and not whatever a
// copied struct carried. NVS compares the bytes to skip unchanged saves.
inline void storePet(Pet &to, const Pet &from) {
  to.happiness = from.happiness;
  to.progress.ymd = from.progress.ymd;
  to.progress.gained = from.progress.gained;
  to.progress.protectedDay = from.progress.protectedDay;
  to.progress.attempts = from.progress.attempts;
  to.progress.sends = from.progress.sends;
  to.progress.warm = from.progress.warm;
  to.progress.train = from.progress.train;
  to.progress.endure = from.progress.endure;
  to.progress.rest = from.progress.rest;
  to.session.attempts = from.session.attempts;
  to.session.sends = from.session.sends;
  to.session.warm = from.session.warm;
  to.session.train = from.session.train;
  to.session.endure = from.session.endure;
  to.session.rest = from.session.rest;
  to.growth.bornYmd = from.growth.bornYmd;
  to.growth.loggedDays = from.growth.loggedDays;
  to.growth.stage = from.growth.stage;
  to.stats.streak = from.stats.streak;
  to.stats.bestStreak = from.stats.bestStreak;
  to.stats.totalAttempts = from.stats.totalAttempts;
  to.stats.totalSends = from.stats.totalSends;
  to.stats.totalLogs = from.stats.totalLogs;
  to.stats.weekStartYmd = from.stats.weekStartYmd;
  to.stats.weekGain = from.stats.weekGain;
  to.stats.bestWeek = from.stats.bestWeek;
  to.stats.weekRests = from.stats.weekRests;
  to.energy.level = from.energy.level;
}

inline void storePetV3(PetV3 &to, const Pet &from) {
  to.happiness = from.happiness;
  to.progress = from.progress;
  to.session = from.session;
  to.growth = from.growth;
  to.stats.streak = from.stats.streak;
  to.stats.bestStreak = from.stats.bestStreak;
  to.stats.totalAttempts = from.stats.totalAttempts;
  to.stats.totalSends = from.stats.totalSends;
  to.stats.totalLogs = from.stats.totalLogs;
  to.stats.weekStartYmd = from.stats.weekStartYmd;
  to.stats.weekGain = from.stats.weekGain;
  to.stats.bestWeek = from.stats.bestWeek;
  to.energy = from.energy;
}

inline Pet petFromV3(const PetV3 &from) {
  Pet to = {};
  to.happiness = from.happiness;
  to.progress = from.progress;
  to.session = from.session;
  to.growth = from.growth;
  to.stats.streak = from.stats.streak;
  to.stats.bestStreak = from.stats.bestStreak;
  to.stats.totalAttempts = from.stats.totalAttempts;
  to.stats.totalSends = from.stats.totalSends;
  to.stats.totalLogs = from.stats.totalLogs;
  to.stats.weekStartYmd = from.stats.weekStartYmd;
  to.stats.weekGain = from.stats.weekGain;
  to.stats.bestWeek = from.stats.bestWeek;
  to.stats.weekRests = 0;
  to.energy = from.energy;
  return to;
}

inline void savePet(const Pet &p, const World &w) {
  TracedPreferences prefs;
  if (!prefs.begin("climb-buddy", false)) {
    return;
  }
  static uint8_t blob[kStateBytes];
  memset(blob, 0, sizeof(blob));
  Saved saved;
  memset(&saved, 0, sizeof(saved));
  saved.version = kSaveVersion4;
  storePet(saved.pet, p);
  saved.world.lastCallYmd = w.lastCallYmd;
  memcpy(blob, &saved, sizeof(saved));
  historyPack(history, blob + sizeof(saved));
  prefs.putBytes("state", blob, sizeof(blob));
  prefs.end();
}

// Older saves kept only the day, so a logged day counts as this firmware
// counts a day's logs: one logged day, a streak of 1, the day's points this
// week, and its counts in the totals. An unlogged day counts nothing.
inline void countSavedDay(Pet &p) {
  const Progress &day = p.progress;
  if (!day.protectedDay) {
    return;
  }
  if (day.ymd != 0) {
    relabel(p, day.ymd);
  }
  growOnLog(p.growth, true);
  p.stats.streak = 1;
  p.stats.bestStreak = 1;
  p.stats.weekGain = day.gained;
  p.stats.bestWeek = day.gained;
  p.stats.totalAttempts = day.attempts;
  p.stats.totalSends = day.sends;
  p.stats.totalLogs = day.attempts + day.sends + day.warm + day.train + day.endure + day.rest;
}

// The pet starts new, and a save fills in what it kept: version 4 the pet
// (including the week's rest count), the world, and the history, version 3
// the same with the count at 0, version 2 the pet and the world, and older
// saves the happiness, the day, and the session. History starts empty unless
// the blob is a whole version 3 or 4.
inline void loadState(Pet &p, World &w, History &h) {
  p = kNewPet;
  w = {};
  historyClear(h);
  Preferences prefs;
  if (!prefs.begin("climb-buddy", true)) {
    return;
  }
  static uint8_t blob[kStateBytes];
  memset(blob, 0, sizeof(blob));
  size_t got = prefs.getBytes("state", blob, sizeof(blob));
  SavedV1 v1 = {};
  if (got == sizeof(SavedV1)) {
    memcpy(&v1, blob, sizeof(v1));
  }
  if (got == kStateBytes && blob[0] == kSaveVersion4) {
    Saved saved;
    memcpy(&saved, blob, sizeof(saved));
    p = saved.pet;
    w = saved.world;
    historyUnpack(h, blob + sizeof(Saved));
  } else if (got == kSaveV3Bytes && blob[0] == kSaveVersion3) {
    SavedV3 saved;
    memcpy(&saved, blob, sizeof(saved));
    p = petFromV3(saved.pet);
    w = saved.world;
    historyUnpack(h, blob + sizeof(SavedV3));
  } else if (got == sizeof(SavedV3) && blob[0] == kSaveVersion) {
    SavedV3 saved;
    memcpy(&saved, blob, sizeof(saved));
    p = petFromV3(saved.pet);
    w = saved.world;
  } else if (got == sizeof(SavedV1) && v1.version == 1) {
    p.happiness = v1.happiness;
    p.progress = v1.progress;
    p.session = v1.session;
    countSavedDay(p);
  } else {
    p.happiness = prefs.getInt("happy", p.happiness);
    p.progress.ymd = prefs.getInt("ymd", 0);
    p.progress.gained = prefs.getInt("gained", 0);
    p.progress.protectedDay = prefs.getUChar("prot", 0) != 0;
    p.progress.attempts = prefs.getInt("dA", 0);
    p.progress.sends = prefs.getInt("dS", 0);
    p.progress.warm = prefs.getInt("dW", 0);
    p.progress.train = prefs.getInt("dT", 0);
    p.progress.endure = prefs.getInt("dE", 0);
    p.progress.rest = prefs.getInt("dR", 0);
    countSavedDay(p);
  }
  prefs.end();
}

inline void loadPet(Pet &p, World &w) { loadState(p, w, history); }
