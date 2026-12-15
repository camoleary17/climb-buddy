#pragma once

// Included from qa_cases.h, inside namespace sim.
// A pixel of the happy bar: red at 20, amber at 50, green at 80.
inline void addMeterCases(std::vector<Scenario> &cases) {
  cases.push_back({"meter-is-red-at-20", {1, 20, true}, {wait(500), expectText("HAPPY 20"), expectPixel(50, 10, 232, 72, 96)}});
  cases.push_back({"meter-is-amber-at-50", {1, 50, true}, {wait(500), expectText("HAPPY 50"), expectPixel(50, 10, 240, 180, 60)}});
  cases.push_back({"meter-is-green-at-80", {1, 80, true}, {wait(500), expectText("HAPPY 80"), expectPixel(50, 10, 90, 200, 120)}});
}
