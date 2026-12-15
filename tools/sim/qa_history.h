#pragma once

// Included from qa_cases.h, inside namespace sim.
inline void addHistoryCases(std::vector<Scenario> &cases) {
  const Seed kip = {1, 50, true};
  cases.push_back({"opening-the-log-sheet-shows-more", kip, {
    wait(500), tap("log"), wait(300), expectText("MORE"), expectNoText("HISTORY"),
  }});
  cases.push_back({"dragging-the-log-sheet-brings-up-history", kip, {
    wait(500), tap("log"), wait(300), slide("log.pan-from", "log.pan-to"), wait(200),
    expectText("HISTORY"), expectNoText("MORE"),
  }});
}
