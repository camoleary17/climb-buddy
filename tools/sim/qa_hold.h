#pragma once

// Included from qa_cases.h, inside namespace sim.
inline void addHoldCases(std::vector<Scenario> &cases) {
  const Seed kip = {1, 50, true};

  cases.push_back({"holding-the-play-screen-for-600ms-does-not-open-the-cave", kip, {
    wait(500), hold("scene-right", 600), wait(300),
    expectNoText("CHOOSE CLIMBER"), expectText("HAPPY 50"), expectNvs("happy", 50),
  }});
  cases.push_back({"holding-the-play-screen-for-1600ms-opens-the-cave", kip, {
    wait(500), hold("scene-right", 1600), wait(300),
    expectText("CHOOSE CLIMBER"), expectText("BACK"),
  }});
  cases.push_back({"a-thumb-on-the-bezel-does-not-press-a-button", kip, {
    wait(500), hold("bezel.left", 600), wait(300),
    expectText("HAPPY 50"), expectNvs("dA", 0), expectNvs("happy", 50), expectNoText("CHOOSE CLIMBER"),
  }});
}
