#pragma once

// Included from qa_cases.h, inside namespace sim.
// Rest days: no happiness, and at most two protected rest days in a Monday week.
inline void addRestCases(std::vector<Scenario> &cases) {
  const Seed kip = {1, 50, true};
  const std::vector<Action> openLog = {tap("log"), wait(300)};
  const std::vector<Action> rest = join({openLog, {tap("log.rest"), wait(300)}});

  cases.push_back({"the-rest-tile-shows-rest-with-no-point-number", kip, join({{wait(500)}, openLog, {
    expectText("REST"), expectText("WARM-UP"), expectNoText("+0"), expectNoText("+4"),
  }})});
  cases.push_back({"a-rest-leaves-happiness-unchanged-and-protects-the-day", kip, join({{wait(500)}, rest, {
    expectText("HAPPY 50"), expectNoText("+4"), expectNoText("MAX"),
    expectNvs("happy", 50), expectNvs("prot", 1), expectNvs("weekRests", 1), expectNvs("dR", 1), expectNvs("loggedDays", 1),
  }, rest, {
    expectNvs("happy", 50), expectNvs("prot", 1), expectNvs("weekRests", 1), expectNvs("dR", 2), expectNvs("loggedDays", 1),
    setRtc(2026, 12, 5, 9, 0), wait(1000),
    expectText("HAPPY 50 Kip"), expectText("DEC 5 9:00 AM"), expectNvs("happy", 50),
  }})});
  cases.push_back({"a-second-rest-day-the-same-week-protects", kip, join({{wait(500)}, rest, {
    setRtc(2026, 12, 5, 9, 0), wait(1000),
  }, rest, {
    expectText("HAPPY 50"), expectNvs("happy", 50), expectNvs("prot", 1), expectNvs("weekRests", 2), expectNvs("loggedDays", 2),
    setRtc(2026, 12, 6, 9, 0), wait(1000),
    expectText("HAPPY 50 Kip"), expectText("DEC 6 9:00 AM"), expectNvs("happy", 50),
  }})});
  cases.push_back({"a-third-rest-day-does-not-protect-and-midnight-costs-10", kip, join({{wait(500)}, rest, {
    setRtc(2026, 12, 5, 9, 0), wait(1000),
  }, rest, {
    setRtc(2026, 12, 6, 9, 0), wait(1000), expectNvs("happy", 50), expectNvs("loggedDays", 2), expectNvs("weekRests", 2),
  }, rest, {
    expectText("HAPPY 50"), expectNvs("happy", 50), expectNvs("prot", 0), expectNvs("weekRests", 2),
    expectNvs("dR", 1), expectNvs("loggedDays", 2), expectNvs("streak", 2),
    setRtc(2026, 12, 6, 23, 59), wait(61000),
    expectText("HAPPY 40 Kip"), expectText("DEC 7 12:00 AM"), expectNvs("happy", 40), expectNvs("weekRests", 0),
  }})});
  cases.push_back({"a-send-protects-a-day-after-the-rest-budget-is-used", kip, join({{wait(500)}, rest, {
    setRtc(2026, 12, 5, 9, 0), wait(1000),
  }, rest, {
    setRtc(2026, 12, 6, 9, 0), wait(1000),
    tap("send"), wait(300),
    expectText("HAPPY 60"), expectNvs("happy", 60), expectNvs("prot", 1), expectNvs("weekRests", 2), expectNvs("dS", 1),
    setRtc(2026, 12, 7, 9, 0), wait(1000),
    expectText("HAPPY 60 Kip"), expectText("DEC 7 9:00 AM"), expectNvs("happy", 60), expectNvs("weekRests", 0),
  }})});
  cases.push_back({"a-power-cut-keeps-the-weeks-rest-count", kip, join({{wait(500)}, rest, {
    expectNvs("weekRests", 1), expectNvs("prot", 1), expectNvs("happy", 50),
    reboot(), wait(500),
    expectText("HAPPY 50"), expectNvs("weekRests", 1), expectNvs("prot", 1), expectNvs("happy", 50),
  }})});
  cases.push_back({"moving-the-clock-into-next-week-clears-the-rest-count", kip, join({{wait(500)}, rest, {
    expectNvs("weekRests", 1), expectNvs("happy", 50),
    tap("log"), wait(300), tap("log.clock"), wait(300),
    tap("clock.day+"), wait(300), tap("clock.day+"), wait(300), tap("clock.day+"), wait(300), tap("clock.save"), wait(700),
    expectText("HAPPY 50"), expectNvs("ymd", 20261207), expectNvs("weekStart", 20261207),
    expectNvs("weekRests", 0), expectNvs("happy", 50),
  }})});
}
