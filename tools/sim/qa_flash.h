#pragma once

// Included from qa_cases.h, inside namespace sim.
// Another try at the same problem, and a send with no tries of that grade.

inline void flashRequire(bool ok, const char *what) {
  if (ok) {
    return;
  }
  fprintf(stderr, "flash: %s\n", what);
  exit(1);
}

inline int flashGrade(bool rope, const char *want) {
  char name[8];
  for (int i = 0; i < gradeCount(rope); i++) {
    gradeName(rope, i, name, sizeof(name));
    if (strcmp(name, want) == 0) {
      return i;
    }
  }
  fprintf(stderr, "flash: no grade %s\n", want);
  exit(1);
}

inline void addFlashCases(std::vector<Scenario> &cases) {
  const int v4 = flashGrade(false, "V4");
  const int v5 = flashGrade(false, "V5");
  const int day = 20261204;
  flashRequire(historySameTries(history, false, kGradeSkip) == 0, "index kGradeSkip returns 0");

  History two;
  historyClear(two);
  historyAdd(two, false, false, v4, day);
  historyAdd(two, false, false, v4, day);
  // logAct asks before the send is stored.
  flashRequire(historySameTries(two, false, v4) == 2, "two V4 attempts then a V4 send is 2");

  History none;
  historyClear(none);
  flashRequire(historySameTries(none, false, v4) == 0, "a V4 send with nothing before it is 0");

  History other;
  historyClear(other);
  historyAdd(other, false, false, v4, day);
  flashRequire(historySameTries(other, false, v5) == 0, "a V4 attempt then a V5 send is 0 for V5");

  History skipped;
  historyClear(skipped);
  historyAdd(skipped, false, false, v4, day);
  historyAdd(skipped, false, false, kGradeSkip, day);
  historyAdd(skipped, false, false, v4, day);
  flashRequire(historySameTries(skipped, false, v4) == 2, "a skip between two V4 attempts still counts 2");

  History older;
  historyClear(older);
  historyAdd(older, false, false, v4, day);
  historyClose(older);
  historyAdd(older, false, false, v4, day + 1);
  flashRequire(historySameTries(older, false, v4) == 2, "attempts in an older retained session still count");

  History ended;
  historyClear(ended);
  historyAdd(ended, false, false, v4, day);
  historyAdd(ended, false, false, v4, day);
  historyAdd(ended, true, false, v4, day);
  historyAdd(ended, false, false, v4, day);
  flashRequire(historySameTries(ended, false, v4) == 1, "a send of that grade ends the run, so tries from before that send do not count");

  const Seed kip = {1, 50, true};
  const std::vector<Action> attemptV4 = {wait(200), tap("attempt.only"), wait(250), tapLabel("V4"), wait(300)};

  cases.push_back({"the-same-problem-chip-logs-another-v4", kip, join({attemptV4, {
    expectText("1 ATT 0 SEND V4"), expectText("V4"), expectText("UP 0:00"),
    expectText("ATTEMPT LOG SEND"),
    tap("same"), wait(300),
    expectText("2 ATT 0 SEND V4"), expectText("V4"), expectText("+2"), expectText("UP 0:00"),
    expectText("ATTEMPT LOG SEND"), expectNoText("CANCEL"), expectNoText("SKIP"),
    expectNvs("dA", 2), expectNvs("happy", 54),
  }})});

  cases.push_back({"a-v4-send-with-no-tries-reads-flash", kip, {
    wait(200), tap("send.only"), wait(250), tapLabel("V4"), wait(300),
    expectText("FLASH"), expectNoText("+10"), expectText("HAPPY 60"),
    expectNvs("dS", 1), expectNvs("dA", 0), expectNvs("happy", 60),
  }});

  // The send had a try, so it is not a flash. With no earlier best it is a
  // new best, and the pop says PB. The points still apply.
  cases.push_back({"a-v4-send-after-an-attempt-keeps-the-points", kip, join({attemptV4, {
    tap("send.only"), wait(250), tapLabel("V4"), wait(300),
    expectNoText("FLASH"), expectText("PB"), expectNoText("+10"),
    expectNvs("dA", 1), expectNvs("dS", 1), expectNvs("happy", 62),
  }})});

  cases.push_back({"no-last-grade-draws-no-same-chip", kip, {
    wait(400), expectText("0 ATT 0 SEND"), expectText("DEC 4 3:05 PM"), expectNoText("V4"), expectNoText("VB"),
    expectText("ATTEMPT LOG SEND"),
    tap("same"), wait(300),
    expectNvs("dA", 0), expectNvs("happy", 50), expectNoText("+2"), expectNoText("FLASH"),
  }});
}
