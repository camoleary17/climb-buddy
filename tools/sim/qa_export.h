#pragma once

// Included from qa_cases.h, inside namespace sim.
// The CSV writer, through its callback. The screen case is the EXPORT button.

inline void exportFail(const char *what) {
  fprintf(stderr, "export: %s\n", what);
  exit(1);
}

struct ExportCapture {
  std::string text;
  int calls = 0;
  int longest = 0;
  bool oneLine = true;
};

inline void exportCaptureWrite(const char *bytes, size_t n, void *ctx) {
  ExportCapture *cap = static_cast<ExportCapture *>(ctx);
  cap->calls++;
  if ((int)n > cap->longest) {
    cap->longest = (int)n;
  }
  if (n == 0 || bytes[n - 1] != '\n') {
    cap->oneLine = false;
  }
  for (size_t i = 0; i < n; i++) {
    if (bytes[i] == '\r' || (bytes[i] == '\n' && i + 1 != n)) {
      cap->oneLine = false;
    }
  }
  cap->text.append(bytes, n);
}

inline ExportCapture exportDump(const History &h) {
  ExportCapture cap;
  History before = h;
  exportHistory(h, exportCaptureWrite, &cap);
  if (memcmp(&before, &h, sizeof(h)) != 0) {
    exportFail("the dump changes the history");
  }
  if (!cap.oneLine || cap.longest >= 120) {
    exportFail("a line is not one newline under 120 bytes");
  }
  int newlines = 0;
  for (char c : cap.text) {
    if (c == '\n') {
      newlines++;
    }
  }
  if (newlines != cap.calls) {
    exportFail("the dump is not written one line at a time");
  }
  return cap;
}

inline void exportExpect(const History &h, const char *want, const char *what) {
  ExportCapture cap = exportDump(h);
  if (cap.text == want) {
    return;
  }
  fprintf(stderr, "export: %s\n", what);
  fprintf(stderr, "got (%zu bytes):\n%s", cap.text.size(), cap.text.c_str());
  fprintf(stderr, "want (%zu bytes):\n%s", strlen(want), want);
  exit(1);
}

inline uint16_t exportDay(int ymd) { return (uint16_t)daysSince2020(ymd); }

inline void addExportCases(std::vector<Scenario> &cases) {
  History none;
  historyClear(none);
  exportExpect(none,
               "session,date,span,attempts,sends,boulder,rope,outdoor,minute,session_id\n"
               "climb,date,send,discipline,grade,session_id,activity_date\n",
               "an empty history is the two header lines");

  History v4;
  historyClear(v4);
  v4.count = 1;
  v4.climbCount = 2;
  HistSession &send = v4.sessions[0];
  send.start = exportDay(20261204);
  send.attempts = 1;
  send.sends = 1;
  send.hardBoulder = 5;
  send.hardRope = kGradeUnset;
  send.mark = (uint16_t)(kHistOutdoor | kHistMinuteValid | (15 * 60 + 5));
  send.kept = 2;
  send.from = 0;
  v4.climbs[0] = packClimb(false, false, 5);
  v4.climbs[1] = packClimb(true, false, 5);
  exportExpect(v4,
               "session,date,span,attempts,sends,boulder,rope,outdoor,minute,session_id\n"
               "session,2026-12-04,0,1,1,V4,,1,15:05,1\n"
               "climb,date,send,discipline,grade,session_id,activity_date\n"
               "climb,2026-12-04,0,boulder,V4,1,2026-12-04\n"
               "climb,2026-12-04,1,boulder,V4,1,2026-12-04\n",
               "a V4 attempt and a V4 send with outdoor and a minute");

  History two;
  historyClear(two);
  two.count = 2;
  two.climbCount = 2;
  HistSession &older = two.sessions[0];
  older.start = exportDay(20261201);
  older.attempts = 2;
  older.hardBoulder = 3;
  older.hardRope = kGradeUnset;
  older.mark = 0;
  older.kept = 1;
  older.from = 0;
  two.climbs[0] = packClimb(false, false, 3);
  HistSession &newer = two.sessions[1];
  newer.start = exportDay(20261208);
  newer.extra = 3;
  newer.sends = 1;
  newer.hardBoulder = kGradeUnset;
  newer.hardRope = 9;
  newer.mark = (uint16_t)(kHistOutdoor | kHistMinuteValid | (9 * 60 + 15));
  newer.kept = 1;
  newer.from = 1;
  two.climbs[1] = packClimb(true, true, 9);
  exportExpect(two,
               "session,date,span,attempts,sends,boulder,rope,outdoor,minute,session_id\n"
               "session,2026-12-01,0,2,0,V2,,0,,1\n"
               "session,2026-12-08,3,0,1,,5.9,1,09:15,2\n"
               "climb,date,send,discipline,grade,session_id,activity_date\n"
               "climb,2026-12-01,0,boulder,V2,1,2026-12-01\n"
               "climb,2026-12-08,1,rope,5.9,2,\n",
               "an older session stays above the newer one");

  History skipped;
  historyClear(skipped);
  skipped.count = 1;
  skipped.climbCount = 2;
  HistSession &skip = skipped.sessions[0];
  skip.start = exportDay(20261204);
  skip.attempts = 1;
  skip.sends = 1;
  skip.hardBoulder = kGradeUnset;
  skip.hardRope = kGradeUnset;
  skip.mark = (uint16_t)(kHistOutdoor | kHistMinuteValid | (18 * 60 + 30));
  skip.kept = 2;
  skip.from = 0;
  skipped.climbs[0] = packClimb(false, false, kGradeSkip);
  skipped.climbs[1] = packClimb(true, true, kGradeSkip);
  exportExpect(skipped,
               "session,date,span,attempts,sends,boulder,rope,outdoor,minute,session_id\n"
               "session,2026-12-04,0,1,1,,,1,18:30,1\n"
               "climb,date,send,discipline,grade,session_id,activity_date\n"
               "climb,2026-12-04,0,boulder,SKIP,1,2026-12-04\n"
               "climb,2026-12-04,1,rope,SKIP,1,2026-12-04\n",
               "a skipped climb is SKIP");

  History oldMark;
  historyClear(oldMark);
  oldMark.count = 1;
  oldMark.climbCount = 1;
  HistSession &mark = oldMark.sessions[0];
  mark.start = exportDay(20261102);
  mark.extra = 1;
  mark.attempts = 1;
  mark.sends = 1;
  mark.hardBoulder = 5;
  mark.hardRope = 6;
  mark.mark = 0;
  mark.kept = 1;
  mark.from = 0;
  oldMark.climbs[0] = packClimb(false, false, 5);
  exportExpect(oldMark,
               "session,date,span,attempts,sends,boulder,rope,outdoor,minute,session_id\n"
               "session,2026-11-02,1,1,1,V4,5.6,0,,1\n"
               "climb,date,send,discipline,grade,session_id,activity_date\n"
               "climb,2026-11-02,0,boulder,V4,1,\n",
               "a version 1 mark of 0 has outdoor 0 and an empty minute");

  History noDay;
  historyClear(noDay);
  noDay.count = 1;
  noDay.climbCount = 1;
  HistSession &undated = noDay.sessions[0];
  undated.start = 0;
  undated.sends = 1;
  undated.hardBoulder = kGradeUnset;
  undated.hardRope = 9;
  undated.mark = kHistMinuteValid;
  undated.kept = 1;
  undated.from = 0;
  noDay.climbs[0] = packClimb(true, true, 9);
  exportExpect(noDay,
               "session,date,span,attempts,sends,boulder,rope,outdoor,minute,session_id\n"
               "session,,0,0,1,,5.9,0,00:00,1\n"
               "climb,date,send,discipline,grade,session_id,activity_date\n"
               "climb,,1,rope,5.9,1,\n",
               "a start of 0 leaves the date empty");

  two.open = 1;
  newer.start = older.start;
  two.activityDates[0] = exportDay(20261203);
  if (exportDump(two).text.find("climb,2026-12-01,1,rope,5.9,2,2026-12-03") == std::string::npos)
    exportFail("same-day sessions need distinct IDs and the exact activity date");
  const Seed kip = {1, 50, true};
  cases.push_back({"history-export-writes-the-sessions-and-stays-open", kip, {
    wait(200), tap("send.only"), wait(250), tapLabel("V4"), wait(400),
    expectNvs("dA", 0), expectNvs("dS", 1), expectNvs("sA", 0), expectNvs("sS", 1),
    tap("log"), wait(250), tap("log.history"), wait(300),
    expectText("HISTORY"), expectText("NOW"), expectText("V4"),
    tapLabel("LIMITS"), wait(200), expectText("EXPORT"), tapLabel("EXPORT"), wait(300),
    expectText("HISTORY"), expectText("EXPORT"), expectText("SENT 1 SESSION / 1 CLIMB"),
    expectSerial("session,date,span,attempts,sends,boulder,rope,outdoor,minute"),
    expectSerial("2026-12-04,0,0,1,V4,,0,15:05"),
    expectSerial("2026-12-04,1,boulder,V4"),
    expectNvs("dA", 0), expectNvs("dS", 1), expectNvs("sA", 0), expectNvs("sS", 1), expectNvs("happy", 60),
  }});
}
