#pragma once

// Included from qa_cases.h, inside namespace sim.
// A send above the hardest grade still held for that discipline says PB.
// A flash still says FLASH. The points still apply either way.

inline void addBestCases(std::vector<Scenario> &cases) {
  const Seed kip = {1, 50, true};
  const std::vector<Action> openStats = {tap("log"), wait(300), tap("log.stats"), wait(300)};
  const std::vector<Action> attemptV4 = {wait(200), tap("attempt.only"), wait(250), tapLabel("V4"), wait(300)};
  const std::vector<Action> sendV4 = {wait(200), tap("send.only"), wait(250), tapLabel("V4"), wait(300)};

  cases.push_back({"an-attempted-v4-with-no-best-reads-pb", kip, join({attemptV4, {
    tap("send.only"), wait(250), tapLabel("V4"), wait(300),
    expectText("PB"), expectNoText("FLASH"), expectNoText("+10"),
    expectNvs("dA", 1), expectNvs("dS", 1), expectNvs("happy", 62),
  }, openStats, {
    expectText("PB V4"),
  }})});

  cases.push_back({"a-v2-send-with-no-tries-still-reads-flash", kip, join({attemptV4, {
    tap("send.only"), wait(250), tapLabel("V4"), wait(300),
    tap("send.only"), wait(250), tapLabel("V2"), wait(300),
    expectText("FLASH"), expectNoText("PB"), expectNoText("+10"),
  }, openStats, {
    expectText("PB V4"), expectNoText("V2"),
  }})});

  cases.push_back({"an-attempted-v5-after-v4-reads-pb", kip, join({sendV4, {
    tap("attempt.only"), wait(250), tapLabel("V5"), wait(300),
    tap("send.only"), wait(250), tapLabel("V5"), wait(300),
    expectText("PB"), expectNoText("FLASH"), expectNoText("+10"),
  }, openStats, {
    expectText("PB V5"),
  }})});

  cases.push_back({"an-attempted-5-9-reads-pb-and-keeps-the-boulder", kip, join({sendV4, {
    tap("attempt.only"), wait(250), tapLabel("ROPE"), wait(200), tapLabel("5.9"), wait(300),
    tap("send.only"), wait(250), tapLabel("5.9"), wait(300),
    expectText("PB"), expectNoText("FLASH"), expectNoText("+10"),
  }, openStats, {
    expectText("PB V4 / 5.9"),
    tap("sheet.back"), wait(300), tap("log.done"), wait(300),
    tap("attempt.only"), wait(250), tapLabel("5.8"), wait(300),
    tap("send.only"), wait(250), tapLabel("5.8"), wait(300),
    expectText("+10"), expectNoText("PB"), expectNoText("FLASH"),
  }})});

  cases.push_back({"a-skipped-grade-does-not-read-pb", kip, {
    wait(200), tap("send.only"), wait(250), tapLabel("SKIP"), wait(300),
    expectText("+10"), expectNoText("PB"), expectNoText("FLASH"),
    expectNvs("dS", 1), expectNvs("happy", 60),
  }});
}
