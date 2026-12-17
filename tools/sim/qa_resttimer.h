#pragma once

// Included from qa_cases.h, inside namespace sim.
// Three minutes after a logged attempt the motor buzzes once. The waits below
// run through light sleep, the way the sleep cases advance millis(), and the
// buzz is still the sketch's 180000 ms deadline.
inline void addRestTimerCases(std::vector<Scenario> &cases) {
  const Seed kip = {1, 50, true};
  const Seed kipBeforeWrap = {1, 50, true, 0, 0u - 10000u};
  // An attempt is a log, and a logged day does not call, so the clock jumps to
  // 7 pm the next day while the three minutes are still running.
  const Action bubble = expectColorIn(0, 20, 320, 180, 232, 56, 64);
  const std::vector<Action> endSession = {
    tap("log"), wait(200), tap("log.end"), wait(200), tap("summary.end"), wait(200), tap("summary.end"), wait(300),
  };

  cases.push_back({"an-attempt-buzzes-once-three-minutes-later", kip, {
    wait(400), tap("attempt"), wait(400),
    expectText("+2"), expectText("HAPPY 52"), expectNoText("3:00"), expectBuzz(false), expectTone(false),
    wait(160000), expectBuzz(false),
    wait(50000), expectBuzz(true), expectTone(false),
    wait(5000), expectBuzz(false),
  }});
  cases.push_back({"another-attempt-restarts-the-three-minutes", kip, {
    wait(400), tap("attempt"), wait(400), expectBuzz(false),
    wait(100000), expectBuzz(false),
    // The first tap only wakes the board.
    tap("scene-left"), wait(300), tap("attempt"), wait(400), expectText("+2"), expectNvs("dA", 2),
    wait(100000), expectBuzz(false),
    wait(100000), expectBuzz(true), expectTone(false),
  }});
  cases.push_back({"a-send-cancels-the-rest-buzz", kip, {
    wait(400), tap("attempt"), wait(400), tap("send"), wait(400),
    expectText("+10"), expectBuzz(false),
    wait(200000), expectBuzz(false),
  }});
  cases.push_back({"undo-cancels-the-rest-buzz", kip, {
    wait(400), tap("attempt"), wait(400), expectText("UNDO"),
    tap("undo"), wait(400), expectText("UNDONE"), expectBuzz(false),
    wait(200000), expectBuzz(false),
  }});
  cases.push_back({"ending-the-session-cancels-the-rest-buzz", kip, join({{
    wait(400), tap("attempt"), wait(400),
  }, endSession, {
    expectNvs("sA", 0), expectBuzz(false),
    wait(200000), expectBuzz(false),
  }})});
  cases.push_back({"a-reboot-clears-the-rest-buzz", kip, {
    wait(400), tap("attempt"), wait(400), expectNvs("dA", 1),
    reboot(), wait(500), expectText("HAPPY 52"), expectBuzz(false),
    wait(200000), expectBuzz(false),
  }});
  cases.push_back({"the-rest-buzz-crosses-the-millis-wrap", kipBeforeWrap, {
    wait(400), tap("attempt"), wait(400), expectText("+2"), expectBuzz(false),
    wait(160000), expectBuzz(false),
    wait(50000), expectBuzz(true),
  }});
  cases.push_back({"a-call-skips-the-rest-buzz", kip, {
    wait(400), tap("attempt"), wait(400), expectBuzz(false),
    wait(155000), expectBuzz(false),
    setRtc(2026, 12, 5, 19, 0),
    wait(8000), expectTone(true), expectBuzz(true), bubble, expectNvs("lastCall", 20261205),
    wait(20000), expectBuzz(false), bubble,
  }});
}
