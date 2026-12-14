#pragma once

// Included from qa_cases.h, inside namespace sim.
// Daily cap is 100, so a handful of sends still earns happiness, and the
// log title turns gold only once today's gained happiness hits that cap.
inline void addCapCases(std::vector<Scenario> &cases) {
  const Seed kipAt20 = {1, 20, true};
  const Seed kipAt0 = {1, 0, true};
  cases.push_back({"five-sends-still-add-happiness", kipAt20, {
    wait(500), tap("send"), wait(300), tap("send"), wait(300), tap("send"), wait(300),
    tap("send"), wait(300), tap("send"), wait(300),
    expectText("HAPPY 70"), expectNvs("happy", 70), expectNvs("gained", 50), expectNvs("dS", 5),
    expectNoText("MAX"),
    tap("log"), wait(300), expectToday(0, 5, 50),
  }});
  cases.push_back({"the-log-title-turns-gold-at-100", kipAt0, {
    wait(500),
    tap("send"), wait(300), tap("send"), wait(300), tap("send"), wait(300),
    tap("send"), wait(300), tap("send"), wait(300), tap("send"), wait(300),
    tap("send"), wait(300), tap("send"), wait(300), tap("send"), wait(300),
    tap("attempt"), wait(300), tap("attempt"), wait(300), tap("attempt"), wait(300),
    tap("log"), wait(300), expectToday(3, 9, 96), expectPixel(200, 40, 236, 236, 226),
    tap("log.done"), wait(300),
    tap("send"), wait(300), expectText("+4"), expectNoText("+10"), expectText("HAPPY 100"),
    expectNvs("happy", 100), expectNvs("gained", 100),
    tap("log"), wait(300), expectToday(3, 10, 100), expectPixel(200, 40, 255, 214, 120),
    tap("log.done"), wait(300),
    tap("attempt"), wait(300), expectText("MAX"), expectNvs("gained", 100), expectNvs("dA", 4),
  }});
}
