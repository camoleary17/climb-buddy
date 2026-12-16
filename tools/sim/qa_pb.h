#pragma once

// Included from qa_cases.h, inside namespace sim.
inline void addPbCases(std::vector<Scenario> &cases) {
  const Seed kip = {1, 50, true};
  const std::vector<Action> openStats = {tap("log"), wait(300), tap("log.stats"), wait(300)};
  const std::vector<Action> endSession = {
    tap("log"), wait(200), tap("log.end"), wait(200), tap("summary.end"), wait(200), tap("summary.end"), wait(200),
    tap("log.done"), wait(250),
  };

  cases.push_back({"the-record-says-none-when-nothing-was-sent", kip, join({{wait(200)}, openStats, {
    expectText("PB"), expectText("NONE"), expectText("DAYS TOGETHER"),
    tapLabel("DAYS TOGETHER"), wait(300),
    expectText("NO SENDS"), expectText("SESSIONS"), expectNoText("PB"),
  }})});
  cases.push_back({"a-harder-boulder-send-raises-the-record", kip, join({
    {wait(200), tap("send.only"), wait(250), tapLabel("V2"), wait(300)},
    {tap("send.only"), wait(250), tapLabel("V4"), wait(300)},
    openStats, {
    expectText("PB V4"), expectNoText("V2"), expectNoText("NONE"),
  }})});
  cases.push_back({"a-rope-send-shows-its-name-on-the-record", kip, join({
    {wait(200), tap("send.only"), wait(250), tapLabel("ROPE"), wait(200), tapLabel("5.10a"), wait(300)},
    openStats, {
    expectText("PB 5.10a"), expectNoText("NONE"),
  }})});
  cases.push_back({"a-boulder-and-a-rope-share-the-record-line", kip, join({
    {wait(200), tap("send.only"), wait(250), tapLabel("V4"), wait(300)},
    {tap("send.only"), wait(250), tapLabel("ROPE"), wait(200), tapLabel("5.10a"), wait(300)},
    openStats, {
    expectText("PB V4 / 5.10a"), expectNoText("NONE"),
  }})});
  cases.push_back({"an-attempt-does-not-move-the-best", kip, join({
    {wait(200), tap("send.only"), wait(250), tapLabel("V4"), wait(300)},
    {tap("attempt.only"), wait(250), tapLabel("V8"), wait(300)},
    openStats, {
    expectText("PB V4"), expectNoText("V8"), expectNoText("NONE"),
  }})});
  cases.push_back({"an-older-session-keeps-the-harder-grade", kip, join({
    {wait(200), tap("send.only"), wait(250), tapLabel("V4"), wait(300)},
    endSession,
    {tap("send.only"), wait(250), tapLabel("V2"), wait(300)},
    openStats, {
    expectText("PB V4"), expectNoText("V2"),
  }})});
  cases.push_back({"undo-takes-the-grade-off-the-record", kip, join({
    {wait(200), tap("send.only"), wait(250), tapLabel("V4"), wait(300), tap("undo"), wait(300)},
    openStats, {
    expectText("PB NONE"), expectNoText("V4"),
  }})});
}
