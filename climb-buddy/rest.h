#pragma once

// A logged attempt buzzes the motor once, three minutes later. Another
// attempt starts those three minutes over. A send, an undo, and ending the
// session cancel it. The timer is RAM only, so a reboot clears it. Saved has
// no free byte left, so the rest is always three minutes.

#include "presence.h"

void setBuzz(uint8_t level);
extern Presence presence;

const uint32_t kRestMs = 180000;

struct RestTimer {
  bool armed;
  int entry;
  bool pulsing;
  uint32_t pulseStart;
  uint32_t due;
};

static RestTimer restTimer = {};

inline void armRest(uint32_t now, int entry) {
  restTimer.entry = entry;
  restTimer.armed = true;
  restTimer.due = now + kRestMs;
}

inline void cancelRest(void) {
  restTimer.armed = false;
  if (restTimer.pulsing) {
    restTimer.pulsing = false;
    if (presence != Presence::Calling) setBuzz(0);
  }
}

// Signed, so a deadline that has wrapped past millis() stays in the future
// until it arrives, the same way the frame clock is read.
inline int32_t restLeftMs(uint32_t now) {
  return (int32_t)(restTimer.due - now);
}

// The motor needs a real pulse, including when a timer woke the sleeping board.
const uint32_t kReminderPulseMs = 240;
inline void stepRest(uint32_t now) {
  if (restTimer.pulsing && (presence == Presence::Calling || now-restTimer.pulseStart >= kReminderPulseMs)) {
    restTimer.pulsing = false;
    if (presence != Presence::Calling) setBuzz(0);
  }
  if (!restTimer.armed || restLeftMs(now) > 0) {
    return;
  }
  restTimer.armed = false;
  // The evening call owns setBuzz until it hangs up.
  if (presence == Presence::Calling) {
    return;
  }
  restTimer.pulsing = true;
  restTimer.pulseStart = now;
  setBuzz(kBuzzLevel);
}

// How long light sleep may run before the buzz. The RC clock can run slow,
// so a wait longer than 10 ms stops a sixteenth short, as the call's timer
// does, and the next sleep covers what that left. No timer when none is armed.
inline uint64_t restSleepUs(uint32_t now) {
  if (!restTimer.armed) {
    return M5.Power.sleep_no_timer;
  }
  int32_t left = restLeftMs(now);
  if (left <= 1) {
    return 1000;
  }
  uint32_t wait = (uint32_t)left;
  if (wait > 10) {
    wait = wait - wait / 16 - 1;
  }
  if (wait < 1) {
    wait = 1;
  }
  return (uint64_t)wait * 1000ULL;
}

// millis() stops during light sleep on a Core2. The sim's clock keeps
// running, so this moves the deadline only when millis() stood still.
inline void creditRestSleep(uint32_t advancedMs, uint32_t requestedMs, int rtcSec, bool timerWake) {
  if (!restTimer.armed || requestedMs == 0) {
    return;
  }
  if (advancedMs > 0 && advancedMs + advancedMs >= requestedMs) {
    return;
  }
  uint32_t credit = 0;
  if (timerWake && requestedMs > advancedMs) {
    credit = requestedMs - advancedMs;
  } else if (rtcSec > 0) {
    uint32_t wallMs = (uint32_t)rtcSec * 1000u;
    if (wallMs > advancedMs) {
      credit = wallMs - advancedMs;
    }
  }
  restTimer.due -= credit;
}
