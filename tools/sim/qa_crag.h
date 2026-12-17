#pragma once

// Included from qa_cases.h, inside namespace sim.
// An open outdoor session sleeps at five minutes. Gym, a closed outdoor
// session, and a version 1 session (mark 0) still sleep at 90 seconds.
// The waits run the way the sleep cases do: the board steps until it sleeps,
// then lightSleep jumps the rest of the wait.

inline void cragRequire(bool ok, const char *what) {
  if (ok) {
    return;
  }
  fprintf(stderr, "crag: %s\n", what);
  exit(1);
}

inline void addCragCases(std::vector<Scenario> &cases) {
  const Seed kip = {1, 50, true};
  const Seed oldSession = {1, 50, true, 0, 0, {2026, 12, 4, 15, 5}, version1OpenSession()};
  const uint8_t dayDim = kLightDay / kDimDivisor;
  const std::vector<Action> openSummary = {tap("log"), wait(200), tap("log.end"), wait(200)};

  History marked;
  historyClear(marked);
  marked.count = 1;
  marked.open = 0;
  marked.sessions[0].mark = (uint16_t)(kHistMinuteValid + 15 * 60 + 5);
  uint16_t minute = marked.sessions[0].mark;
  cragRequire(historyFlipOutdoor(marked), "an open session flips");
  cragRequire(marked.sessions[0].mark == (uint16_t)(minute | kHistOutdoor), "outdoor set, minute kept");
  cragRequire((marked.sessions[0].mark & kHistMinuteMask) == (15 * 60 + 5), "start minute stays 15:05");
  cragRequire(historyFlipOutdoor(marked), "an open session flips back");
  cragRequire(marked.sessions[0].mark == minute, "outdoor cleared, minute kept");
  marked.open = kNoSession;
  marked.sessions[0].mark = (uint16_t)(minute | kHistOutdoor);
  cragRequire(!historyFlipOutdoor(marked), "a closed session does not flip");
  cragRequire(marked.sessions[0].mark == (uint16_t)(minute | kHistOutdoor), "a closed mark stays");
  History none;
  cragRequire(!historyFlipOutdoor(none), "no session does not flip");

  cases.push_back({"the-place-chip-keeps-the-start-minute", kip, join({{
    wait(400), setRtc(2026, 12, 4, 15, 5), wait(400),
    tap("attempt"), wait(300),
    expectText("UP 0:00"),
  }, openSummary, {
    expectText("GYM"), expectNoText("CRAG"), expectText("UP 0:00"),
    tapLabel("GYM"), wait(300),
    expectText("CRAG"), expectNoText("GYM"), expectText("UP 0:00"),
    setRtc(2026, 12, 4, 15, 12), wait(700),
    expectText("UP 0:07"), expectText("CRAG"),
    reboot(), wait(400),
    expectText("UP 0:07"), expectNoText("DEC 4 3:12 PM"),
  }, openSummary, {
    expectText("CRAG"), expectText("UP 0:07"),
    tapLabel("CRAG"), wait(300),
    expectText("GYM"), expectNoText("CRAG"), expectText("UP 0:07"),
  }})});

  cases.push_back({"the-summary-has-no-place-chip-without-a-session", kip, join({{
    wait(400),
  }, openSummary, {
    expectText("END SESSION"), expectText("Attempts 0"),
    expectNoText("GYM"), expectNoText("CRAG"),
  }})});

  cases.push_back({"a-crag-session-stays-awake-past-90-seconds", kip, join({{
    wait(400), tap("attempt"), wait(300),
  }, openSummary, {
    tapLabel("GYM"), wait(300),
    expectText("CRAG"), expectText("UP 0:00"),
    // Past the gym timeout, still dim. Asleep once five minutes are up.
    wait(91000), expectAsleep(false), expectBacklight(dayDim),
    wait(209000), expectAsleep(true), expectBacklight(0),
  }})});

  cases.push_back({"a-closed-outdoor-session-sleeps-at-90-seconds", kip, join({{
    wait(400), tap("attempt"), wait(300),
  }, openSummary, {
    tapLabel("GYM"), wait(200),
    expectText("CRAG"),
    tap("summary.end"), wait(200), tap("summary.end"), wait(300),
    expectNoText("CRAG"), expectNoText("GYM"), expectText("LOG"),
    wait(89000), expectAsleep(false), expectBacklight(dayDim),
    wait(1000), expectAsleep(true), expectBacklight(0),
  }})});

  cases.push_back({"a-version-1-session-sleeps-at-90-seconds", oldSession, {
    wait(500), expectText("DEC 4 3:05 PM"), expectNoText("UP 0:00"), expectAsleep(false),
    wait(89000), expectAsleep(false), expectBacklight(dayDim),
    wait(1500), expectAsleep(true), expectBacklight(0),
  }});
}
