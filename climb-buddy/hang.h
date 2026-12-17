#pragma once

// Training opens a hangboard. Seven seconds hanging, three seconds resting,
// then hanging again, until the sheet closes. The motor pulses once when the
// sheet opens and once at each later edge. The timer is RAM only, so a reboot
// clears it. Saved has no free byte left.

#include "presence.h"

void setBuzz(uint8_t level);
extern Presence presence;

const uint32_t kHangMs = 7000;
const uint32_t kHangRestMs = 3000;

enum class HangPhase { Hang, Rest };

struct HangClock {
  bool armed;
  HangPhase phase;
  uint32_t due;
};

static HangClock hangClock = {};

// On, then off, before the caller returns. A loop that also ends a call can
// check the motor as soon as this returns, and it has to be stopped.
inline void pulseHang(void) {
  // The evening call owns setBuzz until it hangs up.
  if (presence == Presence::Calling) {
    return;
  }
  setBuzz(kBuzzLevel);
  setBuzz(0);
}

inline void armHang(uint32_t now) {
  hangClock.armed = true;
  hangClock.phase = HangPhase::Hang;
  hangClock.due = now + kHangMs;
  pulseHang();
}

inline void cancelHang(void) {
  hangClock.armed = false;
}

// Signed, so a deadline that has wrapped past millis() stays in the future
// until it arrives, the same way the frame clock is read.
inline int32_t hangLeftMs(uint32_t now) {
  return (int32_t)(hangClock.due - now);
}

inline bool hangShowingHang(void) {
  return hangClock.phase != HangPhase::Rest;
}

// Whole seconds left in the phase, so the sheet reads 7 at the open.
inline int hangWholeSeconds(uint32_t now) {
  int32_t left = hangClock.armed ? hangLeftMs(now) : 0;
  if (left < 0) {
    left = 0;
  }
  return (int)((left + 999) / 1000);
}

// One pulse per edge, not per frame. A sheet that has closed disarms the
// timer, including after a call that already closed it.
inline void stepHang(uint32_t now, bool showing) {
  if (!hangClock.armed) {
    return;
  }
  if (!showing) {
    hangClock.armed = false;
    return;
  }
  int steps = 0;
  while (hangLeftMs(now) <= 0 && steps < 8) {
    if (hangClock.phase == HangPhase::Hang) {
      hangClock.phase = HangPhase::Rest;
      hangClock.due += kHangRestMs;
    } else {
      hangClock.phase = HangPhase::Hang;
      hangClock.due += kHangMs;
    }
    pulseHang();
    steps++;
  }
}

// How long light sleep may run before the next edge. The RC clock can run
// slow, so a wait longer than 10 ms stops a sixteenth short, as the call's
// timer does, and the next sleep covers what that left. No timer when none
// is armed.
inline uint64_t hangSleepUs(uint32_t now) {
  if (!hangClock.armed) {
    return M5.Power.sleep_no_timer;
  }
  int32_t left = hangLeftMs(now);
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
inline void creditHangSleep(uint32_t advancedMs, uint32_t requestedMs, int rtcSec, bool timerWake) {
  if (!hangClock.armed || requestedMs == 0) {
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
  hangClock.due -= credit;
}
