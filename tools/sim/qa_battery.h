#pragma once

// Included from qa_cases.h, inside namespace sim.
inline void addBatteryCases(std::vector<Scenario> &cases) {
  const Seed kip = {1, 50, true};
  const auto mark = batteryMarkRect();

  cases.push_back({"battery-is-green-when-full", kip, {
    wait(500), expectColorIn(mark.x, mark.y, mark.w, mark.h, 90, 200, 120),
  }});
  cases.push_back({"battery-is-red-at-10", kip, {
    wait(500), setBattery(10), wait(1100), expectColorIn(mark.x, mark.y, mark.w, mark.h, 232, 72, 96),
  }});
  cases.push_back({"battery-is-amber-at-50", kip, {
    wait(500), setBattery(50), wait(1100), expectColorIn(mark.x, mark.y, mark.w, mark.h, 240, 180, 60),
  }});
}
