#pragma once
#include <stdint.h>
#include <algorithm>

enum class Protocol : uint8_t { Repeaters, FourByFour, Hangs, Arc, WarmUp };
enum class WorkoutPage { Choose, Setup, Sets, Ready, Work, Rest, Recovery, Done, Records, Detail };

struct WorkoutPreset {
  uint16_t repeaterSeconds = 60, setRest = 240, arcSeconds = 1200, recovery = 150;
  uint8_t sets = 1, vibrate = 1;

  bool valid() const {
    return repeaterSeconds >= 10 && repeaterSeconds <= 600 && repeaterSeconds%10 == 0 &&
           setRest >= 30 && setRest <= 600 && setRest%30 == 0 &&
           arcSeconds >= 300 && arcSeconds <= 2700 && arcSeconds%300 == 0 &&
           recovery >= 30 && recovery <= 600 && recovery%30 == 0 &&
           sets >= 1 && sets <= 10 && vibrate <= 1;
  }
};
static_assert(sizeof(WorkoutPreset)==10, "Change the preset key when changing its layout");

struct WorkoutRecord {
  uint32_t seconds;
  uint16_t day, minute, rest, sentMask;
  Protocol protocol;
  uint8_t sets, reps, entry;

  int sends() const { return __builtin_popcount(sentMask); }
};
static_assert(sizeof(WorkoutRecord)==16, "Workout record layout changed");

struct Workout : WorkoutPreset {
  Protocol protocol = Protocol::Repeaters;
  WorkoutPage page = WorkoutPage::Choose;
  int rep = 0, set = 1, climbs = 0, sends = 0;
  bool sent[16] = {};
  int seconds = 0, phaseSeconds = 0;
  uint32_t phaseStart = 0, pausedAt = 0, startedAt = 0;
  bool paused = false;

  // Warm-ups use the timer, but stay a distinct activity in the session.
  int warmSeconds = 300;
  bool warmUp() const { return protocol == Protocol::WarmUp; }
  int warmStage() const {
    if (!warmUp() || page != WorkoutPage::Work || !phaseSeconds) return -1;
    return std::min(2,3 * (phaseSeconds-seconds) / phaseSeconds);
  }
  bool circuit() const { return protocol == Protocol::FourByFour; }
  bool active() const {
    return page == WorkoutPage::Ready || page == WorkoutPage::Work ||
           page == WorkoutPage::Rest || page == WorkoutPage::Recovery;
  }
  bool timed() const { return active() && !(circuit() && page == WorkoutPage::Work); }
  int reps() const {
    if (protocol == Protocol::Repeaters) return repeaterSeconds / 10;
    if (protocol == Protocol::Hangs) return 6;
    return 1;
  }
  int duration() const {
    if (warmUp()) return warmSeconds;
    if (circuit()) return setRest;
    if (protocol == Protocol::Arc) return arcSeconds;
    if (protocol == Protocol::Hangs) return 6*10 + 5*120;
    return repeaterSeconds;
  }
  int totalSeconds() const {
    if (circuit()) return (phaseStart-startedAt)/1000;
    if (protocol == Protocol::Repeaters) return sets*repeaterSeconds + (sets-1)*recovery;
    return duration();
  }
  WorkoutRecord result(uint16_t day, uint16_t minute, uint8_t entry) const {
    WorkoutRecord r = {};
    r.day = day;
    r.minute = minute;
    r.entry = entry;
    r.protocol = protocol;
    r.seconds = totalSeconds();
    r.sets = circuit() ? 4 : protocol == Protocol::Repeaters ? sets : 1;
    r.reps = circuit() ? 4 : reps();
    r.rest = circuit() ? setRest : protocol == Protocol::Repeaters ? recovery :
             protocol == Protocol::Hangs ? 120 : 0;
    if (circuit()) for (int i=0; i<16; ++i) if (sent[i]) r.sentMask |= 1u<<i;
    return r;
  }
  void usePlan(const WorkoutRecord &r) {
    protocol = r.protocol;
    if (circuit()) setRest = r.rest;
    if (protocol == Protocol::Arc) arcSeconds = r.seconds;
    if (protocol == Protocol::Repeaters) {
      sets = r.sets;
      recovery = r.rest;
      repeaterSeconds = 10*r.reps;
    }
    page = WorkoutPage::Setup;
  }
  int step() const {
    if (warmUp()) return 60;
    if (circuit()) return 30;
    if (protocol == Protocol::Arc) return 300;
    return 10;
  }
  bool canAdjust(int direction) const {
    int value = duration() + direction*step();
    if (warmUp()) return value >= 60 && value <= 1200;
    if (circuit()) return value >= 30 && value <= 600;
    if (protocol == Protocol::Arc) return value >= 300 && value <= 2700;
    return protocol == Protocol::Repeaters && value >= 10 && value <= 600;
  }
  void adjust(int direction) {
    if (!canAdjust(direction)) return;
    if (warmUp()) { warmSeconds += direction*step(); return; }
    uint16_t &value = circuit() ? setRest : protocol == Protocol::Arc ? arcSeconds : repeaterSeconds;
    value += direction*step();
  }
  void phase(WorkoutPage next, int length, uint32_t now) {
    page = next;
    phaseStart = now;
    seconds = phaseSeconds = length;
  }
  void begin(uint32_t now) {
    paused = false;
    startedAt = now;
    climbs = sends = 0;
    rep = set = 1;
    if (circuit()) phase(WorkoutPage::Work,0,now);
    else phase(WorkoutPage::Ready,5,now);
  }
  void togglePause(uint32_t now) {
    if (paused) {
      phaseStart += now - pausedAt;
      startedAt += now - pausedAt;
    }
    else pausedAt = now;
    paused = !paused;
  }
  void record(bool send, uint32_t now) {
    if (!circuit() || page != WorkoutPage::Work || climbs >= 16) return;
    sent[climbs++] = send;
    if (send) ++sends;
    if (climbs == 16) phase(WorkoutPage::Done,0,now);
    else if (climbs % 4 == 0) phase(WorkoutPage::Rest,setRest,now);
  }
  void undoClimb(uint32_t now) {
    if (!climbs) return;
    if (sent[--climbs]) --sends;
    phase(WorkoutPage::Work,0,now);
  }
  // Advance from scheduled boundaries, including after a slow frame or
  // millis() rollover. A repeater includes its last three seconds off.
  bool tick(uint32_t now) {
    if (paused || !timed()) return false;
    int previous = seconds;
    bool changed = false;
    while (timed()) {
      int elapsed = (now - phaseStart) / 1000;
      if (elapsed < phaseSeconds) {
        seconds = phaseSeconds - elapsed;
        break;
      }
      changed = true;
      uint32_t at = phaseStart + phaseSeconds * 1000u;
      if (circuit()) phase(WorkoutPage::Work,0,at);
      else if (page == WorkoutPage::Work) {
        if (protocol == Protocol::Repeaters) phase(WorkoutPage::Rest,3,at);
        else if (rep < reps()) phase(WorkoutPage::Rest,120,at);
        else phase(WorkoutPage::Done,0,at);
      } else if (page == WorkoutPage::Rest && rep == reps()) {
        if (protocol == Protocol::Repeaters && set < sets) phase(WorkoutPage::Recovery,recovery,at);
        else phase(WorkoutPage::Done,0,at);
      } else {
        if (page == WorkoutPage::Recovery) {
          ++set;
          rep = 1;
        }
        if (page == WorkoutPage::Rest) ++rep;
        int length = warmUp() || protocol == Protocol::Arc ? duration() : protocol == Protocol::Hangs ? 10 : 7;
        phase(WorkoutPage::Work,length,at);
      }
    }
    return changed || seconds != previous;
  }
};
