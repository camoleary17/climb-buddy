#pragma once

// Included from qa_cases.h, inside namespace sim.
inline void addPyramidCases(std::vector<Scenario> &cases) {
  const Seed kip = {1, 50, true};
  const std::vector<Action> openStats = {tap("log"), wait(300), tap("log.stats"), wait(300)};
  // The rows under the stage are the pyramid control.
  const std::vector<Action> openPyramid = join({openStats, {tapLabel("DAYS TOGETHER"), wait(300)}});
  const std::vector<Action> endSession = {
    tap("log"), wait(200), tap("log.end"), wait(200), tap("summary.end"), wait(200), tap("summary.end"), wait(200),
    tap("log.done"), wait(250),
  };

  cases.push_back({"the-stats-record-shows-days-together", kip, join({{wait(200)}, openStats, {
    expectText("STATS"), expectText("DAYS TOGETHER"), expectNoText("SESSIONS"), expectNoText("NO SENDS"),
  }})});
  cases.push_back({"the-pyramid-lists-two-boulder-sends-and-one-rope-send", kip, join({
    {wait(200), tap("send.only"), wait(250), tapLabel("V2"), wait(300)},
    endSession,
    {tap("send.only"), wait(250), tapLabel("V4"), wait(300)},
    {tap("send.only"), wait(250), tapLabel("ROPE"), wait(200), tapLabel("5.6"), wait(300)},
    openStats, {
    expectText("DAYS TOGETHER"), expectNoText("V2"), expectNoText("SESSIONS"),
    tapLabel("DAYS TOGETHER"), wait(300),
    expectText("V2"), expectText("V4"), expectText("5.6"), expectText("SESSIONS"),
    expectNoText("DAYS TOGETHER"), expectNoText("NO SENDS"), expectNoText("MORE"), expectText("BACK"),
  }})});
  cases.push_back({"an-attempt-and-a-skipped-send-stay-off-the-pyramid", kip, join({
    {wait(200), tap("attempt.only"), wait(250), tapLabel("V8"), wait(300)},
    {tap("send.only"), wait(250), tapLabel("SKIP"), wait(300)},
    {tap("send.only"), wait(250), tapLabel("V4"), wait(300)},
    openPyramid, {
    expectText("V4"), expectText("SESSIONS"), expectNoText("V8"), expectNoText("NO SENDS"),
  }})});
  cases.push_back({"the-pyramid-says-no-sends-when-nothing-was-sent", kip, join({
    {wait(200), tap("attempt.only"), wait(250), tapLabel("V2"), wait(300)},
    {tap("send.only"), wait(250), tapLabel("SKIP"), wait(300)},
    openPyramid, {
    expectText("NO SENDS"), expectText("SESSIONS"), expectNoText("V2"), expectNoText("VB"),
  }})});
  cases.push_back({"grades-past-the-pyramid-end-with-n-more", kip, join({
    {wait(200), tap("send.only"), wait(250), tapLabel("V0"), wait(300)},
    {tap("send.only"), wait(250), tapLabel("V1"), wait(300)},
    {tap("send.only"), wait(250), tapLabel("V2"), wait(300)},
    {tap("send.only"), wait(250), tapLabel("V3"), wait(300)},
    openPyramid, {
    expectText("V0"), expectText("V1"), expectText("2 MORE"), expectText("SESSIONS"),
    expectNoText("V2"), expectNoText("V3"),
  }})});
  cases.push_back({"two-sends-of-one-grade-are-one-pyramid-line", kip, join({
    {wait(200), tap("send.only"), wait(250), tapLabel("V4"), wait(300)},
    {tap("send.only"), wait(250), tapLabel("V4"), wait(300)},
    openPyramid, {
    expectText("V4"), expectText("2"), expectText("SESSIONS"), expectNoText("MORE"),
  }})});
  cases.push_back({"flipping-the-pyramid-does-not-change-the-saved-pet", kip, join({
    {wait(200), tap("send.only"), wait(250), tapLabel("V4"), wait(300)},
    openStats, {
    expectNvs("happy", 60), expectNvs("dS", 1), expectText("DAYS TOGETHER"),
    tapLabel("DAYS TOGETHER"), wait(300),
    expectText("V4"), expectText("SESSIONS"), expectText("STATS"),
    expectNvs("happy", 60), expectNvs("dS", 1),
    tapLabel("SESSIONS"), wait(300),
    expectText("DAYS TOGETHER"), expectNoText("SESSIONS"),
    expectNvs("happy", 60), expectNvs("dS", 1),
  }})});
}
