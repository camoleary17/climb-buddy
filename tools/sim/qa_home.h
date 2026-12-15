#pragma once

// Included from qa_cases.h, inside namespace sim.
inline void addHomeCases(std::vector<Scenario> &cases) {
  const Seed kip = {1, 50, true};
  const std::vector<Action> gradeV4 = {wait(200), tap("attempt.only"), wait(250), tapLabel("V4"), wait(300)};
  const std::vector<Action> grade56 = {tap("send.only"), wait(250), tapLabel("ROPE"), wait(200), tapLabel("5.6"), wait(300)};

  cases.push_back({"a-fresh-day-shows-no-grade", kip, {
    wait(500), expectText("0 ATT 0 SEND"), expectNoText("V4"), expectNoText("5.6"), expectNoText("5.10a"), expectNoText("VB"),
  }});
  cases.push_back({"an-attempt-graded-v4-shows-on-the-play-scene", kip, join({gradeV4, {
    expectText("1 ATT 0 SEND V4"),
  }})});
  cases.push_back({"a-send-graded-5-6-shows-on-the-play-scene", kip, join({gradeV4, grade56, {
    expectText("1 ATT 1 SEND 5.6"), expectNoText("V4"),
  }})});
  cases.push_back({"a-rest-leaves-the-play-scene-line", kip, join({gradeV4, grade56, {
    tap("log"), wait(300), tap("log.rest"), wait(300),
    expectText("1 ATT 1 SEND 5.6"),
  }})});
  cases.push_back({"the-play-scene-line-hides-on-the-log-sheet", kip, join({gradeV4, grade56, {
    tap("log"), wait(300),
    expectText("LOG"), expectText("1 ATT 1 SEND"), expectNoText("1 ATT 1 SEND 5.6"), expectNoText("5.6"),
  }})});
}
