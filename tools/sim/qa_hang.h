#pragma once

// Included from qa_cases.h, inside namespace sim.
// One TRAINING tap logs the day and opens a hangboard: 7 seconds hanging,
// 3 seconds resting, then hanging again. The timer writes no history row.

inline void addHangCases(std::vector<Scenario> &cases) {
  const Seed kip = {1, 50, true};
  const std::vector<Action> openHang = {
    wait(400), tap("log"), wait(300), tap("log.training"), wait(400),
  };
  const std::vector<Action> openHistory = {
    tap("log"), wait(250), slide("log.pan-from", "log.pan-to"), wait(200), tap("log.history"), wait(300),
  };

  cases.push_back({"one-training-tap-opens-the-hangboard", kip, {
    wait(400), expectText("WEEK 0/3"), expectText("0 ATT 0 SEND"), expectNoText("V4"), expectNoText("VB"),
    tap("log"), wait(300), tap("log.training"), wait(300),
    expectText("HANGBOARD"), expectText("HANG"), expectText("7"), expectNoText("REST"),
    expectText("+5"), expectText("HAPPY 55"),
    expectNvs("dT", 1), expectNvs("happy", 55), expectNvs("gained", 5),
    expectNvs("prot", 1), expectNvs("loggedDays", 1), expectNvs("streak", 1), expectNvs("energy", 75),
    expectDimmedText("ATTEMPT"), expectDimmedText("LOG"), expectDimmedText("SEND"),
    expectNoText("V4"), expectNoText("VB"),
    tap("log"), wait(300), expectText("HANGBOARD"), expectText("HANG"), expectNvs("dT", 1),
    tap("sheet.back"), wait(300),
    expectText("ATTEMPT LOG SEND"), expectNoText("HANGBOARD"), expectText("WEEK 0/3"), expectText("0 ATT 0 SEND"),
    expectNoText("V4"), expectNoText("VB"),
    tap("same"), wait(300), expectNvs("dA", 0), expectNvs("dT", 1), expectNvs("happy", 55),
  }});
  cases.push_back({"one-training-tap-opens-no-history-session", kip, join({openHang, {
    expectText("HANGBOARD"), expectNvs("dT", 1),
    tap("sheet.back"), wait(300), expectText("WEEK 0/3"),
  }, openHistory, {
    expectText("HISTORY"), expectNoText("NOW"),
  }})});
  cases.push_back({"hang-then-rest-then-hang-each-edge-buzzes-once", kip, join({openHang, {
    expectText("HANGBOARD"), expectText("HANG"), expectText("7"), expectNoText("REST"), expectBuzz(true),
    wait(200), expectBuzz(false), expectText("HANG"), expectText("7"),
    wait(7000), expectText("REST"), expectText("3"), expectNoText("HANG"), expectBuzz(true),
    wait(200), expectBuzz(false), expectText("REST"), expectText("3"),
    wait(3000), expectText("HANG"), expectText("7"), expectNoText("REST"), expectBuzz(true),
    wait(200), expectBuzz(false), expectText("HANG"), expectText("7"),
  }})});
  cases.push_back({"back-stops-the-hang-and-the-motor-stays-off", kip, join({openHang, {
    expectText("HANGBOARD"), expectBuzz(true),
    tap("sheet.back"), wait(300),
    expectText("ATTEMPT LOG SEND"), expectNoText("HANGBOARD"),
    wait(7000), expectBuzz(false), expectText("ATTEMPT LOG SEND"),
  }})});
  cases.push_back({"a-second-training-tap-makes-dt-2", kip, join({openHang, {
    expectNvs("dT", 1), expectText("HANGBOARD"), expectText("HANG"), expectText("7"),
    tap("sheet.back"), wait(300),
    expectNvs("dT", 1), expectText("ATTEMPT LOG SEND"), expectNoText("HANGBOARD"),
    tap("log"), wait(300), tap("log.training"), wait(300),
    expectNvs("dT", 2), expectText("HANGBOARD"), expectText("HANG"), expectText("7"),
    expectText("+5"), expectText("HAPPY 60"), expectNvs("happy", 60), expectNvs("gained", 10),
  }})});
}
