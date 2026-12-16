#pragma once

// Included from qa_cases.h, inside namespace sim.
inline void addWeekCases(std::vector<Scenario> &cases) {
  const Seed kip = {1, 50, true};
  const std::vector<Action> gradeV4 = {wait(200), tap("attempt.only"), wait(250), tapLabel("V4"), wait(300)};

  cases.push_back({"a-fresh-clocked-board-shows-week-0", kip, {
    wait(500), expectText("WEEK 0/3"),
  }});
  cases.push_back({"one-graded-attempt-shows-week-1", kip, join({gradeV4, {
    expectText("WEEK 1/3"),
  }})});
  cases.push_back({"a-rest-does-not-raise-the-week", kip, join({gradeV4, {
    tap("log"), wait(300), tap("log.rest"), wait(300),
    expectText("WEEK 1/3"),
  }})});
  cases.push_back({"a-second-session-on-the-next-day-shows-week-2", kip, join({gradeV4, {
    tap("log"), wait(300), tap("log.end"), wait(300),
    tap("summary.end"), wait(300), tap("summary.end"), wait(300),
    tap("log.done"), wait(300),
    setRtc(2026, 12, 5, 9, 0), wait(1000),
    tap("attempt.only"), wait(250), tapLabel("V4"), wait(300),
    expectText("WEEK 2/3"),
  }})});
}
