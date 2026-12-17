#pragma once

// Included from qa_cases.h, inside namespace sim.
// A version 1 history keeps an open session and no start minute. Mark stays 0,
// which is not midnight, so the status line keeps the date.
inline std::vector<uint8_t> version1OpenSession() {
  Pet p = kNewPet;
  p.happiness = 50;
  p.progress.ymd = 20261204;
  p.session.attempts = 1;
  Saved saved;
  memset(&saved, 0, sizeof(saved));
  saved.version = kSaveVersion4;
  storePet(saved.pet, p);
  uint8_t blob[kStateBytes];
  memset(blob, 0, sizeof(blob));
  memcpy(blob, &saved, sizeof(saved));
  uint8_t *h = blob + sizeof(saved);
  h[0] = kHistVersion1;
  h[4] = 1;
  h[5] = 0;
  uint16_t start = (uint16_t)daysSince2020(20261204);
  h[6] = (uint8_t)start;
  h[7] = (uint8_t)(start >> 8);
  h[9] = 1;
  h[12] = kGradeUnset;
  h[13] = kGradeUnset;
  return {blob, blob + sizeof(blob)};
}

inline void addSessionCases(std::vector<Scenario> &cases) {
  const Seed kip = {1, 50, true};
  const Seed oldSession = {1, 50, true, 0, 0, {2026, 12, 4, 15, 5}, version1OpenSession()};
  const std::vector<Action> endSession = {
    tap("log"), wait(300), tap("log.end"), wait(300),
    tap("summary.end"), wait(300), tap("summary.end"), wait(300),
  };

  cases.push_back({"a-new-attempt-shows-the-session-clock", kip, {
    wait(500), setRtc(2026, 12, 4, 15, 5), wait(500),
    expectText("DEC 4 3:05 PM"), expectNoText("UP 0:00"),
    tap("attempt"), wait(300),
    expectText("UP 0:00"), expectNoText("DEC 4 3:05 PM"),
    setRtc(2026, 12, 4, 15, 10), wait(700),
    expectText("UP 0:05"), expectNoText("DEC 4 3:10 PM"),
  }});
  cases.push_back({"ending-the-session-shows-the-date-again", kip, join({{
    wait(500), setRtc(2026, 12, 4, 15, 5), wait(500),
    tap("attempt"), wait(300),
    setRtc(2026, 12, 4, 15, 10), wait(700),
    expectText("UP 0:05"),
  }, endSession, {
    expectText("DEC 4 3:10 PM"), expectNoText("UP 0:05"),
  }})});
  cases.push_back({"a-reboot-keeps-measuring-from-the-stored-minute", kip, {
    wait(500), setRtc(2026, 12, 4, 16, 0), wait(500),
    tap("attempt"), wait(300),
    setRtc(2026, 12, 4, 16, 20), wait(700),
    expectText("UP 0:20"),
    reboot(), wait(500),
    expectText("UP 0:20"), expectNoText("DEC 4 4:20 PM"),
  }});
  cases.push_back({"a-version-1-session-shows-the-date", oldSession, {
    wait(500), expectText("HAPPY 50 Kip"), expectText("DEC 4 3:05 PM"),
    expectNoText("UP 0:00"), expectNoText("UP 15:05"),
  }});
}
