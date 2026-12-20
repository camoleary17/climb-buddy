#pragma once
#include <stdint.h>

// One monotonic timer owns the entire break, including game selection.
// All elapsed times use unsigned subtraction so a millis() rollover is safe.
enum class RestPage { Setup, Games, Quiet, Done, Recall, Pairs, Stick, CatchIntro, Catch };
struct RestBreak {
  RestPage page = RestPage::Setup;
  int duration = 180, seconds = 0, total = 0;
  uint32_t startAt = 0, phaseAt = 0, seed = 1;
  const char *result = nullptr;

  bool running() const { return page != RestPage::Setup && page != RestPage::Done; }
  void adjust(int delta) {
    if (duration + delta >= 30 && duration + delta <= 600) duration += delta;
  }
  void begin(uint32_t now, bool extra = false) {
    startAt = now;
    seconds = total = extra ? 30 : duration;
    page = extra ? RestPage::Quiet : RestPage::Games;
    result = nullptr;
    seed ^= now;
  }
  void extend() {
    if (seconds <= 570) {
      seconds += 30;
      total += 30;
    }
  }
  void quiet(const char *message = nullptr) {
    page = RestPage::Quiet;
    result = message;
  }
  void shuffle(int *a, int n) {
    for (int i = n-1; i > 0; --i) {
      seed = 1664525u * seed + 1013904223u;
      int j = (seed >> 16) % (i+1);
      int t = a[i]; a[i] = a[j]; a[j] = t;
    }
  }

  // Beta Recall
  enum Cue { Watch, Retry, Copy, Correct } cue;
  int route[6], length, step, lit;
  void replay(uint32_t now, bool retry = false) {
    cue = retry ? Retry : Watch;
    step = 0;
    lit = -1;
    phaseAt = now;
  }
  void newRoute(uint32_t now, int count) {
    length = count;
    for (int i=0; i<6; ++i) route[i] = i;
    shuffle(route,6);
    replay(now);
  }
  void recall(int i, uint32_t now) {
    if (cue != Copy) return;
    if (route[step] != i) {
      replay(now,true);
    } else {
      lit = i;
      phaseAt = now;
      if (++step == length) cue = Correct;
    }
  }
  bool tickRecall(uint32_t now, uint32_t elapsed) {
    if (cue == Correct) {
      if (elapsed < 550) return false;
      if (length == 5) quiet("3 ROUTES SENT");
      else newRoute(now,length+1);
    } else if (cue == Retry) {
      if (elapsed < 650) return false;
      replay(now);
    } else if (cue == Watch) {
      if (elapsed < 500) return false;
      int i = (elapsed-500)/610;
      if (i >= length) {
        cue = Copy;
        lit = -1;
      } else {
        int next = (elapsed-500)%610 < 460 ? route[i] : -1;
        if (next == lit) return false;
        lit = next;
      }
    } else {
      if (lit < 0 || elapsed < 220) return false;
      lit = -1;
    }
    return true;
  }

  // Gear Pairs
  int cards[8], first, second, found;
  bool revealed(int i) const { return i == first || i == second || (found & (1<<i)); }
  void flip(int i, uint32_t now) {
    if (second >= 0 || revealed(i)) return;
    if (first < 0) first = i;
    else {
      second = i;
      phaseAt = now;
    }
  }

  // Stick It
  enum Motion { Aim, Miss, Jump } motion;
  int ledge, width, marker, flight;
  int markerX() const { return 20+280*marker/1000; }
  int target() const {
    const int centers[] = {580,290,690};
    return centers[ledge];
  }
  void jump(uint32_t now) {
    if (motion != Aim) return;
    motion = marker >= target()-width && marker <= target()+width ? Jump : Miss;
    phaseAt = now;
    flight = 0;
  }
  bool tickStick(uint32_t now, uint32_t elapsed) {
    if (motion == Aim) {
      int t = elapsed*1000u/(1650-110*ledge) % 2000;
      int next = t <= 1000 ? t : 2000-t;
      if (next == marker) return false;
      marker = next;
    } else if (motion == Miss) {
      if (elapsed < 650) return false;
      width = width+45 > 265 ? 265 : width+45;
      motion = Aim;
      marker = 0;
      phaseAt = now;
    } else if (elapsed < 570) {
      flight = elapsed < 500 ? elapsed : 500;
    } else if (++ledge == 3) {
      quiet("3 MOVES STUCK");
    } else {
      width = 115;
      marker = 0;
      motion = Aim;
      phaseAt = now;
    }
    return true;
  }

  void launch(RestPage next, uint32_t now) {
    if (seconds <= 10) return;
    page = next;
    phaseAt = now;
    if (page == RestPage::Recall) newRoute(now,3);
    if (page == RestPage::Pairs) {
      first = second = -1;
      found = 0;
      for (int i=0; i<8; ++i) cards[i] = i%4;
      shuffle(cards,8);
    }
    if (page == RestPage::Stick) {
      motion = Aim;
      marker = ledge = flight = 0;
      width = 115;
    }
  }

  // True only when something visible changed. Expiry takes priority over
  // every game transition, even during a jump or while two cards are up.
  bool tick(uint32_t now) {
    if (!running()) return false;
    int left = total - int((now-startAt)/1000);
    bool changed = seconds != left;
    if (left <= 0) {
      seconds = 0;
      phaseAt = now;
      page = RestPage::Done;
      return true;
    }
    seconds = left;
    if (left <= 10 && (page == RestPage::Games || page == RestPage::CatchIntro)) quiet();
    uint32_t elapsed = now-phaseAt;
    if (page == RestPage::Recall) return tickRecall(now,elapsed) || changed;
    if (page == RestPage::Stick) return tickStick(now,elapsed) || changed;
    if (page == RestPage::Pairs && second >= 0) {
      bool match = cards[first] == cards[second];
      if (elapsed >= (match ? 390u : 790u)) {
        if (match) found |= (1<<first) | (1<<second);
        first = second = -1;
        if (found == 255) quiet("4 PAIRS FOUND");
        return true;
      }
    }
    return changed;
  }
};
