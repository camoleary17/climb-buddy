#pragma once

// What is saved across restarts.

#include <M5Unified.h>
#include <Preferences.h>
#include "pet.h"
#include "history.h"
#include "trace.h"

// One blob, one commit: a power cut keeps either the whole old save or the
// whole new one. Firmware before the blob saved each field under its own key.
// Version 3 is this 120-byte image with a 640-byte history tail. The version
// byte is the only change inside the first 120 bytes, so a version 2 pet loads
// with its progress and an empty history.
const uint8_t kSaveVersion = 2;
const uint8_t kSaveVersion3 = 3;
const uint8_t kSaveVersion4 = 4;
const int kV3Bytes = 120 + kHistBytes;
const int kMainBytes = 124 + kHistBytes;
const int kV4Bytes = kMainBytes + sizeof(Journal);
const uint8_t kSaveVersion5 = 5;
const int kV5Bytes = kV4Bytes + sizeof(History::activityDates);
// Version 6 appends workout details to either journal layout in the same
// atomic NVS write. Leave unmodified v4 and v5 saves compact.
const uint8_t kSaveVersion6 = 6;
const int kStateBytes = kV5Bytes + sizeof(WorkoutLog);

// Boot reads and loop writes never overlap. Keep one scratch image off the stack.
static uint8_t stateBuffer[kStateBytes];

inline WorkoutPreset loadWorkoutPreset() {
  Preferences prefs;
  WorkoutPreset preset;
  if (!prefs.begin("climb-buddy",true)) return preset;
  size_t n = prefs.getBytes("workout1",&preset,sizeof(preset));
  prefs.end();
  return n == sizeof(preset) && preset.valid() ? preset : WorkoutPreset{};
}

inline bool saveWorkoutPreset(const WorkoutPreset &preset) {
  TracedPreferences prefs;
  if (!prefs.begin("climb-buddy",false)) return false;
  size_t n = prefs.putBytes("workout1",&preset,sizeof(preset));
  prefs.end();
  return n == sizeof(preset);
}

struct Options {
  bool retry, reminder, sound;
};
Options options = {true, true, true};

inline void loadOptions() {
  Preferences prefs;
  if (!prefs.begin("climb-buddy", true)) return;
  uint8_t flags = prefs.getUChar("options", 7);
  prefs.end();
  options = {bool(flags & 1), bool(flags & 2), bool(flags & 4)};
}

inline bool saveOptions() {
  TracedPreferences prefs;
  if (!prefs.begin("climb-buddy", false)) return false;
  size_t wrote = prefs.putUChar("options", options.retry | (options.reminder << 1) | (options.sound << 2));
  prefs.end();
  return wrote == 1;
}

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

inline bool savePet(const Pet &p, const World &w) {
  TracedPreferences prefs;
  if (!prefs.begin("climb-buddy", false)) {
    return false;
  }
  auto &blob = stateBuffer;
  memset(blob, 0, sizeof(blob));
  Saved saved;
  memset(&saved, 0, sizeof(saved));
  // Continue writing compact v4 unless a clock correction separated the
  // original activity dates from the replay timeline.
  bool separate = memcmp(history.activityDates, history.journal.dates, sizeof(history.activityDates)) != 0;
  saved.version = history.workouts.count ? kSaveVersion6 : separate ? kSaveVersion5 : kSaveVersion4;
  storePet(saved.pet, p);
  saved.world.lastCallYmd = w.lastCallYmd;
  memcpy(blob, &saved, sizeof(saved));
  historyPack(history, blob + sizeof(saved));
  memcpy(blob + kMainBytes, &history.journal, sizeof(Journal));
  if (separate) memcpy(blob + kV4Bytes, history.activityDates, sizeof(history.activityDates));
  size_t size = separate ? kV5Bytes : kV4Bytes;
  if (history.workouts.count) {
    memcpy(blob+size,&history.workouts,sizeof(WorkoutLog));
    size += sizeof(WorkoutLog);
  }
  size_t wrote = prefs.putBytes("state", blob, size);
  prefs.end();
  return wrote == size;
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

// Version 4 adds the open-session journal to version 3 history. Version 2
// kept the pet and world. Older saves kept happiness, the day and session.
inline void loadState(Pet &p, World &w, History &h) {
  p = kNewPet;
  w = {};
  historyClear(h);
  Preferences prefs;
  if (!prefs.begin("climb-buddy", true)) {
    return;
  }
  auto &blob = stateBuffer;
  memset(blob, 0, sizeof(blob));
  size_t got = prefs.getBytes("state", blob, sizeof(blob));
  Saved saved;
  memcpy(&saved, blob, sizeof(saved));
  SavedV1 v1 = {};
  if (got == sizeof(SavedV1)) {
    memcpy(&v1, blob, sizeof(v1));
  }
  const bool workouts = blob[0] == kSaveVersion6 &&
                        (got == kV4Bytes+sizeof(WorkoutLog) || got == kV5Bytes+sizeof(WorkoutLog));
  // The earlier menu firmware used the same version numbers with a smaller
  // pet (no weekRests) in both the head and journal. Identify it by length.
  const int oldJournal = kV3Bytes + 628;
  bool old = (got == oldJournal && blob[0] == kSaveVersion4) ||
             (got == oldJournal + sizeof(h.activityDates) && blob[0] == kSaveVersion5);
  if (workouts || old || (got == kV5Bytes && blob[0] == kSaveVersion5) ||
      ((got == kMainBytes || got == kV4Bytes) && blob[0] == kSaveVersion4) ||
      (got == kV3Bytes && blob[0] == kSaveVersion3) ||
      (got == sizeof(SavedV3) && blob[0] == kSaveVersion)) {
    const bool legacy = old || blob[0] <= kSaveVersion3;
    if (legacy) {
      SavedV3 image;
      memcpy(&image,blob,sizeof(image));
      p = petFromV3(image.pet);
      w = image.world;
    } else {
      p = saved.pet;
      w = saved.world;
    }
    if (got < kV3Bytes) return prefs.end();
    historyUnpack(h, blob + (legacy ? sizeof(SavedV3) : sizeof(Saved)));
    if (workouts) {
      got -= sizeof(WorkoutLog);
      memcpy(&h.workouts,blob+got,sizeof(WorkoutLog));
      if (!h.workouts.valid()) h.workouts = {};
    }
    if (old || got >= kV4Bytes) {
      if (old) {
        PetV3 initial;
        memcpy(&initial,blob+kV3Bytes,sizeof(initial));
        h.journal.initial = petFromV3(initial);
        memcpy(h.journal.dates,blob+kV3Bytes+sizeof(initial),628-sizeof(initial));
      } else memcpy(&h.journal,blob+kMainBytes,sizeof(Journal));
      size_t end = old ? oldJournal : kV4Bytes;
      if (got > end) memcpy(h.activityDates, blob+end, sizeof(h.activityDates));
      else memcpy(h.activityDates, h.journal.dates, sizeof(h.activityDates));
      updateActivityRange(h);
    } else h.journal.first = openEntries(h);
    // The two-byte session mark can make a packed v1 history exceed 640.
    historyMakeRoom(h,0);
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
