// The acceptance cases tools/sim/qa.py runs, one per behavior docs/device-guide.md's "How to use this version" documents.

std::vector<Action> join(std::initializer_list<std::vector<Action>> parts)
{
  std::vector<Action> all;
  for (const std::vector<Action> &part : parts) { all.insert(all.end(), part.begin(), part.end()); }
  return all;
}

// Which slot the FT6336U gives a second finger is not documented.
std::vector<Scenario> inEitherSlotOrder(std::initializer_list<Scenario> cases)
{
  std::vector<Scenario> all;
  for (Scenario c : cases)
  {
    all.push_back(c);
    c.name += "-newer-finger-first";
    c.newerFingerFirst = true;
    all.push_back(c);
  }
  return all;
}

// Version 1 saved one pet, the climber's.
std::vector<uint8_t> v1Save(const Pet &p)
{
  SavedV1 blob;
  memset(&blob, 0, sizeof(blob));
  blob.version = 1;
  blob.happiness = p.happiness;
  blob.progress = p.progress;
  blob.session = p.session;
  return bytesOf(&blob, sizeof(blob));
}

#include "qa_hold.h"
#include "qa_battery.h"
#include "qa_resttimer.h"
#include "qa_histver.h"
#include "qa_export.h"

std::vector<Scenario> qaCases(void)
{
  const Seed newBoard = {kFirstBoot, 50, false};
  const Seed clockOnly = {kFirstBoot, 50, true};
  const Seed kip = {1, 50, true};
  const Seed dusty = {0, 50, true};
  const Seed kipAt20 = {1, 20, true};
  const Seed kipBeforeWrap = {1, 50, true, 0, 0u - 10000u};

  const std::vector<Action> toNote = {wait(500), tap("select.kip"), wait(500)};
  const std::vector<Action> toClock = join({toNote, {tap("info.confirm"), wait(500)}});
  const std::vector<Action> firstBoot = join({toClock, {tap("clock.save"), wait(500)}});
  const std::vector<Action> openLog = {tap("log"), wait(300)};
  const std::vector<Action> openSummary = {tap("log"), wait(300), tap("log.end"), wait(300)};
  const std::vector<Action> openClock = {tap("log"), wait(300), tap("log.clock"), wait(300)};
  const std::vector<Action> openCave = {hold("scene-right", 1600), wait(300)};
  const std::vector<Action> sendFourTimes = {
    wait(500), tap("send"), wait(300), tap("send"), wait(300), tap("send"), wait(300), tap("send"), wait(300),
  };
  const std::vector<Action> reach38 = {
    wait(500), tap("send"), wait(300), tap("send"), wait(300), tap("send"), wait(300),
    tap("attempt"), wait(300), tap("attempt"), wait(300), tap("attempt"), wait(300), tap("attempt"), wait(300),
  };
  const std::vector<Action> sessionLogs = {
    wait(500), tap("attempt"), wait(300), tap("attempt"), wait(300), tap("send"), wait(300),
    tap("log"), wait(300), tap("log.warmup"), wait(200), tapLabel("QUICK LOG"), wait(300), tap("log"), wait(300), tap("log.rest"), wait(1000),
  };
  const std::vector<Action> nextDay = {setRtc(2026, 12, 5, 9, 0), reboot(), wait(500)};
  const std::vector<Action> undoDoesNothing = {
    expectNoText("UNDO"), tap("undo"), wait(300), expectNvs("happy", 60),
  };

  const std::vector<Action> undoStillWorks = {
    expectText("UNDO"), tap("undo"), wait(300), expectNvs("happy",50), expectNvs("dS",0),
  };
  std::vector<Scenario> cases = {
    {"first-boot-opens-the-cave", newBoard, {
      wait(500), expectText("CHOOSE CLIMBER"), expectText("DUSTY KIP CRAGGY MOMO"), expectNoText("BACK"), expectNoText("HAPPY"),
    }},
    {"tapping-a-climber-opens-its-note", newBoard, join({toNote, {
      expectText("KIP"), expectText("THE GOAT"), expectText("BACK CONFIRM"),
    }})},
    {"note-back-returns-to-the-cave", newBoard, join({toNote, {
      tap("info.back"), wait(500), expectText("CHOOSE CLIMBER"), expectText("DUSTY KIP CRAGGY MOMO"), expectNoText("CONFIRM"),
    }})},
    {"confirm-asks-for-the-clock-when-it-was-never-set", newBoard, join({toClock, {
      expectText("HOUR MIN AM/PM"), expectText("MONTH DAY YEAR"), expectText("SAVE"), expectNoText("CANCEL"), expectNoText("CHOOSE CLIMBER"), expectNvs("character", 1),
    }})},
    {"saving-the-first-clock-starts-play", newBoard, join({toClock, {
      tap("clock.hour+"), wait(300), expectText("1"),
      tap("clock.save"), wait(500), expectText("HAPPY 50 DEC 4 1:00 PM Kip"), expectText("ATTEMPT MENU SEND"), expectNoText("SAVE"),
    }})},
    {"a-later-boot-skips-the-cave-and-the-clock", newBoard, join({firstBoot, {
      reboot(), wait(500), expectText("HAPPY 50 DEC 4 12:00 PM Kip"), expectNoText("CHOOSE CLIMBER"), expectNoText("SAVE"),
    }})},
    {"a-later-boot-asks-only-for-the-clock", newBoard, join({toClock, {
      reboot(), wait(500), expectText("SAVE"), expectNoText("CANCEL"), expectNoText("CHOOSE CLIMBER"),
      tap("clock.save"), wait(500), expectText("HAPPY 50 DEC 4 12:00 PM Kip"),
    }})},
    {"a-later-boot-asks-only-for-the-climber", clockOnly, {
      wait(500), expectText("CHOOSE CLIMBER"), tap("select.kip"), wait(500), tap("info.confirm"), wait(500),
      expectText("HAPPY 50 DEC 4 3:05 PM Kip"), expectNoText("SAVE"),
    }},
    {"top-bar-shows-happiness-time-and-name", kip, {
      wait(500), expectText("HAPPY 50 DEC 4 3:05 PM Kip"),
    }},
    {"attempt-adds-2", kip, {
      wait(500), tap("attempt"), wait(300), expectText("+2"), expectText("HAPPY 52"), expectNvs("happy", 52), expectNvs("dA", 1),
    }},
    {"send-adds-10", kip, {
      wait(500), tap("send"), wait(300), expectText("+10"), expectText("HAPPY 60"), expectNvs("happy", 60), expectNvs("dS", 1),
    }},
    {"buttons-act-when-the-finger-lifts", kip, {
      wait(500), hold("attempt", 300), expectNvs("happy",50), wait(300), expectText("HAPPY 52"),
    }},
    {"sliding-off-before-lifting-cancels", kip, join({{
      wait(500), slide("attempt", "send"), wait(300), expectText("HAPPY 50"), expectNvs("happy", 50),
    }, openLog, {
      tap("menu.activities"), wait(150), slide("log.training", "log.rest"), wait(300), expectText("BACK"), expectText("+0/100"), expectNvs("happy",50),
    }})},
    {"log-sheet-shows-four-tiles-with-their-points", kip, join({{wait(500)}, openLog, {
      expectText("MENU"), tap("menu.activities"), wait(200), expectText("ACTIVITIES"), expectText("WARM-UP > TRAINING >"),
      expectText("+3 -5 +5 -25"), expectText("BREAK TIMER LOG REST"), expectNoText("ENDURANCE"), shot("activities"), expectText("+0 +0"), expectText("TODAY +0/100"),
    }})},
    {"log-tiles-add-their-points", kip, join({{wait(500)}, openLog, {
      tap("log.warmup"), wait(200), tapLabel("QUICK LOG"), wait(300), expectText("+3"), expectText("HAPPY 53"), expectNvs("dW", 1),
    }, openLog, {
      tap("log.training"), wait(200), tapLabel("QUICK LOG"), wait(300), expectText("+5"), expectText("HAPPY 58"), expectNvs("dT", 1),
    }, openLog, {
      tap("break.timer"), wait(300), expectText("START REST"), expectNvs("dE",0), tapLabel("BACK"), wait(200), tapLabel("HOME"), wait(200),
    }, openLog, {
      tap("log.rest"), wait(300), expectText("REST SAVED"), expectText("HAPPY 58"), expectNvs("dR", 1), wait(1000),
    }, openLog, {
      expectText("+8/100"),
    }})},
    {"menu-footer-has-no-hidden-climb-actions", kip, join({{wait(500)}, openLog, {
      expectText("BACK HISTORY CLIMBER"), expectNoText("ATTEMPT"), expectNoText("SEND"),
      tap("log.history"), wait(300), expectText("NO SESSIONS YET"), expectNvs("happy",50),
      tap("sheet.back"), wait(200), tap("log.done"), wait(300), expectText("ATTEMPT MENU SEND"),
    }})},
    {"session-review-and-back-keep-all-counts", kip, join({sessionLogs, openSummary, {
      expectText("SESSION"), expectText("IN PROGRESS"), expectText("WARM-UP 1 TRAINING 0"), expectText("ENDURANCE 0 REST 1"),
      tap("sheet.back"), wait(200), expectText("MENU"), expectNvs("sA",2), expectNvs("sS",1), expectNvs("sW",1), expectNvs("sR",1),
      tap("log.end"), wait(200), tap("end.session"), wait(200), expectText("KEEP OPEN"),
      tap("sheet.back"), wait(200), expectNvs("sA",2), expectText("VIEW / EDIT"),
    }})},
    {"explicitly-ending-resets-session-and-keeps-day", kip, join({sessionLogs, openSummary, {
      tap("summary.close"), wait(300), expectNoText("IN PROGRESS"), expectNvs("sA",0), expectNvs("sS",0),
      expectNvs("sW",0), expectNvs("sR",0),
    }, openLog, {
      expectText("+17/100"), expectNvs("dA",2), expectNvs("dS",1), expectNvs("dW",1), expectNvs("dR",1), expectNvs("gained",17),
      tap("log.history"), wait(300), tapLabel("DEC 4"), wait(200), expectText("REST"), expectText("WARM-UP"),
    }})},
    {"climber-tile-opens-the-cave", kip, join({{wait(500)}, openLog, {
      tap("log.change"), wait(500), expectText("CHOOSE CLIMBER"), expectText("BACK"),
    }})},
    {"clock-tile-opens-with-the-current-time", kip, join({{
      wait(500), setRtc(2025, 3, 9, 7, 42), wait(700), expectText("HAPPY 50 MAR 9 7:42 AM Kip"),
    }, openClock, {
      expectText("MAR 9 2025"), expectText("7 42 AM"), expectText("CANCEL HOME"), expectText("SAVE"),
      tap("clock.hour+"), wait(300), expectText("HOUR MIN AM/PM"), expectText("MONTH DAY YEAR"), expectNvs("dA", 0),
    }})},
    {"logging-adds-at-most-100-a-day-then-shows-max", {1,0,true}, join({sendFourTimes,sendFourTimes,{tap("send"),wait(300),tap("send"),wait(300)}, {
      expectText("HAPPY 100"), wait(1000),
    }, openLog, {
      expectText("+100/100"), tap("log.done"), wait(300),
      tap("attempt"), wait(300), expectText("MAX"), expectText("HAPPY 100"), expectNvs("happy", 100), expectNvs("gained", 100),
    }})},
    {"a-log-floats-only-the-points-it-earned", {1,60,true}, join({reach38, {
      expectText("HAPPY 98"), tap("send"), wait(300), expectText("+2"), expectNoText("+10"), expectText("HAPPY 100"),
    }})},
    {"activity-gains-respect-the-cap", {1,60,true}, join({reach38, {wait(1000)}, openLog, {
      expectText("+38/100"), tap("menu.activities"), wait(200), expectText("+2 +0"), tap("sheet.back"), wait(200), tap("log.done"), wait(300),
      tap("attempt"), wait(1000),
    }, openLog, {
      expectText("+40/100"), tap("menu.activities"), wait(200), expectText("+0 +0"),
    }})},
    {"the-meter-never-goes-past-100", {1, 95, true}, {
      wait(500), tap("send"), wait(300), expectText("+5"), expectNoText("+10"), expectText("HAPPY 100"), expectNvs("happy", 100), expectNvs("gained", 5),
      wait(1000), tap("attempt"), wait(300), expectText("MAX"), expectText("HAPPY 100"), expectNvs("happy", 100), expectNvs("gained", 5),
    }},
    {"meter-is-red-at-30", {1, 30, true}, {wait(500), expectText("HAPPY 30"), expectPixel(50, 10, 232, 72, 96)}},
    {"meter-is-amber-at-31", {1, 31, true}, {wait(500), expectText("HAPPY 31"), expectPixel(50, 10, 240, 180, 60)}},
    {"meter-is-amber-at-60", {1, 60, true}, {wait(500), expectText("HAPPY 60"), expectPixel(50, 10, 240, 180, 60)}},
    {"meter-is-green-at-61", {1, 61, true}, {wait(500), expectText("HAPPY 61"), expectPixel(50, 10, 90, 200, 120)}},
    {"a-day-with-nothing-logged-drops-10", kip, join({{wait(500)}, nextDay, {
      expectText("HAPPY 40 DEC 5 9:00 AM Kip"), expectNvs("happy", 40),
    }})},
    {"a-logged-rest-protects-the-day", kip, join({{wait(500)}, openLog, {
      tap("log.rest"), wait(300), expectText("HAPPY 50"),
    }, nextDay, {
      expectText("HAPPY 50 DEC 5 9:00 AM Kip"), expectNvs("happy", 50),
    }})},
    {"any-log-protects-the-day", kip, join({{wait(500), tap("attempt"), wait(300)}, nextDay, {
      expectText("HAPPY 52 DEC 5 9:00 AM Kip"), expectNvs("happy", 52),
    }})},
    {"a-new-day-starts-today-at-0", kip, join({{wait(500), tap("attempt"), wait(300)}, nextDay, openLog, {
      expectText("+0/100"), expectNvs("gained", 0), expectNvs("dA", 0),
    }})},
    {"every-empty-day-in-a-gap-drops-10", kip, {
      wait(500), setRtc(2026, 12, 7, 9, 0), reboot(), wait(500), expectText("HAPPY 20 DEC 7 9:00 AM Kip"), expectNvs("happy", 20),
    }},
    {"a-gap-after-a-logged-day-drops-10-per-empty-day", kip, {
      wait(500), tap("attempt"), wait(300), setRtc(2026, 12, 7, 9, 0), reboot(), wait(500),
      expectText("HAPPY 32 DEC 7 9:00 AM Kip"), expectNvs("happy", 32),
    }},
    {"happiness-stops-at-0", {1, 15, true}, {
      wait(500), setRtc(2026, 12, 6, 9, 0), reboot(), wait(500), expectText("HAPPY 0"), expectNvs("happy", 0),
    }},
    {"undo-takes-back-the-last-log", kip, join({{
      wait(500), tap("send"), wait(300), expectText("UNDO"), expectText("HAPPY 60"), wait(1000),
      tap("undo"), wait(300), expectText("UNDONE"), expectText("HAPPY 50"), expectNoText("UNDO"),
      expectNvs("happy", 50), expectNvs("dS", 0), expectNvs("gained", 0), wait(1000),
    }, openLog, {
      expectText("+0/100"), tap("log.end"), wait(300), expectNvs("sS",0),
    }})},
    {"undo-is-gone-after-15-seconds", kip, join({{
      wait(500), tap("send"), wait(14700), expectText("UNDO"), wait(500),
    }, undoDoesNothing})},
    {"only-the-last-log-can-be-undone", kip, {
      wait(500), tap("attempt"), wait(300), tap("send"), wait(300), tap("undo"), wait(300), expectText("HAPPY 52"), expectNoText("UNDO"),
      tap("undo"), wait(300), expectNvs("happy", 52), expectNvs("dA", 1),
    }},
    {"opening-the-log-sheet-keeps-undo", kip, join({{wait(500), tap("send"), wait(300)}, openLog, {
      tap("log.done"), wait(300),
    }, undoStillWorks})},
    {"ending-the-session-ends-undo", kip, join({{wait(500), tap("send"), wait(300)}, openSummary, {
      tap("summary.close"), wait(300),
    }, undoDoesNothing})},
    {"opening-the-clock-keeps-undo", kip, join({{wait(500), tap("send"), wait(300)}, openClock, {
      tap("clock.cancel"), wait(200), expectText("MORE"), tap("sheet.home"), wait(300),
    }, undoStillWorks})},
    {"opening-the-cave-keeps-undo", kip, join({{wait(500), tap("send"), wait(300)}, openCave, {
      tap("select.back"), wait(300),
    }, undoStillWorks})},
    {"petting-floats-two-hearts-and-changes-no-number", dusty, {
      wait(1000), tap("pet.dusty"), wait(100), expectColorIn(104, 96, 17, 22, 240, 80, 110), expectColorIn(121, 96, 17, 22, 240, 80, 110),
      expectText("HAPPY 50"), expectNoText("UNDO"), expectNvs("happy", 50), wait(1500), expectText("HAPPY 50"),
    }},
    {"taps-elsewhere-in-the-scene-do-nothing", dusty, {
      wait(1000), tap("scene-left"), wait(300), expectText("HAPPY 50"), expectNoText("UNDO"), expectNvs("happy", 50),
    }},
    {"holding-opens-the-cave", kip, join({{wait(500)}, openCave, {
      expectText("CHOOSE CLIMBER"), expectText("BACK"),
    }})},
    {"a-hold-does-not-press-the-button-under-it", kip, {
      wait(500), hold("attempt.only", 700), wait(300), expectNoText("CHOOSE CLIMBER"), expectText("BOULDER"),
      tap("sheet.back"), wait(300), expectText("HAPPY 50"), expectNvs("happy", 50),
    }},
    {"cave-back-keeps-the-climber", kip, join({{wait(500)}, openCave, {
      tap("select.craggy"), wait(500), expectText("CRAGGY"), tap("info.back"), wait(500), tap("select.back"), wait(500),
      expectText("HAPPY 50 DEC 4 3:05 PM Kip"), expectNvs("character", 1),
    }})},
    {"clock-minute-wraps-from-59-to-0", kip, join({{wait(500), setRtc(2026, 12, 4, 15, 59), wait(700)}, openClock, {
      expectText("59"), tap("clock.min+"), wait(300), expectText("00"), expectText("3"),
      tap("clock.min-"), wait(300), expectText("59"),
    }})},
    {"clock-hour-wraps-from-12-to-1", kip, join({{wait(500), setRtc(2026, 12, 4, 12, 30), wait(700)}, openClock, {
      expectText("12"), expectText("PM"), tap("clock.hour+"), wait(300), expectText("1"), expectText("PM"),
      tap("clock.hour-"), wait(300), expectText("12"), expectText("PM"),
    }})},
    {"clock-am-pm-flips", kip, join({{wait(500)}, openClock, {
      expectText("PM"), tap("clock.ampm+"), wait(300), expectText("AM"), expectText("3"),
      tap("clock.ampm-"), wait(300), expectText("PM"),
    }})},
    {"clock-has-no-feb-29-in-a-non-leap-year", kip, join({{wait(500), setRtc(2028, 2, 29, 10, 0), wait(700)}, openClock, {
      expectText("FEB 29 2028"), expectText("10 00 AM"), tap("clock.year+"), wait(300), expectText("FEB 28 2029"), expectText("10 00 AM"),
      tap("clock.day+"), wait(300), expectText("FEB 1 2029"), tap("clock.day-"), wait(300), expectText("FEB 28 2029"),
    }})},
    {"holding-a-clock-button-keeps-stepping", kip, join({{wait(500)}, openClock, {
      expectText("05"), hold("clock.min+", 1500), wait(300), expectNoText("05"), expectNoText("06"), expectNoText("07"),
    }})},
    {"clock-cancel-leaves-the-old-time", kip, join({{wait(500)}, openClock, {
      tap("clock.min+"), wait(300), tap("clock.hour+"), wait(300), expectText("06"), expectText("4"),
      tap("clock.cancel"), wait(200), expectText("MORE"), tap("sheet.home"), wait(30), expectText("HAPPY 50 DEC 4 3:05 PM Kip"), wait(700), expectText("HAPPY 50 DEC 4 3:05 PM Kip"),
    }, openClock, {
      expectText("05"), expectText("3"),
    }})},
    {"cancel-does-nothing-on-a-clock-never-set", newBoard, join({toClock, {
      tap("clock.min+"), wait(300), tap("clock.hour+"), wait(300), expectText("01"), expectText("1"),
      tap("clock.cancel"), wait(1500), expectText("HOUR MIN AM/PM"), expectText("MONTH DAY YEAR"), expectText("01"), expectText("1"), expectNoText("CANCEL"),
      reboot(), wait(500), expectText("SAVE"), expectNoText("CANCEL"), expectText("00"), expectText("12"),
    }})},
    {"a-long-press-on-a-bezel-circle-does-nothing", kip, {
      wait(500), hold("bezel.left", 700), wait(300), expectText("HAPPY 50"), expectNvs("dA", 0), expectNoText("CHOOSE CLIMBER"),
    }},
    {"a-long-press-on-the-bezel-under-the-log-sheet-does-nothing", kip, join({{wait(500)}, openLog, {
      hold("bezel.middle", 700), wait(300), expectText("BACK"), expectText("+0/100"),
    }})},
    {"a-drained-clock-battery-asks-for-the-clock-from-the-last-saved-day", kip, {
      wait(500), setRtc(2085, 7, 19, 14, 22), drainClockBattery(), reboot(), wait(500),
      expectText("HOUR MIN AM/PM"), expectText("MONTH DAY YEAR"), expectText("DEC 4 2026"), expectText("12 00 PM"),
      expectText("SAVE"), expectNoText("CANCEL"), expectNoText("CHOOSE CLIMBER"),
      tap("clock.save"), wait(700), expectText("HAPPY 50 DEC 4 12:00 PM Kip"),
      reboot(), wait(500), expectText("HAPPY 50 DEC 4 12:00 PM Kip"), expectNoText("SAVE"),
    }},
    {"a-clock-flagged-while-running-changes-nothing", kip, {
      wait(500), setRtc(2026, 12, 10, 9, 0), drainClockBattery(), wait(1500),
      expectText("HAPPY 50 DEC 4 3:05 PM Kip"), expectNvs("ymd", 20261204), expectNvs("happy", 50),
    }},
    {"undo-tapped-just-after-midnight-does-nothing", kip, {
      wait(500), tap("send"), wait(300), expectText("HAPPY 60"), expectText("UNDO"),
      setRtc(2026, 12, 5, 0, 0), tap("undo"), wait(1000),
      expectNoText("UNDONE"), expectText("HAPPY 60 DEC 5 12:00 AM Kip"), expectNvs("ymd", 20261205), expectNvs("happy", 60),
    }},
    {"undo-ends-at-midnight", kip, {
      wait(500), setRtc(2026, 12, 4, 23, 59), wait(57000), tap("send"), wait(4000),
      expectText("HAPPY 60 DEC 5 12:00 AM Kip"), expectNoText("UNDO"), tap("undo"), wait(300),
      expectNoText("UNDONE"), expectNvs("happy",60), expectNvs("ymd", 20261205), expectNvs("happy", 60),
    }},
    {"a-save-writes-one-blob-and-no-separate-keys", newBoard, join({firstBoot, {
      tap("attempt"), wait(300), expectText("HAPPY 52"), expectNvs("dA", 1),
      expectStored("state", true), expectStored("character", true), expectStored("happy", false), expectStored("ymd", false),
      expectStored("gained", false), expectStored("prot", false), expectStored("dA", false), expectStored("dR", false),
    }})},
    {"an-old-save-loads-every-field-and-moves-to-the-blob", kip, join({{
      wait(500), eraseStored("state"),
      storeInt("happy", 70), storeInt("ymd", 20261204), storeInt("gained", 9), storeUChar("prot", 1),
      storeInt("dA", 1), storeInt("dS", 0), storeInt("dW", 1), storeInt("dT", 0), storeInt("dE", 0), storeInt("dR", 1),
      reboot(), wait(500), expectText("HAPPY 70 DEC 4 3:05 PM Kip"), expectStored("state", true),
      eraseStored("happy"), eraseStored("ymd"), eraseStored("gained"), eraseStored("prot"), eraseStored("dA"),
      eraseStored("dS"), eraseStored("dW"), eraseStored("dT"), eraseStored("dE"), eraseStored("dR"),
      reboot(), wait(500), expectText("HAPPY 70 DEC 4 3:05 PM Kip"),
      expectNvs("gained", 9), expectNvs("prot", 1), expectNvs("dA", 1), expectNvs("dW", 1), expectNvs("dR", 1),
    }, openLog, {
      expectText("+9/100"), tap("log.done"), wait(300),
      setRtc(2026, 12, 5, 9, 0), wait(1000), expectText("HAPPY 70 DEC 5 9:00 AM Kip"),
    }})},
    {"saving-a-later-date-moves-today-there-without-decay", kip, join({{
      wait(500), tap("attempt"), wait(300), tap("send"), wait(300), expectText("HAPPY 62"),
    }, openClock, {
      tap("clock.day+"), wait(300), tap("clock.save"), wait(200), expectText("MOVE DATES?"), tapLabel("MOVE & SAVE"), wait(200), expectText("MORE"), tap("sheet.home"), wait(700), expectText("HAPPY 62 DEC 5 3:05 PM Kip"),
      expectNvs("ymd", 20261205), expectNvs("gained", 12), expectNvs("prot", 1), expectNvs("dA", 1), expectNvs("dS", 1),
    }, openLog, {
      expectText("+12/100"),
    }})},
    {"an-rtc-behind-the-saved-day-relabels-it-then-rolls-on", kip, {
      wait(500), tap("attempt"), wait(300), expectText("HAPPY 52"),
      setRtc(2026, 12, 2, 9, 0), wait(1000), expectText("HAPPY 52 DEC 2 9:00 AM Kip"),
      expectNvs("ymd", 20261202), expectNvs("gained", 2), expectNvs("prot", 1),
      setRtc(2026, 12, 3, 9, 0), wait(1000), expectText("HAPPY 52 DEC 3 9:00 AM Kip"),
      expectNvs("ymd", 20261203), expectNvs("gained", 0), expectNvs("dA", 0),
    }},
    {"a-power-cut-while-saving-a-later-clock-costs-nothing", kip, join({{wait(500)}, openClock, {
      tap("clock.day+"), wait(300), cutPowerBeforeNextWrite(), tap("clock.save"), wait(300), reboot(), wait(500),
      expectText("HAPPY 50"), expectNvs("happy", 50),
    }})},
    {"a-power-cut-while-saving-an-earlier-clock-costs-nothing", kip, join({{wait(500)}, openClock, {
      tap("clock.day-"), wait(300), cutPowerBeforeNextWrite(), tap("clock.save"), wait(300), reboot(), wait(500),
      expectText("HAPPY 50 DEC 3"), expectNvs("happy", 50), expectNvs("ymd", 20261203),
    }})},
    // The sheet holds off the RTC's reads, so two days pass on the RTC while
    // the pet stays on DEC 4, and the day saved lies between the two.
    {"a-power-cut-while-saving-a-day-the-rtc-has-passed-costs-nothing", kip, join({{wait(500)}, openClock, {
      setRtc(2026, 12, 6, 15, 5), wait(300), tap("clock.day+"), wait(300), cutPowerAfterClockWrite(), tap("clock.save"), wait(300),
      reboot(), wait(500), expectText("HAPPY 50 DEC 5"), expectNvs("happy", 50), expectNvs("ymd", 20261205),
    }})},
    {"clock-save-stores-the-time", kip, join({{wait(500)}, openClock, {
      tap("clock.hour+"), wait(300), tap("clock.save"), wait(200), expectText("MORE"), tap("sheet.home"), wait(700), expectText("HAPPY 50 DEC 4 4:05 PM Kip"),
      reboot(), wait(500), expectText("HAPPY 50 DEC 4 4:05 PM Kip"),
    }})},
    {"turning-off-keeps-climber-happiness-day-and-session-counts", kip, join({{
      wait(500), tap("attempt"), wait(300), tap("send"), wait(300),
    }, openLog, {
      tap("log.rest"), wait(1000), expectText("HAPPY 62"), reboot(), wait(500),
      expectText("HAPPY 62 DEC 4 3:05 PM Kip"), expectNvs("dA", 1), expectNvs("dS", 1), expectNvs("dR", 1), expectNvs("sA", 1),
    }, openLog, {
      expectText("+12/100"), tap("log.end"), wait(300),
      expectNvs("sA",1), expectNvs("sS",1), expectNvs("sR",1), expectNvs("gained",12),
    }})},
    {"bezel-circles-act-as-attempt-log-and-send", kip, {
      wait(500), tap("bezel.left"), wait(300), expectText("+2"), expectText("HAPPY 52"),
      tap("bezel.right"), wait(300), expectText("+10"), expectText("HAPPY 62"), wait(1000),
      tap("bezel.middle"), wait(300), expectText("BACK"), expectText("+12/100"),
      tap("bezel.left"), wait(300), expectText("HAPPY 62"), expectText("ATTEMPT MENU SEND"),
    }},
    {"a-boot-near-the-millis-wrap-paints-and-reads-the-clock", kipBeforeWrap, {
      wait(1000), expectText("HAPPY 50 DEC 4 3:05 PM Kip"),
    }},
    {"paints-keep-working-after-a-stall-across-the-millis-wrap", kipBeforeWrap, {
      wait(500), stallAcrossWrap(), wait(61000), expectText("HAPPY 50 DEC 4 3:06 PM Kip"),
    }},
    {"logs-keep-working-across-the-millis-wrap", kipBeforeWrap, {
      wait(9000), tap("send"), wait(300), expectText("HAPPY 60"), wait(1500),
      tap("attempt"), wait(300), expectText("+2"), expectText("HAPPY 62"), expectNvs("happy", 62),
    }},
    {"animations-keep-working-across-the-millis-wrap", kipBeforeWrap, {
      wait(9600), tap("send"), wait(500), expectText("+10"), wait(3000), expectNoText("+10"),
    }},
    {"holding-opens-the-cave-across-the-millis-wrap", kipBeforeWrap, {
      wait(9700), hold("scene-right", 1600), wait(300), expectText("CHOOSE CLIMBER"),
    }},
    {"undo-keeps-working-across-the-millis-wrap", kipBeforeWrap, {
      wait(8000), tap("send"), wait(1000), expectText("UNDO"), wait(2000), expectText("UNDO"), tap("undo"), wait(300),
      expectText("UNDONE"), expectText("HAPPY 50"), expectNvs("happy", 50),
    }},
    {"undo-leaves-on-time-across-the-millis-wrap", kipBeforeWrap, {
      wait(7000), tap("send"), wait(14700), expectText("UNDO"), wait(500), expectNoText("UNDO"),
    }},
    {"paints-keep-working-across-the-millis-wrap", kipBeforeWrap, {
      wait(9000), tap("log"), wait(300), expectText("BACK"), wait(1000), tap("log.done"), wait(300), expectText("ATTEMPT MENU SEND"),
      wait(60000), expectText("HAPPY 50 DEC 4 3:06 PM Kip"),
    }},
    {"a-pet-left-on-past-midnight-starts-a-new-day", kipAt20, join({sendFourTimes, {
      setRtc(2026, 12, 4, 23, 59), wait(61000), expectText("HAPPY 60 DEC 5 12:00 AM Kip"),
    }, openLog, {
      expectText("+0/100"), tap("log.done"), wait(300), tap("attempt"), wait(180), tapLabel("CONTINUE"), wait(300), expectText("+2"), expectText("HAPPY 62"),
    }})},
    {"a-log-just-after-the-date-turns-counts-for-the-new-day", kip, {
      wait(700), setRtc(2026, 12, 5, 9, 0), tap("send"), wait(1000),
      expectText("HAPPY 50 DEC 5 9:00 AM Kip"), expectNvs("ymd", 20261205), expectNvs("gained", 10), expectNvs("dS", 1),
    }},
    {"a-pet-left-on-past-midnight-drops-10-for-an-empty-day", kip, {
      wait(500), setRtc(2026, 12, 4, 23, 59), wait(61000), expectText("HAPPY 40 DEC 5 12:00 AM Kip"), expectNvs("happy", 40),
    }},
    {"an-earlier-clock-does-not-freeze-day-handling", kipAt20, join({sendFourTimes, openClock, {
      tap("clock.day-"), wait(300), tap("clock.day-"), wait(300), tap("clock.day-"), wait(300), expectText("DEC 1 2026"),
      tap("clock.save"), wait(200), expectText("MOVE DATES?"), tapLabel("MOVE & SAVE"), wait(200), expectText("MORE"), tap("sheet.home"), wait(700), expectText("DEC 1 3:05 PM Kip"),
      setRtc(2026, 12, 2, 9, 0), reboot(), wait(500), expectText("DEC 2 9:00 AM Kip"),
    }, openLog, {
      expectText("+0/100"),
    }})},
  };
  // The Core2's panel tells two fingers apart only on different rows. Side by side they read as one touch.
  std::vector<Scenario> twoFingers = inEitherSlotOrder({
    {"a-thumb-resting-on-a-bezel-circle-does-not-block-send", kip, {
      wait(500), rest("bezel.left"), wait(100), tap("send"), wait(300), expectText("+10"), expectText("HAPPY 60"),
      wait(500), expectNoText("CHOOSE CLIMBER"), lift("bezel.left"), wait(300),
      expectText("HAPPY 60"), expectNvs("happy", 60), expectNvs("dS", 1), expectNvs("dA", 0),
    }},
    {"a-finger-resting-on-the-scene-does-not-block-attempt", kip, {
      wait(500), rest("scene-right"), wait(100), tap("attempt"), wait(300), expectText("+2"), expectText("HAPPY 52"),
      wait(500), expectNoText("CHOOSE CLIMBER"), lift("scene-right"), wait(300),
      expectText("HAPPY 52"), expectNvs("happy", 52), expectNvs("dA", 1),
    }},
    {"a-second-finger-cancels-the-button-under-the-first", kip, {
      wait(500), rest("send"), wait(50), tap("scene-left"), wait(200), lift("send"), wait(300),
      expectText("HAPPY 50"), expectNoText("+10"), expectNvs("happy", 50), expectNvs("dS", 0),
    }},
    {"the-second-finger-keeps-the-touch-when-the-first-lifts", kip, {
      wait(500), rest("scene-left"), wait(100), rest("send"), wait(100), lift("scene-left"), wait(100), lift("send"), wait(300),
      expectText("+10"), expectText("HAPPY 60"), expectNvs("happy", 60), expectNvs("dS", 1),
    }},
    {"a-thumb-resting-on-the-bezel-presses-nothing", kip, {
      wait(500), rest("bezel.left"), wait(2000), expectNoText("CHOOSE CLIMBER"), expectText("HAPPY 50"),
      tap("send"), wait(300), expectText("+10"), expectText("HAPPY 60"),
      wait(500), lift("bezel.left"), wait(300), expectText("HAPPY 60"), expectNvs("dS", 1), expectNvs("dA", 0),
    }},
    {"a-resting-thumb-that-shifts-on-the-bezel-still-presses-nothing", kip, {
      wait(500), rest("bezel.left"), wait(200), nudge("bezel.left", 9, 0), wait(600), lift("bezel.left"), wait(300),
      expectText("HAPPY 50"), expectNvs("dA", 0), expectNoText("CHOOSE CLIMBER"),
    }},
    {"a-hold-opens-the-cave-only-for-the-second-finger", kip, {
      wait(500), rest("bezel.left"), wait(300), rest("scene-right"), wait(300), expectNoText("CHOOSE CLIMBER"),
      wait(1300), expectText("CHOOSE CLIMBER"), lift("scene-right"), lift("bezel.left"), wait(300),
      expectText("CHOOSE CLIMBER"), expectNvs("dA", 0),
    }},
  });
  cases.insert(cases.end(), twoFingers.begin(), twoFingers.end());

  // The seeds' old keys hold happiness 30, so a pet at another number came from the blob.
  const Pet kipV1 = {70, {20261204, 9, true, 1, 0, 1, 0, 0, 1}, {1, 0, 1, 0, 0, 1}};
  const Pet dustyV2 = {64, {20261204, 4, true, 2}, {2}, {20261101, 12, 2}, {3, 9, 140, 31, 180, 20261130, 36, 120}, {70}};
  const Seed kipWithV1 = {1, 30, true, 0, 0, {2026, 12, 4, 15, 5}, v1Save(kipV1)};
  const Seed dustyWithV2 = {0, 30, true, 0, 0, {2026, 12, 4, 15, 5}, v2Save(dustyV2, {20261203})};
  std::vector<Scenario> pets = {
    {"a-version-1-save-loads-into-the-climbers-pet-and-saves-as-version-2", kipWithV1, {
      wait(500), expectText("HAPPY 70 DEC 4 3:05 PM Kip"), expectNvs("version", 4), expectNvs("happy", 70),
      expectNvs("gained", 9), expectNvs("prot", 1), expectNvs("dA", 1), expectNvs("dW", 1), expectNvs("dR", 1),
      expectNvs("sA", 1), expectNvs("sW", 1), expectNvs("sR", 1), expectNvs("born", 20261204),
      tap("attempt"), wait(300), expectText("HAPPY 72"), reboot(), wait(500), expectText("HAPPY 72 DEC 4 3:05 PM Kip"),
      expectNvs("dA", 2), expectNvs("sA", 2),
    }},
    {"a-version-2-save-keeps-every-field-of-the-pet-and-the-world", dustyWithV2, join({{
      wait(500), expectText("HAPPY 64 DEC 4 3:05 PM Dusty"),
    }, openClock, {
      tap("clock.day+"), wait(300), tap("clock.save"), wait(200), expectText("MORE"), tap("sheet.home"), wait(700), expectText("HAPPY 64 DEC 5 3:05 PM Dusty"),
      reboot(), wait(500), expectText("HAPPY 64 DEC 5 3:05 PM Dusty"), expectNvs("version", 4),
      expectNvs("happy", 64), expectNvs("ymd", 20261205), expectNvs("gained", 4), expectNvs("prot", 1),
      expectNvs("dA", 2), expectNvs("sA", 2), expectNvs("born", 20261101), expectNvs("loggedDays", 12), expectNvs("stage", 2),
      expectNvs("streak", 3), expectNvs("bestStreak", 9), expectNvs("totalAttempts", 140), expectNvs("totalSends", 31),
      expectNvs("totalLogs", 180), expectNvs("weekStart", 20261130), expectNvs("weekGain", 36), expectNvs("bestWeek", 120),
      expectNvs("energy", 70), expectNvs("lastCall", 20261203),
    }})},
    {"confirming-another-climber-keeps-happiness-and-day-counts", kip, join({{wait(500), tap("attempt"), wait(300)}, openCave, {
      tap("select.craggy"), wait(500), tap("info.confirm"), wait(500),
      expectText("HAPPY 52 DEC 4 3:05 PM Craggy"), expectNoText("SAVE"),
      expectNvs("character", 2), expectNvs("happy", 52), expectNvs("dA", 1),
    }, openLog, {
      expectText("+2/100"),
    }})},
  };
  cases.insert(cases.end(), pets.begin(), pets.end());

  std::vector<Scenario> tiles = {
    {"main-menu-always-shows-history", kip, join({{wait(500)}, openLog, {
      expectText("ACTIVITIES SESSION"), expectText("PROGRESS MORE"), expectText("BACK HISTORY CLIMBER"),
    }})},
  };
  std::vector<Scenario> stats = {
    {"progress-back-returns-to-menu", kip, join({{wait(500)}, openLog, {
      tap("log.stats"), wait(300), expectText("PROGRESS"), expectText("BACK"), expectNoText("CLIMBER"),
      rest("sheet.back"), wait(100), expectColorIn(22,210,64,11,255,214,120), lift("sheet.back"), wait(300),
      expectText("MENU"), expectText("HISTORY"), expectNvs("happy",50),
    }})},
  };
  std::vector<Scenario> game = {
    {"rest-mode-games-share-a-countdown", kip, join({{wait(500)}, openLog, {
      tap("menu.more"), wait(200), tapLabel("REST MODE"), wait(200), expectText("3:00"), shot("setup"),
      tapLabel("START REST"), wait(200), expectText("REST BREAK"), shot("games"),
      tapLabel("BETA RECALL"), wait(600), expectText("WATCH"), shot("recall"),
      tapLabel("GAMES"), wait(200), tapLabel("GEAR PAIRS"), wait(200), expectText("MATCH THE GEAR"), shot("pairs"),
      tapLabel("GAMES"), wait(200), tapLabel("STICK IT"), wait(500), expectText("TAP ON GREEN"), shot("stick"),
      tapLabel("JUST REST"), wait(200), expectText("TIME LEFT"), expectNoText("3:00"), shot("quiet"),
      tapLabel("END REST"), wait(300), expectBuzz(false), expectNvs("happy",50), expectNvs("energy",100),
    }})},
    {"rest-shortcut-buzzes-twice-and-interrupts-game", kip, {
      wait(500), tap("attempt"), wait(500), expectText("BREAK TIMER"), shot("shortcut"), tap("rest.break"), wait(200),
      tapLabel("-30 SEC"), wait(160), tapLabel("-30 SEC"), wait(160), tapLabel("-30 SEC"), wait(160),
      tapLabel("-30 SEC"), wait(160), tapLabel("-30 SEC"), wait(160), expectText("0:30"),
      tapLabel("START REST"), wait(200), tapLabel("GEAR PAIRS"), wait(29800), expectBuzz(true), expectTone(false),
      expectText("REST DONE"), shot("done"), wait(200), expectBuzz(false), wait(180), expectBuzz(true),
      wait(300), expectBuzz(false), tapLabel("+30 SEC"), wait(200), expectText("0:30"), expectText("TIME LEFT"),
    }},
    {"catch-waits-for-start-and-back-returns-to-games", kip, join({{wait(500)}, openLog, {
      tap("menu.more"), wait(200), tapLabel("REST MODE"), wait(200), tapLabel("START REST"), wait(200),
      tapLabel("CATCH"), wait(200), expectText("TILT TO MOVE"), expectNoText("SCORE 0"),
      tapLabel("START"), wait(300), expectText("SCORE 0"), shot("catch"), tap("sheet.back"), wait(200), expectText("REST BREAK"), expectNvs("happy",50),
    }})},
  };
  for (const std::vector<Scenario> *more : {&tiles, &stats, &game})
  {
    cases.insert(cases.end(), more->begin(), more->end());
  }

  // Kip with the pet saved today at the given energy, everything else new.
  auto kipWithEnergy = [](int level) {
    Pet p = kNewPet;
    p.progress.ymd = 20261204;
    p.energy.level = level;
    return Seed{1, 30, true, 0, 0, {2026, 12, 4, 15, 5}, v2Save(p, {})};
  };
  std::vector<Scenario> energy = {
    {"an-attempt-spends-10-energy-and-still-earns-2", kip, {
      wait(500), expectNvs("energy", 100), tap("attempt"), wait(300), expectNvs("energy", 90), expectText("HAPPY 52"), expectNvs("happy", 52),
    }},
    {"a-send-spends-20-energy-and-still-earns-10", kip, {
      wait(500), tap("send"), wait(300), expectNvs("energy", 80), expectText("HAPPY 60"), expectNvs("happy", 60),
    }},
    {"a-warm-up-spends-5-training-25-and-endurance-30", kip, join({{wait(500)}, openLog, {
      tap("log.warmup"), wait(200), tapLabel("QUICK LOG"), wait(1000), expectNvs("energy", 95),
    }, openLog, {
      tap("log.training"), wait(200), tapLabel("QUICK LOG"), wait(1000), expectNvs("energy", 70),
    }, openLog, {
      tap("log.training"), wait(200), tapLabel("QUICK LOG"), wait(300), tap("shortcut.session"), wait(200),
      tapLabel("VIEW"), wait(200), tap("entry.first"), wait(200), tapLabel("CHANGE TYPE"), wait(200),
      tapLabel("ENDURANCE"), wait(300), expectNvs("energy",40), expectNvs("happy",63),
    }})},
    {"a-logged-rest-brings-back-60-energy-up-to-100", kipWithEnergy(20), join({{wait(500)}, openLog, {
      tap("log.rest"), wait(1000), expectNvs("energy", 80),
    }, openLog, {
      tap("log.rest"), wait(1000), expectNvs("energy", 100), expectText("HAPPY 50"),
    }})},
    {"energy-stops-at-0-and-logging-still-pays", kipWithEnergy(10), {
      wait(500), tap("send"), wait(300), expectNvs("energy", 0), expectText("HAPPY 60"),
      wait(1500), tap("attempt"), wait(300), expectNvs("energy", 0), expectText("HAPPY 62"), expectNvs("gained", 12),
    }},
    {"each-new-day-brings-back-10-energy", kipWithEnergy(40), join({{wait(500)}, nextDay, {
      expectNvs("energy", 50), setRtc(2026, 12, 8, 9, 0), wait(1000), expectNvs("energy", 80), expectText("DEC 8"),
    }})},
    {"a-new-day-brings-energy-back-to-100-at-most", kipWithEnergy(95), join({{wait(500)}, nextDay, {
      expectNvs("energy", 100),
    }})},
    {"setting-the-clock-to-a-later-day-brings-back-no-energy", kipWithEnergy(40), join({{wait(500)}, openClock, {
      tap("clock.day+"), wait(300), tap("clock.save"), wait(200), expectText("MORE"), tap("sheet.home"), wait(700), expectText("DEC 5"), expectNvs("energy", 40),
    }})},
    {"undo-gives-back-the-energy", kip, {
      wait(500), tap("send"), wait(300), expectNvs("energy", 80), tap("undo"), wait(300), expectText("UNDONE"), expectNvs("energy", 100),
    }},
    {"energy-survives-a-reboot", kip, {
      wait(500), tap("send"), wait(300), reboot(), wait(500), expectNvs("energy", 80),
    }},
    {"the-gauge-shows-the-energy-and-hides-under-a-sheet", kip, join({{
      wait(500), expectText("ENERGY 100"), expectColorIn(61, 28, 20, 6, 90, 200, 120), tap("send"), wait(300), expectText("-20 ENERGY"), wait(3000), expectText("ENERGY 80"),
    }, openLog, {
      expectNoText("ENERGY"), tap("log.done"), wait(300), expectText("ENERGY 80"),
    }})},
    {"the-gauge-turns-yellow-below-60-and-orange-below-35", kipWithEnergy(59), {
      wait(500), expectText("ENERGY 59"), expectColorIn(61, 28, 20, 6, 230, 210, 70), tap("attempt"), wait(300), tap("attempt"), wait(300),
      wait(3000), expectText("ENERGY 39"), tap("attempt"), wait(3300), expectText("ENERGY 29"), expectColorIn(61, 28, 20, 6, 255, 120, 40),
    }},
    {"a-tired-climber-sweats-and-asks-for-a-rest-now-and-then", kipWithEnergy(30), {
      wait(500), expectText("REST?"), expectColorIn(0, 20, 320, 180, 130, 200, 255),
      wait(3000), expectNoText("REST?"), expectColorIn(0, 20, 320, 180, 130, 200, 255),
      wait(2000), expectText("REST?"),
    }},
    {"a-climber-at-35-energy-is-not-tired", kipWithEnergy(35), {
      wait(500), expectText("ENERGY 35"), expectNoText("REST?"),
    }},
    {"a-logged-rest-ends-the-tired-look", kipWithEnergy(30), join({{wait(500), expectText("REST?")}, openLog, {
      tap("log.rest"), wait(1000), expectNvs("energy", 90), wait(3500), expectText("ENERGY 90"), expectNoText("REST?"),
    }})},
  };
  cases.insert(cases.end(), energy.begin(), energy.end());

  // The PLAY sheet's Catch, tilted the way the day scripts tilt it: toward the
  // left edge 1.2 s after PLAY opens, toward the right 0.8 s later, then flat.
  const std::vector<Action> playWithDayTilts = {
    tap("log.play"), wait(1200), tilt(-700, 0, 714), wait(800), tilt(700, 0, 714), wait(800), tilt(0, 0, 1000),
  };
  std::vector<Scenario> catchGame = {
    {"play-starts-a-round-with-a-score-a-tilt-hint-and-a-full-bar", kip, join({{wait(500)}, openLog, {
      tap("log.play"), wait(300), expectText("CATCH"), expectText("SCORE 0"), expectText("< TILT TO RUN >"), expectNoText("AGAIN"),
      expectColorIn(270, 62, 10, 3, 255, 214, 120),
    }})},
    {"the-day-scripts-tilts-catch-four-holds-the-last-gold-for-6-points", kip, join({{wait(500)}, openLog, playWithDayTilts, {
      wait(500), expectText("+3"), expectText("SCORE 6"), expectNoText("< TILT TO RUN >"), wait(700), expectNoText("+3"),
    }})},
    // Kip's helmet red shows where Kip is.
    {"tilting-toward-an-edge-runs-the-climber-that-way", kip, join({{wait(500)}, openLog, {
      tap("log.play"), wait(1000), tilt(-700, 0, 714), wait(700), expectColorIn(30, 62, 80, 124, 238, 60, 41),
      tilt(700, 0, 714), wait(1600), expectColorIn(230, 62, 60, 124, 238, 60, 41),
    }})},
    // The MPU6886 reads the push that holds the board up, and M5Unified keeps
    // its axes on a Core2, so a Core2 leaning toward its left edge reads x above 0.
    {"a-core2-reading-x-above-0-leans-left-and-runs-the-climber-left", kip, join({{wait(500)}, openLog, {
      tap("log.play"), wait(1000), imuReads(500, 0, 866), wait(1200),
      expectColorIn(30, 62, 80, 124, 238, 60, 41), expectNoColorIn(170, 62, 120, 124, 238, 60, 41),
    }})},
    {"a-board-left-flat-catches-none-of-the-first-holds", kip, join({{wait(500)}, openLog, {
      tap("log.play"), wait(3800), expectText("SCORE 0"), expectText("< TILT TO RUN >"), wait(400), expectNoText("< TILT TO RUN >"),
    }})},
    {"the-round-ends-at-25-seconds-with-time-the-score-and-a-new-best", kip, join({{wait(500)}, openLog, playWithDayTilts, {
      wait(18200), expectColorIn(30, 62, 20, 3, 255, 120, 40), expectNoText("TIME!"),
      wait(4300), expectText("TIME!"), expectText("SCORE 12"), expectText("NEW BEST!"), expectText("AGAIN"), expectNoText("< TILT TO RUN >"),
      wait(1500), expectColorIn(30, 62, 260, 124, 255, 120, 140),
    }})},
    // Where the holds fall depends only on the round since the board started,
    // so these tilts score 12 in the first round, and a flat board 5 in the second.
    {"again-plays-another-round-and-keeps-the-best", kip, join({{wait(500)}, openLog, playWithDayTilts, {
      wait(22300), tap("sheet.again"), wait(300), expectText("SCORE 0"), expectText("< TILT TO RUN >"), expectNoText("TIME!"),
      expectNoText("AGAIN"), wait(25000), expectText("TIME!"), expectText("SCORE 5"), expectText("BEST 12"),
    }})},
    {"the-best-lasts-until-the-board-restarts", kip, join({{wait(500)}, openLog, playWithDayTilts, {
      wait(22300), expectText("NEW BEST!"), reboot(), wait(500),
    }, openLog, playWithDayTilts, {
      wait(22300), expectText("SCORE 12"), expectText("NEW BEST!"),
    }})},
    {"back-ends-a-round-and-play-starts-a-fresh-one", kip, join({{wait(500)}, openLog, playWithDayTilts, {
      wait(500), expectText("SCORE 6"), tap("sheet.back"), wait(300), expectText("REST BREAK"),
      tap("log.play"), wait(300), expectText("SCORE 0"), expectText("< TILT TO RUN >"),
    }})},
    {"the-game-earns-no-happiness-and-spends-no-energy", kip, join({{wait(500)}, openLog, playWithDayTilts, {
      wait(22300), expectText("TIME!"), expectNvs("happy", 50), expectNvs("energy", 100), expectNvs("gained", 0),
      tap("sheet.back"), wait(300), tapLabel("END REST"), wait(300), expectText("ATTEMPT"),
      expectNvs("happy",50), expectNvs("energy",100), expectNvs("totalLogs",0),
    }})},
  };
  cases.insert(cases.end(), catchGame.begin(), catchGame.end());

  // Life stages and stats. The device guide gives the stages' logged days and the week.
  auto kipAfter = [](int loggedDays, int stage) { return grown(1, loggedDays, stage); };
  std::vector<Scenario> growth = {
    {"a-logged-day-counts-once-however-many-logs-it-gets", kip, join({{
      wait(500), tap("attempt"), wait(300), tap("send"), wait(300),
    }, openLog, {
      tap("log.rest"), wait(1000), expectNvs("loggedDays", 1), expectNvs("stage", 0),
    }})},
    {"a-rest-day-is-a-logged-day", kip, join({{wait(500)}, openLog, {
      tap("log.rest"), wait(1000), expectNvs("loggedDays", 1),
    }})},
    {"the-third-logged-day-reaches-scrambler", kip, {
      wait(500), tap("attempt"), wait(300),
      setRtc(2026, 12, 5, 9, 0), wait(1000), tap("attempt"), wait(180), tapLabel("CONTINUE"), wait(300), expectNvs("loggedDays", 2), expectNvs("stage", 0),
      setRtc(2026, 12, 6, 9, 0), reboot(), wait(500), tap("attempt"), wait(180), tapLabel("CONTINUE"), wait(300), expectNvs("loggedDays", 3), expectNvs("stage", 1),
    }},
    {"a-day-without-a-log-adds-no-logged-day-and-takes-none-away", kip, {
      wait(500), tap("attempt"), wait(300),
      setRtc(2026, 12, 6, 9, 0), wait(1000), expectNvs("loggedDays", 1),
      tap("attempt"), wait(180), tapLabel("CONTINUE"), wait(300), expectNvs("loggedDays", 2), expectNvs("stage", 0),
    }},
    {"the-seventh-logged-day-reaches-sender", kipAfter(6, 1), {
      wait(500), tap("attempt"), wait(300), expectNvs("loggedDays", 7), expectNvs("stage", 2),
    }},
    {"the-thirtieth-logged-day-reaches-crusher", kipAfter(29, 2), {
      wait(500), tap("attempt"), wait(300), expectNvs("loggedDays", 30), expectNvs("stage", 3),
    }},
    {"the-hundredth-logged-day-reaches-legend-the-last-stage", kipAfter(99, 3), {
      wait(500), tap("attempt"), wait(300), expectNvs("loggedDays", 100), expectNvs("stage", 4),
      setRtc(2026, 12, 5, 9, 0), wait(1000), tap("attempt"), wait(180), tapLabel("CONTINUE"), wait(300), expectNvs("loggedDays", 101), expectNvs("stage", 4),
    }},
    {"undo-takes-the-logged-day-and-the-stage-back", kipAfter(2, 0), {
      wait(500), tap("attempt"), wait(300), expectNvs("loggedDays", 3), expectNvs("stage", 1),
      tap("undo"), wait(300), expectNvs("loggedDays", 2), expectNvs("stage", 0),
    }},
  };
  std::vector<Scenario> statRules = {
    {"each-log-counts-toward-the-climbs-sends-and-logs", kip, join({{
      wait(500), tap("attempt"), wait(300), tap("attempt"), wait(300), tap("send"), wait(300),
    }, openLog, {
      tap("log.warmup"), wait(200), tapLabel("QUICK LOG"), wait(1000), expectNvs("totalAttempts", 2), expectNvs("totalSends", 1), expectNvs("totalLogs", 4),
    }})},
    {"the-streak-grows-by-a-day-with-each-logged-day-in-a-row-and-waits-on-today", kip, {
      wait(500), tap("attempt"), wait(300), expectNvs("streak", 1),
      setRtc(2026, 12, 5, 9, 0), reboot(), wait(500), expectNvs("streak", 1),
      tap("attempt"), wait(180), tapLabel("CONTINUE"), wait(300), tap("send"), wait(300), expectNvs("streak", 2),
      setRtc(2026, 12, 6, 9, 0), wait(1000), tap("attempt"), wait(180), tapLabel("CONTINUE"), wait(300), expectNvs("streak", 3), expectNvs("bestStreak", 3),
    }},
    {"a-day-without-a-log-ends-the-streak-but-not-the-best", kip, {
      wait(500), tap("attempt"), wait(300),
      setRtc(2026, 12, 5, 9, 0), wait(1000), tap("attempt"), wait(180), tapLabel("CONTINUE"), wait(300), expectNvs("streak", 2),
      setRtc(2026, 12, 7, 9, 0), wait(1000), expectNvs("streak", 0), expectNvs("bestStreak", 2),
      tap("attempt"), wait(180), tapLabel("CONTINUE"), wait(300), expectNvs("streak", 1), expectNvs("bestStreak", 2),
    }},
    {"this-week-counts-the-happiness-gained-since-monday-against-the-best-week", kip, {
      wait(500), tap("attempt"), wait(300), tap("send"), wait(300),
      expectNvs("weekStart", 20261130), expectNvs("weekGain", 12), expectNvs("bestWeek", 12),
      setRtc(2026, 12, 6, 9, 0), wait(1000), tap("send"), wait(180), tapLabel("CONTINUE"), wait(300), expectNvs("weekGain", 22), expectNvs("bestWeek", 22),
      setRtc(2026, 12, 7, 9, 0), wait(1000), expectNvs("weekStart", 20261207), expectNvs("weekGain", 0), expectNvs("bestWeek", 22),
      tap("attempt"), wait(180), tapLabel("CONTINUE"), wait(300), expectNvs("weekGain", 2), expectNvs("bestWeek", 22),
    }},
    {"setting-the-clock-moves-this-week-with-today-and-keeps-the-streak", kip, join({{
      wait(500), tap("send"), wait(300),
    }, openClock, {
      tap("clock.day+"), wait(300), tap("clock.day+"), wait(300), tap("clock.day+"), wait(300), tap("clock.save"), wait(200), expectText("MOVE DATES?"), tapLabel("MOVE & SAVE"), wait(200), expectText("MORE"), tap("sheet.home"), wait(700),
      expectNvs("ymd", 20261207), expectNvs("weekStart", 20261207), expectNvs("weekGain", 10), expectNvs("streak", 1),
    }})},
    {"undo-takes-back-the-totals-the-streak-and-the-week", kip, {
      wait(500), tap("send"), wait(300), expectNvs("totalSends", 1), expectNvs("streak", 1), expectNvs("weekGain", 10),
      tap("undo"), wait(300), expectNvs("totalSends", 0), expectNvs("totalLogs", 0), expectNvs("streak", 0),
      expectNvs("bestStreak", 0), expectNvs("weekGain", 0), expectNvs("bestWeek", 0),
    }},
  };
  for (const std::vector<Scenario> *more : {&growth, &statRules})
  {
    cases.insert(cases.end(), more->begin(), more->end());
  }

  // What growth and stats show. The banner waits for the points pop to finish.
  const std::vector<Action> openStats = {tap("log"), wait(300), tap("log.stats"), wait(300)};
  // Each stage's gear has a color that its earlier stages' gear and the climber's scene lack.
  auto wears = [&](const char *name, int who, int stage, int r, int g, int b) {
    return Scenario{name, grown(who, kStages[stage].days, stage, {}), {wait(500), expectColorIn(0, 20, 320, 180, r, g, b)}};
  };
  std::vector<Scenario> levelUps = {
    {"reaching-a-stage-pops-a-level-up-banner-with-its-name", kipAfter(2, 0), {
      wait(500), tap("attempt"), wait(300), expectText("+2"), expectNoText("LEVEL UP!"),
      wait(900), expectText("LEVEL UP!"), expectText("SCRAMBLER"),
      wait(2500), expectNoText("LEVEL UP!"), expectNoText("SCRAMBLER"),
    }},
    // Momo's send takes 4250 ms, and its top-out is right under the banner.
    {"on-a-send-the-banner-waits-for-the-climber-to-come-home", grown(3, 2, 0, {}), {
      wait(500), tap("send"), wait(2000), expectNoText("LEVEL UP!"),
      wait(2600), expectText("LEVEL UP!"), expectText("SCRAMBLER"), wait(2500), expectNoText("LEVEL UP!"),
    }},
    {"a-log-that-reaches-no-new-stage-pops-no-banner", kipAfter(3, 1), {
      wait(500), tap("attempt"), wait(1200), expectNoText("LEVEL UP!"),
    }},
    {"undo-before-the-banner-takes-the-level-up-back", kipAfter(2, 0), {
      wait(500), tap("attempt"), wait(300), tap("undo"), wait(1200), expectNoText("LEVEL UP!"), expectNvs("stage", 0),
    }},
    {"undo-takes-the-banner-down", kipAfter(2, 0), {
      wait(500), tap("attempt"), wait(1200), expectText("LEVEL UP!"), tap("undo"), wait(300), expectNoText("LEVEL UP!"),
    }},
    {"each-stage-names-itself-on-its-banner", kipAfter(29, 2), {
      wait(500), tap("attempt"), wait(1200), expectText("LEVEL UP!"), expectText("CRUSHER"),
    }},
    {"leaving-the-climber-ends-the-level-up", kipAfter(2, 0), join({{
      wait(500), tap("attempt"), wait(1000), expectText("LEVEL UP!"),
    }, openCave, {
      tap("select.back"), wait(300), expectText("HAPPY 52"), expectNoText("LEVEL UP!"),
    }})},
    {"the-new-gear-goes-on-with-the-banner", kipAfter(6, 1), {
      wait(500), tap("attempt"), wait(1200), expectText("SENDER"), expectColorIn(0, 20, 320, 180, 56, 128, 222),
    }},
    wears("dusty-wears-red-shades-as-a-scrambler", 0, 1, 226, 56, 42),
    wears("dusty-wears-a-bucket-hat-as-a-sender", 0, 2, 220, 184, 124),
    wears("dusty-wears-a-cowboy-hat-as-a-crusher", 0, 3, 150, 90, 44),
    wears("dusty-wears-a-gold-hat-as-a-legend", 0, 4, 255, 210, 64),
    wears("kip-flies-a-gold-pennant-as-a-scrambler", 1, 1, 255, 210, 64),
    wears("kip-flies-a-star-flag-as-a-sender", 1, 2, 56, 128, 222),
    wears("kip-adds-a-red-pennant-as-a-crusher", 1, 3, 226, 56, 42),
    wears("craggy-wears-a-beanie-as-a-scrambler", 2, 1, 56, 128, 222),
    wears("craggy-adds-a-pompom-as-a-sender", 2, 2, 190, 194, 204),
    wears("craggy-adds-a-brush-as-a-crusher", 2, 3, 150, 90, 44),
    wears("craggy-wears-a-crown-as-a-legend", 2, 4, 255, 210, 64),
    wears("momo-wears-a-flower-as-a-scrambler", 3, 1, 248, 112, 152),
    wears("momo-adds-a-teal-feather-as-a-sender", 3, 2, 36, 178, 168),
    wears("momo-adds-a-red-feather-as-a-crusher", 3, 3, 226, 56, 42),
    wears("momo-wears-a-crown-as-a-legend", 3, 4, 206, 140, 28),
  };
  const Stats someStats = {3, 5, 10, 4, 20, 20261130, 25, 60};
  std::vector<Scenario> statsSheet = {
    {"stats-shows-days-together-climbs-sends-the-streak-and-the-week", grown(1, 5, 1, someStats), join({{wait(500)}, openStats, {
      expectText("DAYS TOGETHER 34"), expectText("CLIMBS 14 SENDS 4"), expectText("STREAK 3 DAYS BEST 5 DAYS"),
      expectText("THIS WEEK +25 BEST +60"),
    }})},
    {"a-log-shows-on-stats", kip, join({{wait(500), tap("send"), wait(300)}, openStats, {
      expectText("DAYS TOGETHER 1"), expectText("CLIMBS 1 SENDS 1"), expectText("STREAK 1 DAY BEST 1 DAY"),
      expectText("THIS WEEK +10 BEST +10"),
    }})},
    {"stats-turns-the-day-over-while-it-is-open", kip, join({{wait(500), tap("send"), wait(300)}, openStats, {
      expectText("DAYS TOGETHER 1"), setRtc(2026, 12, 5, 9, 0), wait(1000), expectText("PROGRESS"), expectText("DAYS TOGETHER 2"),
      expectText("STREAK 1 DAY BEST 1 DAY"),
    }})},
    {"a-clock-set-back-before-the-first-day-shows-day-1-together", kipAfter(5, 1), join({{
      wait(500), setRtc(2026, 10, 20, 9, 0), wait(1000),
    }, openStats, {
      expectText("DAYS TOGETHER 1"),
    }})},
    // An older save kept only the day, and a logged day counts as if this firmware had logged it.
    {"a-day-logged-in-a-version-1-save-counts-once-on-stats", kipWithV1, join({{wait(500)}, openStats, {
      expectText("NEXT: SCRAMBLER 1/3 DAYS"), expectText("DAYS TOGETHER 1"), expectText("CLIMBS 1 SENDS 0"),
      expectText("STREAK 1 DAY BEST 1 DAY"), expectText("THIS WEEK +9 BEST +9"),
      tap("sheet.back"), wait(300), tap("log.done"), wait(300), tap("attempt"), wait(300), expectText("HAPPY 72"),
    }, openStats, {
      expectText("NEXT: SCRAMBLER 1/3 DAYS"), expectText("CLIMBS 2 SENDS 0"), expectText("STREAK 1 DAY BEST 1 DAY"),
      expectText("THIS WEEK +11 BEST +11"),
    }})},
    {"a-day-logged-in-the-old-keys-counts-once-on-stats", kip, join({{
      wait(500), eraseStored("state"),
      storeInt("happy", 70), storeInt("ymd", 20261204), storeInt("gained", 12), storeUChar("prot", 1),
      storeInt("dA", 1), storeInt("dS", 1), storeInt("dW", 0), storeInt("dT", 0), storeInt("dE", 0), storeInt("dR", 0),
      reboot(), wait(500), expectText("HAPPY 70"),
    }, openStats, {
      expectText("NEXT: SCRAMBLER 1/3 DAYS"), expectText("DAYS TOGETHER 1"), expectText("CLIMBS 2 SENDS 1"),
      expectText("STREAK 1 DAY BEST 1 DAY"), expectText("THIS WEEK +12 BEST +12"),
      tap("sheet.back"), wait(300), tap("log.done"), wait(300), tap("attempt"), wait(300), expectText("HAPPY 72"),
    }, openStats, {
      expectText("NEXT: SCRAMBLER 1/3 DAYS"), expectText("CLIMBS 3 SENDS 1"), expectText("STREAK 1 DAY BEST 1 DAY"),
      expectText("THIS WEEK +14 BEST +14"),
    }})},
  };
  std::vector<Scenario> stageOnStats = {
    {"stats-shows-the-stage-and-the-logged-days-to-the-next", kipAfter(5, 1), join({{wait(500)}, openStats, {
      expectText("SCRAMBLER"), expectText("NEXT: SENDER 5/7 DAYS"),
    }})},
    {"a-rookie-sees-what-it-grows-into", kipAfter(0, 0), join({{wait(500)}, openStats, {
      expectText("ROOKIE"), expectText("NEXT: SCRAMBLER 0/3 DAYS"),
    }})},
    {"a-legend-has-reached-the-top-stage", kipAfter(120, 4), join({{wait(500)}, openStats, {
      expectText("LEGEND"), expectText("THE TOP STAGE 120 DAYS"),
    }})},
  };
  // Kip one logged day short of SCRAMBLER and tired, so a warm-up levels up
  // and leaves the climber idling with the tired look 1.2 s later.
  std::vector<Scenario> levelUpWithEnergy = {
    {"the-gauge-and-the-tired-look-wait-for-the-level-up-banner", grown(1, 2, 0, {}, 30), join({{wait(500)}, openLog, {
      tap("log.warmup"), wait(200), tapLabel("QUICK LOG"), wait(1500), expectText("LEVEL UP!"), expectNoText("ENERGY"), expectNoText("REST?"),
      wait(2000), expectNoText("LEVEL UP!"), expectText("ENERGY 25"),
    }})},
  };
  // The gear's colors, which the field's wall, pads, and holds lack.
  const auto &field = kFieldRect;
  std::vector<Scenario> gearInCatch = {
    {"kip-flies-its-star-flag-in-catch", grown(1, 7, 2), join({{wait(500)}, openLog, {
      tap("log.play"), wait(300), expectColorIn(field.x, field.y, field.w, field.h, 56, 128, 222),
      wait(700), tilt(-700, 0, 714), wait(700), expectColorIn(30, 62, 80, 124, 56, 128, 222),
      tilt(700, 0, 714), wait(1600), expectColorIn(230, 62, 60, 124, 56, 128, 222),
    }})},
    {"momo-wears-its-flower-in-catch-at-half-size", grown(3, 3, 1), join({{wait(500)}, openLog, {
      tap("log.play"), wait(300), expectColorIn(field.x, field.y, field.w, field.h, 248, 112, 152),
      wait(700), tilt(-700, 0, 714), wait(700), expectColorIn(30, 62, 80, 124, 248, 112, 152),
      tilt(700, 0, 714), wait(1600), expectColorIn(230, 62, 60, 124, 248, 112, 152),
    }})},
  };
  for (const std::vector<Scenario> *more : {&levelUps, &statsSheet, &stageOnStats, &levelUpWithEnergy, &gearInCatch})
  {
    cases.insert(cases.end(), more->begin(), more->end());
  }

  // The cave dresses every climber in its own gear for the shared pet's stage.
  // Each climber's SCRAMBLER gear has a color the cave and the other climbers'
  // SCRAMBLER gear lack, and every gear has a dark outline the cave lacks.
  const int scramblerInk[4][3] = {{226, 56, 42}, {255, 210, 64}, {56, 128, 222}, {248, 112, 152}};
  auto inPlace = [&](int who) {
    const int *c = scramblerInk[who];
    return expectColorIn(who * 80, 30, 80, 160, c[0], c[1], c[2]);
  };
  // The note's top, above the climber's name.
  auto inNote = [&](int who) {
    const int *c = scramblerInk[who];
    return expectColorIn(kNoteRect.x, kNoteRect.y, kNoteRect.w, 90, c[0], c[1], c[2]);
  };
  const Action noGear = expectNoColorIn(0, 0, kScreenW, kScreenH, 24, 12, 8);
  const Action someGear = expectColorIn(0, 0, kScreenW, kScreenH, 24, 12, 8);
  // The top of each cave frame's head, read off the art by eye as
  // tools/sim/anchors.h reads it, at rest and hopping. Kip stands in the
  // cave in art of its own.
  const ::Rect caveHeads[4][2] = {
    {{42, 21, 13, 6}, {38, 21, 13, 6}},
    {{42, 27, 9, 6}, {44, 28, 9, 6}},
    {{34, 25, 13, 6}, {34, 26, 13, 6}},
    {{38, 21, 13, 6}, {33, 21, 13, 6}},
  };
  auto onHeads = [&](bool hop) {
    std::vector<Action> all;
    for (int who = 0; who < 4; ++who)
    {
      ::Rect at = caveClimberRect(who, hop);
      const ::Rect &head = caveHeads[who][hop];
      all.push_back(expectColorIn(at.x + head.x, at.y + head.y, head.w, head.h, 24, 12, 8));
    }
    return all;
  };
  std::vector<Scenario> gearInCave = {
    {"the-cave-dresses-each-climber-in-its-own-gear-for-the-pets-stage", kipAfter(2, 0), join({{
      wait(500), tap("attempt"), wait(1000), expectText("SCRAMBLER"),
    }, openCave, {
      expectText("CHOOSE CLIMBER"), inPlace(0), inPlace(1), inPlace(2), inPlace(3),
      tap("select.dusty"), wait(500), inNote(0), tap("info.back"), wait(500),
      tap("select.kip"), wait(500), inNote(1), tap("info.back"), wait(500),
      tap("select.craggy"), wait(500), inNote(2), tap("info.back"), wait(500),
      tap("select.momo"), wait(500), inNote(3),
    }})},
    {"a-rookie-pets-cave-shows-no-gear-until-it-grows", kipAfter(2, 0), join({{wait(500)}, openCave, {
      expectText("CHOOSE CLIMBER"), noGear, tap("select.kip"), wait(500), noGear,
      tap("info.back"), wait(300), tap("select.back"), wait(300), tap("attempt"), wait(1000), expectText("SCRAMBLER"),
    }, openCave, {
      someGear,
    }})},
    // A pet saved with no climber boots into the first boot's cave.
    {"a-first-boots-cave-shows-no-gear-until-a-climber-is-chosen", grown(1, kStages[1].days, 1), join({{
      eraseStored("character"), reboot(), wait(500), expectText("CHOOSE CLIMBER"), expectNoText("BACK"), noGear,
      tap("select.kip"), wait(500), noGear, tap("info.confirm"), wait(500), expectText("HAPPY"),
    }, openCave, {
      someGear,
    }})},
    // The climbers change pose every 420 ms. The checks land at 1890 ms and
    // 2310 ms, each in the middle of a pose.
    {"the-gear-sits-on-the-head-in-both-cave-poses", grown(1, kStages[4].days, 4), join({{wait(500)}, openCave, {
      wait(372), shot("rest"),
    }, onHeads(false), {
      wait(420), shot("hop"),
    }, onHeads(true)})},
  };
  cases.insert(cases.end(), gearInCave.begin(), gearInCave.end());

  // Presence. The seeds boot at 3:05 PM with nothing logged that day.
  const uint8_t day = 127;
  const uint8_t dayDim = 42;
  std::vector<Scenario> sleep = {
    {"the-screen-dims-a-minute-after-the-last-touch", kip, {
      wait(500), expectBacklight(day), wait(59000), expectBacklight(day), wait(1000), expectBacklight(dayDim), expectAsleep(false),
    }},
    {"the-screen-sleeps-90-seconds-after-the-last-touch", kip, {
      wait(500), tap("attempt"), wait(89000), expectAsleep(false), expectBacklight(dayDim), wait(1000), expectAsleep(true), expectBacklight(0),
    }},
    {"a-touch-on-a-dimmed-screen-lights-it-and-presses", kip, {
      wait(61000), expectBacklight(dayDim), tap("send"), wait(300), expectBacklight(day), expectText("+10"), expectText("HAPPY 60"),
    }},
    {"the-touch-that-wakes-the-board-presses-nothing", kip, {
      wait(91000), expectAsleep(true), tap("send"), wait(300), expectAsleep(false), expectBacklight(day), expectNoText("+10"),
      expectText("HAPPY 50"), expectNvs("dS", 0), tap("send"), wait(300), expectText("+10"), expectText("HAPPY 60"), expectNvs("dS", 1),
    }},
    // The board sleeps at 90,000 ms and the tap lands 1 ms later, inside the
    // touch driver's 4 ms between chip reads.
    {"a-touch-a-moment-after-the-board-sleeps-wakes-it", kip, {
      wait(90001), expectAsleep(true), tap("send"), wait(300), expectAsleep(false), expectBacklight(day), expectNoText("+10"),
    }},
    {"a-hold-that-wakes-the-board-opens-nothing", kip, {
      wait(91000), hold("scene-right", 900), wait(300), expectAsleep(false), expectNoText("CHOOSE CLIMBER"), expectText("HAPPY 50"),
    }},
    {"a-tap-on-the-bezel-that-wakes-the-board-logs-nothing", kip, {
      wait(91000), tap("bezel.left"), wait(300), expectAsleep(false), expectNoText("+2"), expectNvs("dA", 0),
    }},
    {"a-finger-resting-on-the-glass-keeps-the-screen-lit", kip, join({{wait(500)}, openLog, {
      rest("log.gap"), wait(100000), expectBacklight(day), expectAsleep(false), lift("log.gap"),
      wait(59000), expectBacklight(day), wait(1500), expectBacklight(dayDim), expectText("BACK"),
    }})},
    {"a-board-that-slept-past-midnight-wakes-on-the-new-day", kip, {
      wait(500), setRtc(2026, 12, 4, 23, 58), wait(150000), expectAsleep(true), expectNvs("ymd", 20261204),
      tap("scene-left"), wait(100), expectText("HAPPY 40 DEC 5 12:00 AM Kip"), expectNvs("ymd", 20261205), expectNvs("happy", 40),
    }},
  };
  // Night runs from 9 PM to 7 AM. A tap on the bezel keeps the screen awake
  // while a case waits for the hour to turn. The sky is checked in the top
  // left corner of Kip's place, the darkest blue by day and by night, and
  // the sleeping climber's Zzz reads as the letter Z.
  const Seed kipAt2059 = {1, 50, true, 0, 0, {2026, 12, 4, 20, 59}};
  const Seed kipAt2300 = {1, 50, true, 0, 0, {2026, 12, 4, 23, 0}};
  const Seed kipAt0659 = {1, 50, true, 0, 0, {2026, 12, 5, 6, 59}};
  const uint8_t night = 64;
  const uint8_t nightDim = 21;
  const Action daySky = expectColorIn(0, 21, 15, 10, 30, 146, 242);
  const Action nightSky = expectColorIn(0, 21, 15, 10, 10, 12, 34);
  std::vector<Scenario> nights = {
    {"at-9-pm-the-place-goes-dark-and-the-climber-falls-asleep", kipAt2059, {
      wait(500), expectBacklight(day), daySky, expectNoText("Z"), wait(30000), tap("bezel.left"), wait(31000),
      expectBacklight(night), nightSky, expectText("Z"), shot("night"),
    }},
    {"at-7-am-the-day-comes-back", kipAt0659, {
      wait(500), expectBacklight(night), nightSky, expectText("Z"), wait(30000), tap("bezel.left"), wait(31000),
      expectBacklight(day), daySky, expectNoText("Z"),
    }},
    {"a-pet-wakes-the-sleeping-climber-for-a-moment", kipAt2300, {
      wait(500), expectText("Z"), tap("pet"), wait(150), expectNoText("Z"), wait(1500), expectText("Z"),
    }},
    {"a-send-at-night-climbs-and-then-sleeps-again", kipAt2300, {
      wait(500), tap("send"), wait(300), expectText("+10"), expectNoText("Z"), wait(10000), expectText("Z"), expectNvs("dS", 1),
    }},
    {"a-workout-wakes-the-sleeping-climber-and-a-rest-lets-it-sleep-on", kipAt2300, {
      wait(500), expectText("Z"), tap("log"), wait(300), tap("log.warmup"), wait(200), tapLabel("QUICK LOG"), wait(300), expectText("+3"), expectNoText("Z"), wait(1500),
      expectText("Z"), tap("log"), wait(300), tap("log.rest"), wait(300), expectText("REST SAVED"), expectText("Z"),
    }},
    {"the-clock-sheet-keeps-the-scene-until-the-new-time-is-saved", kip, {
      wait(500), tap("log"), wait(300), tap("log.clock"), wait(300), tap("clock.ampm+"), wait(300), expectBacklight(day), daySky,
      tap("clock.save"), wait(200), expectText("MORE"), tap("sheet.home"), wait(800), expectBacklight(night), nightSky,
    }},
  };
  std::vector<Scenario> nightDims = {
    {"a-night-screen-dims-a-minute-after-the-last-touch", kipAt2300, {
      wait(500), expectBacklight(night), wait(60000), expectBacklight(nightDim),
    }},
  };
  // The lens of the headlamp, a color no art uses.
  const Action lens = expectColorIn(0, 20, 320, 180, 255, 236, 150);
  std::vector<Scenario> headlamp = {
    {"a-send-at-night-is-climbed-in-a-headlamp", kipAt2300, {
      wait(500), tap("send"), wait(800), lens, shot("headlamp-send"), wait(500), lens,
    }},
    {"an-attempt-at-night-wears-the-headlamp-too", kipAt2300, {
      wait(500), tap("attempt"), wait(300), lens, shot("headlamp-attempt"),
    }},
  };
  std::vector<Scenario> everyLamp;
  for (int c = 0; c < 4; ++c)
  {
    everyLamp.push_back({std::string("every-climber-climbs-at-night-in-a-headlamp-") + kNames[c], {c, 50, true, 0, 0, {2026, 12, 4, 23, 0}}, {
      wait(500), shot("asleep"), tap("send"), wait(800), lens, shot("send"), wait(12000), tap("attempt"), wait(400), lens, shot("attempt"),
    }});
  }
  // The evening call. Left alone from 6:58 PM, the board dims, sleeps at
  // 6:59:30, and its timer wakes it at 7 PM. The mark in the call's bubble is
  // a red no art uses.
  const Seed kipAt1858 = {1, 50, true, 0, 0, {2026, 12, 4, 18, 58}};
  const Action bubble = expectColorIn(0, 20, 320, 180, 232, 56, 64);
  std::vector<Scenario> calls = {
    {"a-tap-answers-the-call-and-presses-what-it-lands-on", kipAt1858, {
      wait(121000), expectTone(true), tap("send"), wait(300), expectText("+10"), expectNvs("dS", 1),
    }},
    {"a-climber-with-a-log-today-does-not-call", kipAt1858, {
      wait(500), tap("attempt"), wait(130000), expectTone(false), expectBuzz(false), expectNvs("lastCall", 0),
    }},
    {"a-rest-day-counts-as-a-log-and-brings-no-call", kipAt1858, {
      wait(500), tap("log"), wait(300), tap("log.rest"), wait(130000), expectTone(false), expectNvs("lastCall", 0),
    }},
    {"the-board-calls-once-a-day-even-after-a-restart", kipAt1858, {
      wait(121000), expectTone(true), wait(30000), reboot(), wait(132500), expectTone(false), expectNvs("lastCall", 20261204),
      setRtc(2026, 12, 5, 18, 59), wait(70000), expectAsleep(false), expectTone(true), expectNvs("lastCall", 20261205),
    }},
    {"no-call-from-9-pm", {1, 50, true, 0, 0, {2026, 12, 4, 21, 30}}, {
      wait(130000), expectTone(false), expectBuzz(false), expectNvs("lastCall", 0),
    }},
    {"a-call-waits-while-a-sheet-is-in-use", {1, 50, true, 0, 0, {2026, 12, 4, 18, 59}}, {
      wait(500), tap("log"), wait(30000), tap("menu.activities"), wait(40000), expectTone(false), expectText("WARM-UP"),
      wait(25000), expectTone(true), expectNoText("WARM-UP"), expectBacklight(day), bubble,
    }},
    {"an-evening-call-waits-for-an-idle-clock-draft", kipAt1858, join({{wait(500)}, openClock, {
      tap("clock.hour+"), wait(120000), expectTone(false), expectBuzz(false), expectAsleep(true),
      tap("log"), wait(300), expectText("CLOCK"), expectText("7 58 PM"), expectNvs("lastCall", 0),
      tap("sheet.home"), wait(1500), expectTone(true), expectBuzz(true), bubble, expectNvs("lastCall", 20261204),
    }})},
    {"silent-reminders-still-buzz-after-a-restart", kipAt1858, {
      wait(500), tap("log"), wait(200), tap("menu.more"), wait(200), tapLabel("SETTINGS"), wait(200),
      tapLabel("SOUND"), wait(200), reboot(), wait(121000), expectTone(false), expectBuzz(true), bubble,
    }},
    {"switching-off-reminders-prevents-the-evening-call", kipAt1858, {
      wait(500), tap("log"), wait(200), tap("menu.more"), wait(200), tapLabel("SETTINGS"), wait(200),
      tapLabel("REMINDER"), wait(200), reboot(), wait(121000), expectTone(false), expectBuzz(false),
      expectNvs("lastCall", 0), expectAsleep(true),
    }},
    {"the-cave-holds-the-call-until-play", {1, 50, true, 0, 0, {2026, 12, 4, 18, 59}}, join({{wait(500)}, openCave, {
      expectText("CHOOSE CLIMBER"), wait(60000), expectTone(false), expectText("CHOOSE CLIMBER"),
      tap("select.back"), wait(800), expectTone(true), bubble, expectNvs("lastCall", 20261204),
    }})},
    {"a-board-turned-on-after-7-pm-calls", {1, 50, true, 0, 0, {2026, 12, 4, 20, 30}}, {
      wait(1500), expectTone(true), expectBuzz(true), bubble, expectNvs("lastCall", 20261204),
    }},
  };
  std::vector<Scenario> callsFromSleep = {
    {"at-7-pm-a-climber-with-nothing-logged-calls", kipAt1858, {
      wait(500), expectTone(false), expectBuzz(false), wait(119000), expectAsleep(true), wait(1500), expectAsleep(false),
      expectBacklight(day), expectTone(true), expectBuzz(true), bubble, expectNvs("lastCall", 20261204), shot("call"),
    }},
    {"an-unanswered-call-ends-and-the-board-sleeps-again", kipAt1858, {
      wait(121000), expectTone(true), expectBuzz(true), expectBacklight(day), wait(60000), expectBacklight(dayDim), wait(30500), expectAsleep(true),
      wait(600000), expectAsleep(true), expectTone(false), expectBuzz(false),
    }},
    // A whole-screen paint takes 31 ms at the Core2's 40 MHz SPI clock, and the
    // speaker still stays on until a last note it held up has been heard.
    {"a-paint-before-the-calls-last-note-still-lets-it-be-heard", kipAt1858, {
      wait(120200), expectTone(true), stallBeforeLastNote(31), wait(2000), expectToneCut(false),
    }},
    // Untouched from 6:58:29 PM, the board sleeps in the last instant of
    // 6:59:59 PM, and 7 PM comes as it sets its sleep timer.
    {"a-call-due-as-the-board-falls-asleep-still-comes", kipAt1858, {
      wait(29000), tap("scene-left"), rtcTurnsAtSleepIn(), wait(90500), expectAsleep(true), wait(2000), expectAsleep(false),
      expectTone(true), expectNvs("lastCall", 20261204),
    }},
    {"an-answered-call-dims-a-minute-after-the-tap", kipAt1858, {
      wait(121000), tap("scene-left"), wait(59000), expectBacklight(day), wait(1500), expectBacklight(dayDim),
    }},
    {"a-board-asleep-past-9-pm-stays-quiet", {1, 50, true, 0, 0, {2026, 12, 4, 18, 0}}, {
      wait(100000), expectAsleep(true), setRtc(2026, 12, 4, 21, 5), wait(60000), expectAsleep(true), expectTone(false),
      expectNvs("lastCall", 0),
    }},
  };
  // The sleep timer counts an RC clock that can run 3% or 5% fast or slow.
  // Left alone from 5:56 PM, the board sleeps at 5:57:30, wakes minutes
  // before 7 PM, and shorter timers bring it to the call by 7:00:02 PM. From
  // 11:58 PM its hour-long timer wakes it to roll the day, 3,690 s after boot
  // on time, 3,585 s with the timer 3% fast, and 3,801 s with it 3% slow.
  auto timerAt = [](int ppm, Scenario c) {
    c.timerPpm = ppm;
    return c;
  };
  const Seed kipAt1756 = {1, 50, true, 0, 0, {2026, 12, 4, 17, 56}};
  const Seed kipAt2358 = {1, 50, true, 0, 0, {2026, 12, 4, 23, 58}};
  auto callAt7 = [&](int ppm) {
    std::string pace = std::to_string(std::abs(ppm) / 10000) + "-percent-" + (ppm > 0 ? "fast" : "slow");
    return timerAt(ppm, {"a-sleep-timer-" + pace + "-still-wakes-the-board-for-the-7-pm-call", kipAt1756, {
      wait(3839000), expectAsleep(true), expectTone(false), wait(3000), expectAsleep(false), expectTone(true), expectBacklight(day),
      expectNvs("lastCall", 20261204),
    }});
  };
  std::vector<Scenario> driftingTimers;
  for (int ppm : {30000, -30000})
  {
    std::string pace = ppm > 0 ? "fast" : "slow";
    uint32_t wakeMs = ppm > 0 ? 3585000 : 3801000;
    driftingTimers.push_back(callAt7(ppm));
    driftingTimers.push_back(timerAt(ppm, {"a-sleep-timer-3-percent-" + pace + "-still-wakes-the-board-each-hour", kipAt2358, {
      wait(wakeMs - 10000), expectAsleep(true), expectNvs("ymd", 20261204), wait(20000), expectAsleep(true), expectNvs("ymd", 20261205),
    }}));
  }
  for (int ppm : {50000, -50000}) { driftingTimers.push_back(callAt7(ppm)); }
  std::vector<Scenario> everyCall;
  for (int c = 0; c < 4; ++c)
  {
    everyCall.push_back({std::string("every-climber-calls-at-7-pm-") + kNames[c], {c, 50, true, 0, 0, {2026, 12, 4, 18, 58}}, {
      wait(121200), bubble, shot("wave"), wait(300), bubble, shot("wave-up"), wait(3000), bubble, shot("stand"),
    }});
  }
  for (const std::vector<Scenario> *more : {&sleep, &nights, &nightDims, &headlamp, &everyLamp, &calls, &callsFromSleep, &driftingTimers, &everyCall})
  {
    cases.insert(cases.end(), more->begin(), more->end());
  }

  // Touches around sleep. A thumb holding the board rests on the bezel. Once
  // it has been down half a second it is not using the board, so the screen
  // dims under it and the call rings. The board still sleeps only once every
  // finger is up.
  std::vector<Scenario> touchesAroundSleep = {
    {"a-resting-thumb-lets-the-screen-dim-and-the-board-sleeps-once-it-lifts", kip, {
      wait(500), rest("bezel.left"), wait(60000), expectBacklight(day), wait(1000), expectBacklight(dayDim),
      wait(89000), expectAsleep(false), expectBacklight(dayDim), lift("bezel.left"), wait(300), expectAsleep(true), expectBacklight(0),
    }},
    {"a-resting-thumb-does-not-hold-the-call", {1, 50, true, 0, 0, {2026, 12, 4, 18, 59}}, {
      wait(500), rest("bezel.left"), wait(70000), expectTone(true), expectBuzz(true), bubble, expectNvs("lastCall", 20261204),
      lift("bezel.left"),
    }},
    // The tap lifts before the touch driver's first read after the wake.
    {"a-2-ms-tap-wakes-the-board-and-presses-nothing", kip, {
      wait(91000), expectAsleep(true), hold("send", 2), wait(300), expectAsleep(false), expectBacklight(day), expectNoText("+10"),
      expectNvs("dS", 0), tap("send"), wait(300), expectText("+10"), expectNvs("dS", 1),
    }},
    // The tap lands in the ms the hour-long sleep timer runs out, so the touch
    // and the timer end the same sleep.
    {"a-2-ms-tap-as-the-sleep-timer-runs-out-wakes-the-board", kip, {
      wait(91000), expectAsleep(true), waitForSleepTimer(), hold("send", 2), wait(300), expectAsleep(false), expectBacklight(day),
      expectNoText("+10"), expectNvs("dS", 0),
    }},
  };
  std::vector<Scenario> tapsBesideAThumb = inEitherSlotOrder({
    {"a-tap-beside-a-resting-thumb-presses-on-the-dimmed-screen", kip, {
      wait(500), rest("bezel.left"), wait(100000), expectAsleep(false), expectBacklight(dayDim),
      tap("send"), wait(300), expectBacklight(day), expectText("+10"), expectNvs("dS", 1), lift("bezel.left"),
    }},
    // A finger that lands before the one that woke the board is up, or has
    // rested on the bezel half a second, is part of the touch that woke it.
    {"a-tap-beside-the-thumb-that-woke-the-board-presses-once-the-thumb-rests", kip, {
      wait(91000), expectAsleep(true), rest("bezel.left"), wait(200), tap("send"), wait(300), expectAsleep(false),
      expectNoText("+10"), expectNvs("dS", 0), tap("send"), wait(300), expectText("+10"), expectNvs("dS", 1), lift("bezel.left"),
    }},
    {"a-tap-beside-the-finger-that-woke-the-board-presses-once-it-lifts", kip, {
      wait(91000), expectAsleep(true), rest("scene-left"), wait(200), tap("send"), wait(1000), expectAsleep(false),
      expectNoText("+10"), expectNvs("dS", 0), lift("scene-left"), wait(300), tap("send"), wait(300), expectText("+10"),
      expectNvs("dS", 1), expectNoText("CHOOSE CLIMBER"),
    }},
  });
  for (const std::vector<Scenario> *more : {&touchesAroundSleep, &tapsBesideAThumb})
  {
    cases.insert(cases.end(), more->begin(), more->end());
  }

  // Catch ends before the shared rest timer. Stay awake until the timer ends.
  std::vector<Scenario> roundsHoldSleep = {
    {"rest-keeps-the-screen-lit-until-a-minute-after-it-ends", kip, join({{wait(500)}, openLog, playWithDayTilts, {
      wait(110000), expectBacklight(day), expectText("TIME!"), wait(70000), expectText("REST DONE"),
      wait(60000), expectBacklight(dayDim), wait(30000), expectAsleep(true),
    }})},
  };
  // PLAY opens at 6:59:45 PM, so the round runs past 7 PM to 7:00:10.
  std::vector<Scenario> roundsHoldCalls = {
    {"the-call-waits-for-rest-and-a-minute-after-it", {1, 50, true, 0, 0, {2026, 12, 4, 18, 59}}, join({{wait(44500)}, openLog, playWithDayTilts, {
      wait(15000), expectTone(false), expectNoText("TIME!"), expectText("SCORE"),
      wait(110000), expectTone(false), expectText("TIME!"), wait(55000), expectTone(false), expectText("REST DONE"),
      wait(60000), expectTone(true), bubble, expectNoText("REST DONE"),
    }})},
  };
  // A tired climber sweats and asks for a rest only while it idles awake: not
  // asleep at night, and not while it calls, which has a bubble of its own.
  // The REST? bubble shows 3 s of every 5 s, so a check each second meets it.
  auto atTime = [](Seed s, int hour, int minute) {
    s.clock[3] = hour;
    s.clock[4] = minute;
    return s;
  };
  const Action sweat = expectColorIn(0, 20, 320, 180, 130, 200, 255);
  const Action noSweat = expectNoColorIn(0, 20, 320, 180, 130, 200, 255);
  std::vector<Action> noRestAsk;
  for (int i = 0; i < 6; ++i)
  {
    noRestAsk.push_back(wait(1000));
    noRestAsk.push_back(expectNoText("REST?"));
  }
  std::vector<Scenario> tiredAtNight = {
    {"a-tired-climber-asleep-at-night-neither-sweats-nor-asks-for-a-rest", atTime(kipWithEnergy(30), 23, 0), join({{
      wait(500), expectText("Z"), noSweat,
    }, noRestAsk, {
      noSweat, shot("tired-asleep"),
    }})},
  };
  std::vector<Scenario> tiredCalls = {
    {"a-tired-climber-calls-without-sweating-or-asking-for-a-rest", atTime(kipWithEnergy(30), 20, 30), join({{
      wait(1500), expectTone(true), bubble, noSweat,
    }, noRestAsk, {
      noSweat, wait(28000), expectText("REST?"), sweat,
    }})},
  };
  // Kip's send takes 8 s, and its banner shows from then for 2.2 s.
  std::vector<Scenario> levelUpAtNight = {
    {"a-climber-stays-awake-for-a-level-up-at-night-and-then-sleeps", atTime(grown(1, kStages[1].days - 1, 0), 23, 0), {
      wait(500), expectText("Z"), tap("send"), wait(8600), expectText("LEVEL UP!"), expectNoText("Z"), shot("level-up-at-night"),
      wait(2500), expectNoText("LEVEL UP!"), expectText("Z"),
    }},
  };
  for (const std::vector<Scenario> *more : {&roundsHoldSleep, &roundsHoldCalls, &tiredAtNight, &tiredCalls, &levelUpAtNight})
  {
    cases.insert(cases.end(), more->begin(), more->end());
  }
  const std::vector<Action> openGrades = {wait(200), tap("attempt.only"), wait(250)};
  const Action v2NotGold = expectNoColorIn(251, 106, 30, 21, 255, 214, 120);
  cases.push_back({"attempt-opens-the-grade-sheet", kip, join({openGrades, {
    expectText("ATTEMPT"), expectText("BOULDER"), expectText("ROPE"), expectText("UNGRADED"), expectText("VB"), expectText("V6"),
    expectNoText("V17"), expectNoText("+2"), expectText("CANCEL"), expectNvs("happy", 50), expectNvs("dA", 0),
    expectText("SEND"), v2NotGold,
  }})});
  cases.push_back({"skip-logs-the-attempt-without-a-grade", kip, join({openGrades, {
    tapLabel("UNGRADED"), wait(300), expectText("+2"), expectText("HAPPY 52"), expectNvs("dA", 1), expectNoText("VB"),
  }})});
  cases.push_back({"picking-a-grade-logs-the-attempt", kip, join({openGrades, {
    tapLabel("V4"), wait(300), expectText("+2"), expectText("HAPPY 52"), expectNvs("dA", 1),
  }})});
  cases.push_back({"last-grade-is-a-separate-action", kip, join({openGrades, {
    tap("grade.next"), wait(200), tapLabel("V8"), wait(400), tap("attempt.only"), wait(300),
    expectText("V7"), expectText("V8"), expectText("V14"), expectNoText("VB"), expectNoText("V17"),
    expectText("USE LAST"), expectNoColorIn(36, 106, 28, 22, 255, 214, 120),
  }})});
  cases.push_back({"rope-grades-run-through-5-15d", kip, join({openGrades, {
    tapLabel("ROPE"), wait(250), expectText("5.0"), expectText("5.5"), expectNoText("5.15d"),
    tap("grade.next"), wait(200), tapLabel("5.9"), wait(300), expectText("+2"), expectNvs("dA", 1),
  }})});
  cases.push_back({"a-send-grade-adds-10", kip, {
    wait(200), tap("send.only"), wait(250), tapLabel("V0"), wait(300),
    expectText("+10"), expectText("HAPPY 60"), expectNvs("dS", 1), expectNvs("happy", 60),
  }});
  cases.push_back({"undo-removes-the-grade", kip, join({openGrades, {
    tapLabel("V4"), wait(300), expectText("+2"), tap("undo"), wait(300), expectText("UNDONE"), expectText("HAPPY 50"),
    tap("log"), wait(250), tap("log.history"), wait(300),
    expectText("HISTORY"), expectNoText("NOW"), expectNoText("V4"),
  }})});
  cases.push_back({"history-shows-the-graded-send", kip, {
    wait(200), tap("send.only"), wait(250), tap("grade.next"), wait(200), tapLabel("V8"), wait(400),
    tap("log"), wait(250), tap("log.history"), wait(300),
    expectText("NOW"), expectText("V8"), expectText("1 SENT"), tapLabel("NOW"), wait(300),
    expectText("SEND V8 x1"),
  }});
  cases.push_back({"a-version-2-save-keeps-progress-and-starts-history-empty", dustyWithV2, {
    wait(400), expectText("HAPPY 64"), tap("log"), wait(250),
    tap("log.history"), wait(300),
    expectText("HISTORY"), expectNoText("NOW"), expectNvs("happy",64),
  }});
  cases.push_back({"a-power-cut-keeps-the-grade-with-the-pet", kip, {
    wait(200), tap("send.only"), wait(250), cutPowerBeforeNextWrite(), tapLabel("V2"), wait(300), reboot(), wait(400),
    expectNvs("happy", 50), expectNvs("dS", 0), expectText("HAPPY 50"),
  }});
  cases.push_back({"dragging-the-grade-sheet-does-not-select", kip, join({openGrades, {
    slide("log.pan-from", "log.pan-to"), wait(200),
    expectText("ATTEMPT"), expectText("UNGRADED"), expectText("BOULDER"), expectNoText("+2"), expectNvs("dA", 0), expectNvs("happy", 50),
  }})});
  cases.push_back({"horizontal-jitter-keeps-the-grade", kip, join({openGrades, {
    slide("grade.vb","grade.drift"), wait(300), expectText("VB ATTEMPT SAVED"), expectNvs("dA",1),
  }})});
  cases.push_back({"no-entry-through-a-header-after-drag", kip, join({openGrades, {
    slide("log.pan-from","log.pan-to"), wait(200), tapLabel("ATTEMPT"), wait(250),
    expectText("CANCEL"), expectNvs("dA",0), tap("sheet.back"), wait(200), expectNvs("happy",50),
  }})});
  cases.push_back({"the-boulder-list-ends-at-v17", kip, join({openGrades, {
    slide("log.pan-from", "log.pan-to"), slide("log.pan-from", "log.pan-to"), slide("log.pan-from", "log.pan-to"), wait(200),
    expectText("V17"), expectText("V15"), expectText("UNGRADED"), expectNoText("VB"),
    tapLabel("V17"), wait(300), tap("attempt.only"), wait(300),
    expectText("V17"), expectNoText("VB"),
  }})});
  cases.push_back({"the-rope-list-ends-at-5-15d", kip, join({openGrades, {
    tapLabel("ROPE"), wait(200),
    slide("log.pan-from", "log.pan-to"), slide("log.pan-from", "log.pan-to"), slide("log.pan-from", "log.pan-to"),
    slide("log.pan-from", "log.pan-to"), slide("log.pan-from", "log.pan-to"), slide("log.pan-from", "log.pan-to"),
    slide("log.pan-from", "log.pan-to"), wait(200),
    expectText("5.15d"), expectText("UNGRADED"), expectText("ROPE"), expectNoText("5.0"),
    tapLabel("5.15d"), wait(300), tap("send.only"), wait(300),
    expectText("SEND"), expectText("5.15d"), expectNoText("5.0"),
  }})});
  cases.push_back({"rope-stays-selected-the-next-time", kip, join({openGrades, {
    tapLabel("ROPE"), wait(200), tap("grade.next"), wait(200), tapLabel("5.9"), wait(300), tap("attempt.only"), wait(300),
    expectText("5.8"), expectText("5.9"), expectNoText("VB"), expectNoText("5.0"),
  }})});
  cases.push_back({"skip-does-not-become-the-last-grade", kip, join({openGrades, {
    tapLabel("UNGRADED"), wait(300), tap("attempt.only"), wait(300),
    expectText("VB"), expectText("V6"), expectNoText("V17"), v2NotGold,
  }})});
  cases.push_back({"a-warm-up-opens-an-activity-session", kip, {
    wait(200), tap("log"), wait(200), tap("log.warmup"), wait(200), tapLabel("QUICK LOG"), wait(300),
    tap("log"), wait(200), tap("log.history"), wait(300),
    expectText("HISTORY"), expectText("NOW"), tapLabel("NOW"), wait(200), expectText("WARM-UP"),
  }});
  cases.push_back({"a-session-that-crosses-midnight-stays-one-session", kip, {
    wait(200), tap("send.only"), wait(250), tapLabel("V4"), wait(400),
    setRtc(2026, 12, 5, 9, 0), wait(800),
    tap("attempt"), wait(200), expectText("NEXT VISIT?"), tapLabel("CONTINUE"), wait(250),
    tap("log"), wait(200), tap("log.end"), wait(200), tap("summary.close"), wait(300),
    tap("log"), wait(200), tap("log.history"), wait(300),
    expectText("DEC 4+"), expectText("1 SENT"), expectNoText("NOW"),
    tapLabel("DEC 4+"), wait(300), expectText("DEC 4"), expectText("TO DEC 5"), expectText("V4"),
  }});
  std::vector<Action> fiveSessions;
  for (int day = 4; day <= 8; ++day)
  {
    fiveSessions.push_back(setRtc(2026, 12, day, 10, 0));
    fiveSessions.push_back(wait(500));
    fiveSessions.push_back(tap("attempt.only"));
    fiveSessions.push_back(wait(200));
    fiveSessions.push_back(tapLabel("UNGRADED"));
    fiveSessions.push_back(wait(250));
    fiveSessions.push_back(tap("log"));
    fiveSessions.push_back(wait(200));
    fiveSessions.push_back(tap("log.end"));
    fiveSessions.push_back(wait(200));
    fiveSessions.push_back(tap("summary.close"));
    fiveSessions.push_back(wait(250));
  }
  cases.push_back({"history-pages-through-all-sessions", kip, join({fiveSessions, {
    tap("log"), wait(200), tap("log.history"), wait(300),
    expectText("HISTORY"), expectText("1-3 OF 5"), expectText("DEC 8"), expectNoText("DEC 4"),
    tapLabel("NEXT"), wait(200), expectText("4-5 OF 5"), expectText("DEC 4"),
  }})});
  cases.push_back({"a-session-in-both-grades-shortens-the-counts", kip, {
    wait(200), tap("send.only"), wait(250), tapLabel("V4"), wait(300),
    tap("attempt.only"), wait(250), tapLabel("V2"), wait(300),
    tap("send.only"), wait(250), tapLabel("ROPE"), wait(200), tap("grade.next"), wait(200), tapLabel("5.6"), wait(300),
    tap("log"), wait(200), tap("log.history"), wait(300),
    expectText("NOW"), expectText("1 TRY"), expectText("2 SENT"), expectText("V4 5.6"),
  }});
  cases.push_back({"a-reboot-keeps-the-grade-with-the-pet", kip, {
    wait(200), tap("send.only"), wait(250), tapLabel("V6"), wait(400), reboot(), wait(400),
    tap("log"), wait(200), tap("log.history"), wait(300),
    expectText("NOW"), expectText("V6"), expectText("1 SENT"), expectNvs("happy", 60),
  }});
  cases.push_back({"switch-send-to-attempt-and-retry", kip, {
    wait(300),tap("send.only"),wait(200),tapLabel("ATTEMPT"),wait(200),tapLabel("V4"),wait(300),
    expectText("V4 ATTEMPT SAVED"),expectNvs("dA",1),expectNvs("dS",0),wait(3200),tap("retry"),wait(250),
    expectNvs("dA",2),expectNvs("energy",80),tap("undo"),wait(300),expectNvs("dA",1),
  }});
  cases.push_back({"edit-and-delete-after-reboot-replays-rewards", kip, join({openGrades, {
    tapLabel("V4"),wait(300),tap("log"),wait(200),tap("log.rest"),wait(300),reboot(),wait(400),
    tap("shortcut.session"),wait(200),tapLabel("VIEW"),wait(200),tapLabel("V4"),wait(200),tapLabel("CLIMB"),wait(200),
    tapLabel("SEND"),wait(200),tapLabel("V5"),wait(300),expectNvs("dA",0),expectNvs("dS",1),expectNvs("energy",100),expectNvs("happy",60),
    tapLabel("REST"),wait(200),tapLabel("DELETE"),wait(200),tapLabel("DELETE"),wait(300),expectNvs("happy",60),expectNvs("energy",80),
    reboot(),wait(400),tap("log"),wait(200),tap("log.history"),wait(200),tapLabel("NOW"),wait(200),expectText("SEND V5 x1"),
  }})});
  cases.push_back({"settings-survive-reboot", kip, {
    wait(400),tap("log"),wait(200),tap("menu.more"),wait(200),tapLabel("SETTINGS"),wait(200),tapLabel("REPEAT"),wait(200),
    reboot(),wait(300),tap("attempt.only"),wait(200),tapLabel("V3"),wait(3700),expectNoText("RETRY"),
  }});
  // A v3 save that has used all 640 history bytes. The next log must
  // evict the oldest sessions without losing the new send or its open row.
  Pet prior = kNewPet;
  prior.progress.ymd = 20261204;
  prior.session.attempts = 17;
  auto full = v2Save(prior, {});
  full[0] = 3;
  full.resize(kV3Bytes);
  uint8_t *h = full.data() + sizeof(SavedV3);
  h[0] = 1;
  h[2] = 1;
  h[3] = 255;
  h[4] = 30;
  h[5] = 29;
  int offset = 6;
  for (int i = 0; i < 30; ++i) {
    int day = daysSince2020(20261204) - 29 + i;
    int n = i == 29 ? 17 : 13;
    h[offset++] = day & 255;
    h[offset++] = day >> 8;
    h[offset++] = 0;
    h[offset++] = n;
    h[offset++] = 0;
    h[offset++] = n;
    h[offset++] = 255;
    h[offset++] = 255;
    for (int j = 0; j < n; ++j) h[offset++] = 1;  // V0 attempt
  }
  const Seed v3Full = {1, 50, true, 0, 0, {2026, 12, 4, 15, 5}, full};
  cases.push_back({"full-v3-history-evicts-oldest-and-preserves-the-open-session", v3Full, {
    wait(400), tap("send.only"), wait(200), tap("grade.next"), wait(200), tapLabel("V7"), wait(300),
    reboot(), wait(400), expectNvs("version", 4), expectNvs("sS", 1), expectNvs("sA", 17),
    tap("log"), wait(200), tap("log.history"), wait(200), expectText("1-3 OF 27"), tapLabel("NOW"), wait(200),
    expectText("SEND V7 x1"), expectText("ATTEMPT V0 x17"), tapLabel("EDIT LOG"), wait(200),
    tapLabel("V0"), wait(200), expectText("READ ONLY"), expectNoText("DELETE"),
    tap("sheet.back"), wait(200), tap("sheet.back"), wait(200), expectText("SEND V7 x1"),
  }});
  cases.push_back({"deleting-yesterdays-log-preserves-todays-entry", kip, {
    wait(300), tap("send.only"), wait(200), tapLabel("V3"), wait(300), setRtc(2026,12,5,10,0), wait(700),
    tap("attempt.only"), wait(200), tapLabel("V4"), wait(180), tapLabel("CONTINUE"), wait(300), tap("log"), wait(200), tap("log.end"), wait(200),
    tapLabel("VIEW"), wait(200), tapLabel("V3"), wait(200), tapLabel("DELETE"), wait(200), tapLabel("DELETE"), wait(300),
    expectNvs("sA", 1), expectNvs("sS", 0), expectNvs("dA", 1), expectNvs("happy", 42),
    reboot(), wait(400), tap("log"), wait(200), tap("log.history"), wait(200), tapLabel("NOW"), wait(200),
    expectText("DEC 5"), expectText("ATTEMPT V4 x1"), expectNoText("V3"),
  }});
  cases.push_back({"session-and-undo-remain-distinct-after-logging", kip, {
    wait(300), tap("send"), wait(300), expectText("SESSION"), expectText("UNDO"), shot("receipt"),
    tap("shortcut.session"), wait(250), expectText("VIEW / EDIT"), expectNvs("sS",1),
    tap("sheet.home"), wait(300), tap("undo"), wait(300), expectNvs("sS",0),
  }});
  cases.push_back({"write-failure-waits-for-retry-without-duplicating-a-log", kip, join({openGrades, {
    failWrite(), tapLabel("V3"), wait(300), expectText("NOT SAVED"), expectNoText("ATTEMPT SAVED"),
    expectNvs("dA",0), shot("error"), failWrite(), tapLabel("RETRY SAVE"), wait(200), expectText("NOT SAVED"),
    tapLabel("RETRY SAVE"), wait(300), expectNvs("dA",1), reboot(), wait(300), expectNvs("dA",1), expectNvs("happy",52),
  }})});
  cases.push_back({"reopen-latest-activity-session-after-reboot", kip, {
    wait(300), tap("log"), wait(200), tap("log.rest"), wait(250), tap("shortcut.session"), wait(200),
    tap("end.session"), wait(200), expectText("1 ENTRY"), expectText("NEXT LOG LOCKS THIS SESSION"), shot("end"),
    failWrite(), tap("confirm.right"), wait(250), expectText("NOT SAVED"), tapLabel("RETRY SAVE"), wait(250),
    reboot(), wait(400), tap("log"), wait(200), tap("log.history"), wait(200), tapLabel("DEC 4"), wait(200),
    expectText("REOPEN"), tapLabel("REOPEN"), wait(200), expectNvs("sR",1), expectNvs("totalLogs",1),
    expectNvs("happy",50), tapLabel("VIEW"), wait(200), tapLabel("REST"), wait(200), tapLabel("DELETE"), wait(200),
    tapLabel("DELETE"), wait(250), expectNvs("totalLogs",0), tapLabel("UNDO"), wait(200), expectNvs("sR",1),
    expectNvs("happy",50), expectText("ENTRIES"),
  }});
  cases.push_back({"open-clock-date-change-can-be-cancelled", kip, join({{
    wait(400), tap("attempt"), wait(300)}, openClock, {
    tap("clock.day+"), wait(200), tap("clock.save"), wait(200), expectText("MOVE DATES?"), shot("confirm"),
    tap("sheet.back"), wait(200), expectText("CLOCK"), tap("sheet.home"), wait(300), expectNvs("ymd",20261204),
    expectText("DEC 4"), expectNvs("dA",1),
  }})});
  cases.push_back({"mixed-ungraded-entries-can-be-told-apart-and-restored", kip, {
    wait(300), tap("attempt"), wait(250), tap("attempt.only"), wait(200), tapLabel("ROPE"), wait(200),
    tapLabel("UNGRADED"), wait(250), tap("log"), wait(200), tap("log.history"), wait(200), tapLabel("NOW"), wait(200),
    expectText("BLDR UNGRADED"), expectText("ROPE UNGRADED"), tapLabel("EDIT LOG"), wait(200),
    expectText("#1 BOULDER"), expectText("#2 ROPE"), shot("entries"), tapLabel("BOULDER"), wait(200),
    tapLabel("DELETE"), wait(200), expectText("#1 BOULDER"), shot("confirm"), tapLabel("DELETE"), wait(200),
    expectNvs("sA",1), tapLabel("UNDO"), wait(200), expectNvs("sA",2), expectText("#2 ROPE"),
  }});
  cases.push_back({"edit-result-keeps-current-grade-and-undo-reverses-edit", kip, join({openGrades, {
    tapLabel("V2"), wait(300), tap("shortcut.session"), wait(200), tapLabel("VIEW"), wait(200),
    tapLabel("V2"), wait(200), tapLabel("EDIT CLIMB"), wait(200), tapLabel("SEND"), wait(200),
    expectText("KEEP"), shot("keep"), tapLabel("KEEP"), wait(200), expectText("V2"), expectNvs("sS",1),
    tapLabel("UNDO"), wait(300), expectNvs("sS",0), expectNvs("sA",1), expectNvs("happy",52),
  }})});
  std::vector<Action> varied;
  for (auto grade : {"VB","V0","V1","V2","V3","V4","V5"}) {
    varied.push_back(tap("attempt.only"));
    varied.push_back(wait(200));
    varied.push_back(tapLabel(grade));
    varied.push_back(wait(250));
  }
  cases.push_back({"edit-any-detail-page-return-and-jump-to-oldest", kip, join({{wait(300)}, varied, {
    tap("log"), wait(200), tap("log.history"), wait(200), tapLabel("LIMITS"), wait(200),
    expectText("UP TO 30 SESSIONS"), expectText("LOG 256 STARTS A NEW SESSION"), shot("limits"),
    tap("sheet.back"), wait(200), tapLabel("NOW"), wait(200), expectText("EDIT LOG"), expectText("PAGE 1/3"),
    tapLabel("NEXT"), wait(200), expectText("EDIT LOG"), tapLabel("EDIT LOG"), wait(200),
    tapLabel("LAST"), wait(200), expectText("#1 BOULDER"), tapLabel("FIRST"), wait(200), expectText("#7 BOULDER"),
    tap("sheet.back"), wait(200), expectText("PAGE 2/3"),
  }})});
  cases.push_back({"starting-another-session-locks-the-previous-one",kip,{
    wait(300), tap("attempt"), wait(300), tap("shortcut.session"), wait(200), tap("summary.close"), wait(250),
    tap("send"), wait(300), tap("log"), wait(200), tap("log.history"), wait(200),
    tapLabel("DEC 4"), wait(200), expectText("ATTEMPT BLDR UNGRADED"), expectNoText("REOPEN"),
  }});
  // 255 entries fit in a single session. Check automatic close, its receipt,
  // and restoration of both the history and open counters on Undo.
  std::vector<Action> longSession = {wait(300)};
  for (int i=0; i<255; ++i) {
    longSession.push_back(tap("attempt"));
    longSession.push_back(wait(110));
  }
  cases.push_back({"session-limit-is-visible-and-reversible",kip,join({longSession,{
    expectNvs("sA",255), tap("send"), wait(250), expectText("255 FULL / NEW SESSION"), expectNvs("sS",1),
    expectNvs("sA",0), tap("undo"), wait(200), expectNvs("sA",255), expectNvs("sS",0),
    reboot(), wait(300), expectNvs("sA",255), expectNvs("totalLogs",255),
  }})});
  cases.push_back({"visit-cancel-and-new-session-keep-the-proposed-climb",kip,{
    wait(300), tap("attempt"), wait(200), setRtc(2026,12,7,10,0), wait(600),
    tap("send.only"), wait(300), tapLabel("V3"), wait(200), expectText("NEXT VISIT?"),
    expectText("SEND V3"), expectNvs("totalLogs",1), shot("visit"), tap("sheet.back"),wait(200),
    expectText("TAP TO LOG"),tapLabel("V3"),wait(200),tapLabel("NEW SESSION"),wait(300),
    expectNvs("sA",0), expectNvs("sS",1), expectNvs("totalLogs",2), expectText("V3 SEND SAVED"),
    tap("undo"),wait(200),expectNvs("sA",1),expectNvs("sS",0),expectNvs("totalLogs",1),
  }});
  cases.push_back({"reopen-back-has-an-exit-and-no-extra-days",kip,{
    wait(300),tap("attempt"),wait(250),tap("shortcut.session"),wait(200),tap("summary.close"),wait(300),
    setRtc(2026,12,7,10,0),wait(700),tap("log"),wait(200),tap("log.history"),wait(200),
    tapLabel("DEC 4"),wait(200),tapLabel("REOPEN"),wait(200),tapLabel("HISTORY"),wait(200),
    tap("sheet.back"),wait(200),expectText("MENU"),tap("sheet.back"),wait(200),expectText("ATTEMPT MENU SEND"),
    tap("shortcut.session"),wait(200),tapLabel("VIEW"),wait(200),tap("entry.first"),wait(200),
    tapLabel("EDIT CLIMB"),wait(200),tapLabel("V2"),wait(250),tap("sheet.back"),wait(200),
    tap("summary.close"),wait(250),tap("log"),wait(200),tap("log.history"),wait(200),
    expectNoText("DEC 4+"),tapLabel("DEC 4"),wait(250),expectText("ATTEMPT V2"),expectNoText("TO DEC 7"),
  }});
  cases.push_back({"date-confirmation-resists-double-tap-and-preserves-entry-dates",kip,join({{
    wait(300),tap("attempt"),wait(300)},openClock,{
    tap("clock.day+"),wait(200),tap("clock.save"),tap("clock.save"),wait(200),
    expectText("MOVE DATES?"),expectNvs("ymd",20261204),expectText("2026-12-04"),shot("choice"),
    tapLabel("KEEP DATES"),wait(300),expectNvs("ymd",20261205),expectNvs("version",5),
    reboot(),wait(300),tap("shortcut.session"),wait(200),expectText("DEC 4"),tapLabel("VIEW"),wait(200),
    tap("entry.first"),wait(200),expectText("DEC 4"),tapLabel("EDIT CLIMB"),wait(200),tapLabel("V1"),wait(300),
    expectNvs("energy",90),expectNvs("dA",1),expectText("DEC 4"),expectText("V1"),
  }})});
  cases.push_back({"failed-setting-can-be-reverted",kip,{
    wait(300),tap("log"),wait(200),tap("menu.more"),wait(200),tapLabel("SETTINGS"),wait(200),
    failWrite(),tapLabel("SOUND"),wait(200),expectText("NOT SAVED"),expectText("SOUND"),shot("failed"),
    tapLabel("REVERT"),wait(200),expectText("SETTINGS"),expectNoText("OFF"),
  }});
  cases.push_back({"failed-log-can-be-reviewed-without-writing",kip,join({openGrades,{
    failWrite(),tapLabel("V3"),wait(200),expectText("NOT SAVED"),expectText("ATTEMPT"),
    tapLabel("VIEW LOG"),wait(200),tapLabel("NOW"),wait(200),expectText("READ ONLY"),
    expectText("ATTEMPT V3"),expectNoText("EDIT LOG"),shot("review"),tap("sheet.back"),wait(200),
    tap("sheet.back"),wait(200),expectText("RETRY SAVE"),expectNvs("dA",0),
    tapLabel("RETRY SAVE"),wait(300),expectNvs("dA",1),expectNvs("totalLogs",1),
  }})});
  cases.push_back({"activity-type-changes-in-place-and-can-be-undone",kip,{
    wait(300),tap("log"),wait(200),tap("log.training"),wait(200),tapLabel("QUICK LOG"),wait(200),tap("attempt"),wait(300),
    tap("shortcut.session"),wait(200),tapLabel("VIEW"),wait(200),tapLabel("TRAINING"),wait(200),
    tapLabel("CHANGE TYPE"),wait(200),expectText("CURRENT"),shot("change"),tapLabel("ENDURANCE"),wait(200),
    expectText("ENDURANCE"),expectText("#2 BOULDER"),expectNvs("sT",0),expectNvs("sE",1),
    expectNvs("energy",60),expectNvs("totalLogs",2),tapLabel("UNDO"),wait(200),
    expectNvs("energy",65),expectNvs("sT",1),expectNvs("sE",0),
  }});
  cases.push_back({"filter-by-grade-jumps-to-the-original-entry",kip,join({{wait(300)},varied,{
    tap("shortcut.session"),wait(200),tapLabel("VIEW"),wait(200),expectText("#7-#5"),
    tapLabel("FILTER"),wait(200),expectText("TAP TO FIND"),shot("filter"),tapLabel("V4"),wait(200),
    expectText("#6 BOULDER"),expectNoText("#7 BOULDER"),expectText("SHOW ALL"),shot("match"),
    tapLabel("SHOW ALL"),wait(200),expectText("#7 BOULDER"),tap("sheet.back"),wait(200),
    tap("sheet.back"),wait(200),expectText("ENTRIES"),tap("sheet.back"),wait(200),expectText("IN PROGRESS"),
  }})});
  cases.push_back({"send-double-tap-never-commits-and-retry-stays-visible",kip,{
    wait(300),tap("send.only"),tap("send.only"),wait(200),expectText("NONE"),expectText("TAP TO LOG"),
    tapLabel("V4"),wait(250),expectText("V4 SEND SAVED"),expectText("RETRY V4"),shot("receipt"),
    tap("retry"),wait(200),expectNvs("sA",1),expectText("RETRY V4"),tap("send.only"),tap("send.only"),
    wait(300),expectText("USE LAST"),expectText("TAP TO LOG"),expectNvs("sS",1),tapLabel("USE LAST"),
    wait(250),expectNvs("sS",2),tap("shortcut.session"),wait(200),tap("summary.close"),wait(200),
    expectText("RETRY V4"),expectText("PREV SESSION"),
  }});
  cases.push_back({"rest-prompt-offers-timer-and-log-before-logging",kipWithEnergy(30),{
    wait(450),tapLabel("REST?"),wait(200),expectText("NEED A REST?"),expectNvs("sR",0),shot("rest"),
    tap("sheet.back"),wait(200),expectText("REST?"),tapLabel("REST?"),wait(200),tapLabel("REST"),
    wait(300),expectNvs("sR",1),expectNvs("energy",90),
  }});
  cases.push_back({"pending-grade-defers-an-evening-reminder",kipAt1858,{
    wait(500),tap("send.only"),wait(200),tapLabel("ROPE"),wait(72000),wait(49000),
    expectTone(false),expectAsleep(true),tap("log"),wait(300),expectText("5.0"),expectText("TAP TO LOG"),
    tap("sheet.back"),wait(1500),expectTone(true),expectNvs("lastCall",20261204),
  }});
  const std::vector<Action> training = {
    wait(300),tap("log"),wait(200),tap("log.training"),wait(200),expectText("QUICK LOG"),expectNvs("dT",0)
  };
  cases.push_back({"training-repeaters-pause-wrap-and-log-once",kipBeforeWrap,join({training,{
    shot("protocols"),tapLabel("REPEATERS"),wait(200),expectText("1:00"),shot("setup"),
    tapLabel("-"),wait(200),expectText("0:50"),tapLabel("+"),wait(200),expectText("1:00"),
    tapLabel("START"),wait(300),expectText("GET READY"),wait(5000),expectText("0:07"),shot("hang"),
    wait(7000),expectText("REST"),expectText("0:03"),shot("off"),tapLabel("PAUSE"),wait(4500),
    expectText("PAUSED"),expectText("0:03"),tapLabel("RESUME"),wait(3000),expectText("REP 2/6"),
    wait(50000),expectText("WORKOUT DONE"),expectNvs("dT",0),expectTone(true),shot("done"),
    tapLabel("LOG WORKOUT"),wait(300),expectNvs("dT",1),expectNvs("energy",75),expectNvs("totalLogs",1),
  }})});
  const std::vector<Action> fourClimbs = {
    tapLabel("ATTEMPT"),wait(200),tapLabel("SEND"),wait(200),tapLabel("SEND"),wait(200),tapLabel("SEND"),wait(200)
  };
  cases.push_back({"training-4x4-counts-16-and-only-three-rests",kip,join({training,{
    tapLabel("4X4"),wait(200),expectText("4:00"),tapLabel("-"),wait(200),expectText("3:30"),
    tapLabel("START"),tap("send.only"),wait(400),expectText("SET 1/4"),expectNvs("sS",0),shot("first"),
  },fourClimbs,{
    expectText("3:30"),expectNvs("sS",3),expectNvs("sA",1),shot("rest"),
    tapLabel("UNDO"),wait(300),expectText("CLIMB 4/4"),expectNvs("sS",2),
    tapLabel("SEND"),wait(210500),expectAsleep(false),expectText("SET 2/4"),shot("second"),
  },fourClimbs,{tapLabel("SKIP REST"),wait(300),expectText("SET 3/4")},
  fourClimbs,{tapLabel("SKIP REST"),wait(300),expectText("SET 4/4")},
  fourClimbs,{
    expectText("COMPLETE"),expectNoText("SKIP REST"),expectText("12 SENT"),shot("complete"),
    expectNvs("sS",12),expectNvs("sA",4),expectNvs("sR",0),expectNvs("totalLogs",16),
    tapLabel("HOME"),wait(300),tap("shortcut.session"),wait(300),expectText("ATTEMPTS SENDS"),
    expectNvs("sA",4),expectNvs("sS",12),expectNvs("sT",0),
  }})});
  cases.push_back({"training-4x4-retry-save-and-end-early",kip,join({training,{
    tapLabel("4X4"),wait(200),tapLabel("START"),wait(400),failWrite(),tapLabel("SEND"),wait(300),
    expectText("NOT SAVED"),tapLabel("RETRY SAVE"),wait(300),expectText("CLIMB 2/4"),
    tapLabel("PAUSE"),wait(200),tapLabel("STOP"),wait(300),expectText("QUICK LOG"),
    expectNvs("sS",1),expectNvs("sT",0),expectNvs("totalLogs",1),
  }})});
  cases.push_back({"training-hangs-finish-on-sixth-release",kip,join({training,{
    tapLabel("10S HANGS"),wait(200),expectText("11:00"),tapLabel("START"),wait(15500),
    expectText("REST"),expectText("2:00"),wait(120000),expectText("REP 2/6"),expectAsleep(false),
    wait(520000),expectText("REP 6/6"),wait(10000),expectText("WORKOUT DONE"),expectNvs("dT",0),
  }})});
  cases.push_back({"training-arc-easy-climbing-timer",kip,join({training,{
    tapLabel("ARC"),wait(200),expectText("20:00"),tapLabel("-"),wait(200),expectText("15:00"),
    tapLabel("START"),wait(5500),expectText("CLIMB EASY"),shot("arc"),wait(900000),
    expectText("WORKOUT DONE"),expectAsleep(false),tapLabel("HOME"),wait(300),expectNvs("dT",0),
  }})});
  cases.push_back({"training-silent-timer-defers-the-reminder",kipAt1858,join({{
    wait(500),tap("log"),wait(200),tap("menu.more"),wait(200),tapLabel("SETTINGS"),wait(200),
    tapLabel("SOUND"),wait(200),tapLabel("HOME"),wait(200),
  },training,{
    tapLabel("ARC"),wait(200),tapLabel("START"),wait(121000),expectTone(false),expectBuzz(true),
    expectAsleep(false),expectText("SILENT"),expectText("CLIMB EASY"),tapLabel("PAUSE"),wait(200),
    tapLabel("STOP"),wait(200),expectText("QUICK LOG"),expectNvs("totalLogs",0),
  }})});
  cases.push_back({"training-4x4-visit-cancel-and-continue",kip,join({{
    wait(500),tap("attempt"),wait(300),setRtc(2026,12,5,10,0),wait(800),
  },training,{
    tapLabel("4X4"),wait(200),tapLabel("START"),wait(400),tapLabel("SEND"),wait(200),
    expectText("NEXT VISIT?"),tap("sheet.back"),wait(200),expectText("CLIMB 1/4"),expectNvs("sS",0),
    tapLabel("SEND"),wait(200),tapLabel("CONTINUE"),wait(200),expectText("CLIMB 2/4"),
    expectNvs("sS",1),expectNvs("sA",1),expectNvs("totalLogs",2),
  }})});
  const std::vector<Action> shortRepeater = {
    tapLabel("REPEATERS"),wait(200),tapLabel("-"),wait(150),tapLabel("-"),wait(150),tapLabel("-"),wait(150),tapLabel("-"),wait(150),tapLabel("-"),wait(150),
    wait(200),expectText("0:10")
  };
  cases.push_back({"training-sets-recovery-history-and-reuse",kip,join({training,shortRepeater,{
    tapLabel("SETS"),wait(200),tap("training.set.more"),wait(200),expectText("2 HANGS"),shot("sets"),
    tapLabel("START"),wait(15500),expectText("RECOVER"),expectText("2:30"),shot("recovery"),
    wait(150000),expectText("SET 2/2"),expectText("HANG"),wait(10000),expectText("WORKOUT DONE"),
    expectText("2 HANGS"),expectText("2:50"),failWrite(),tapLabel("LOG WORKOUT"),wait(250),
    expectText("NOT SAVED"),tapLabel("RETRY SAVE"),wait(300),expectNvs("workouts",1),
    expectNvs("version",6),expectNvs("totalLogs",1),reboot(),wait(400),tap("log"),wait(200),
    tap("log.training"),wait(200),tapLabel("HISTORY"),wait(200),expectText("2 X 1 HANG"),shot("records"),
    tapLabel("REPEATERS"),wait(250),expectText("2:50"),expectText("REST 2:30"),shot("record"),
    tapLabel("USE PLAN"),wait(200),expectText("0:10"),expectText("SETS 2"),expectNvs("totalLogs",1),
  }})});
  cases.push_back({"training-preset-write-retry-and-muted-motor",kip,join({training,shortRepeater,{
    tapLabel("BUZZ ON"),wait(200),failWrite(),tapLabel("START"),wait(300),expectText("WORKOUT PRESET"),
    tapLabel("RETRY SAVE"),wait(200),expectText("BUZZ OFF"),reboot(),wait(400),
    tap("log"),wait(200),tap("log.training"),wait(200),tapLabel("REPEATERS"),wait(200),
    expectText("0:10"),expectText("BUZZ OFF"),tapLabel("START"),wait(16000),
    expectBuzz(false),expectTone(true),tapLabel("LOG WORKOUT"),wait(250),expectNvs("workouts",1),
    tap("undo"),wait(200),expectNvs("workouts",0),expectNvs("dT",0),expectNvs("totalLogs",0),
  }})});
  cases.push_back({"manual-rest-replaces-the-automatic-attempt-reminder",kip,{
    wait(300),tap("attempt"),wait(300),tap("rest.break"),wait(200),tapLabel("+30 SEC"),wait(200),
    tapLabel("START REST"),wait(300),tapLabel("JUST REST"),wait(181000),expectBuzz(false),
    expectText("TIME LEFT"),wait(29000),expectBuzz(true),expectText("REST DONE"),expectNvs("sR",0),
    tapLabel("TO WALL"),wait(300),expectText("1 ATT 0 SEND"),expectNvs("totalLogs",1),
  }});
  cases.push_back({"home-and-session-keep-crag-and-record-pages",kip,{
    wait(300),tap("send.only"),wait(250),tapLabel("V4"),wait(400),expectText("FLASH"),
    wait(3000),expectText("1 SEND V4"),expectText("WEEK 1/3"),shot("home"),
    tap("shortcut.session"),wait(300),tapLabel("GYM"),wait(300),expectText("CRAG"),shot("session"),
    reboot(),wait(500),wait(92000),expectAsleep(false),tap("shortcut.session"),wait(200),
    expectText("CRAG"),tapLabel("HOME"),wait(250),tap("log"),wait(200),tapLabel("PROGRESS"),wait(250),
    expectText("PB"),expectText("V4"),tapLabel("PYRAMID"),wait(300),expectText("RECORD"),shot("pyramid"),
  }});
  // main stored the 124-byte head and the packed history without a journal.
  Saved compact = {};
  compact.version = kSaveVersion4;
  Pet previous = kNewPet;
  rollToToday(previous,20261203);
  applyLog(previous,LogKind::Rest,20261203);
  previous.session = {};
  rollToToday(previous,20261204);
  applyLog(previous,LogKind::Send,20261204);
  storePet(compact.pet,previous);
  auto compactImage = bytesOf(&compact,sizeof(compact));
  compactImage.resize(kMainBytes);
  History oldMain;
  historyClear(oldMain);
  historyAdd(oldMain,previous,packClimb(true,false,5));
  historyFlipOutdoor(oldMain);
  historyPack(oldMain,compactImage.data()+sizeof(compact));
  Seed fromMain = {1,50,true,0,0,{2026,12,4,15,5},compactImage};
  cases.push_back({"main-v4-keeps-location-grade-and-week-rests",fromMain,{
    wait(400),expectNvs("sS",1),expectNvs("weekRests",1),expectText("RETRY V4"),
    tap("attempt"),wait(400),reboot(),wait(400),tap("shortcut.session"),wait(300),
    expectText("CRAG"),tapLabel("VIEW"),wait(200),expectText("VIEW >"),expectText("EDIT >"),
    tap("entry.first"),wait(250),tapLabel("DELETE"),wait(250),tapLabel("DELETE"),wait(300),
    expectNvs("sA",0),expectNvs("sS",1),expectNvs("happy",60),expectNvs("weekRests",1),
  }});
  cases.push_back({"rest-activity-protects-only-two-days-per-week",kip,{
    wait(400),tap("log"),wait(200),tap("log.rest"),wait(300),expectNvs("weekRests",1),
    setRtc(2026,12,5,10,0),wait(700),tap("log"),wait(200),tap("log.rest"),wait(200),
    tapLabel("CONTINUE"),wait(300),expectNvs("weekRests",2),expectNvs("prot",1),
    setRtc(2026,12,6,10,0),wait(700),tap("log"),wait(200),tap("log.rest"),wait(200),
    tapLabel("CONTINUE"),wait(300),expectNvs("weekRests",2),expectNvs("prot",0),expectNvs("happy",50),
    setRtc(2026,12,7,10,0),wait(700),expectNvs("weekRests",0),expectNvs("happy",40),
  }});
  // Earlier UI/Rest Mode images predate weekRests in both Pet and Journal.
  for (int version : {4,5}) {
    Pet initial = kNewPet;
    initial.progress.ymd = 20261204;
    Pet logged = initial;
    applyLog(logged,LogKind::Attempt,20261204);
    auto image = v2Save(logged,{});
    image[0] = version;
    image.resize(kV3Bytes+628+(version==5 ? 510 : 0));
    uint16_t day = daysSince2020(20261204);
    uint16_t shown = day-(version==5);
    uint8_t packed[] = {1,0,5,255,1,0,uint8_t(shown),uint8_t(shown>>8),0,1,0,1,255,255,5};
    memcpy(image.data()+sizeof(SavedV3),packed,sizeof(packed));
    PetV3 old = {};
    storePetV3(old,initial);
    memcpy(image.data()+kV3Bytes,&old,sizeof(old));
    memcpy(image.data()+kV3Bytes+sizeof(old),&day,sizeof(day));
    if (version==5) memcpy(image.data()+kV3Bytes+628,&shown,sizeof(shown));
    Seed oldUI = {1,50,true,0,0,{2026,12,4,15,5},image};
    cases.push_back({version==4 ? "rest-mode-v4-migration" : "rest-mode-v5-migration",oldUI,{
      wait(400),expectNvs("sA",1),expectNvs("happy",52),expectNvs("version",version),
      reboot(),wait(500),tap("shortcut.session"),wait(300),tapLabel("VIEW"),wait(200),
      expectText(version==4 ? "DEC 4" : "DEC 3"),tapLabel("V4"),wait(200),tapLabel("DELETE"),wait(200),
      tapLabel("DELETE"),wait(300),expectNvs("happy",50),expectNvs("sA",0),expectNvs("totalLogs",0),
    }});
  }
  cases.push_back({"training-empty-history-returns-to-picker",kip,join({training,{
    tapLabel("HISTORY"),wait(400),expectText("NO WORKOUTS YET"),tapLabel("BACK"),wait(200),
    expectText("QUICK LOG"),expectNvs("totalLogs",0),
  }})});
  cases.push_back({"training-4x4-record-survives-keep-dates-and-edit-undo",kip,join({training,{
    tapLabel("4X4"),wait(200),tapLabel("START"),wait(300)
  },fourClimbs,{tapLabel("SKIP REST"),wait(300)},fourClimbs,{tapLabel("SKIP REST"),wait(300)},
  fourClimbs,{tapLabel("SKIP REST"),wait(300)},fourClimbs,{
    tapLabel("LOG WORKOUT"),wait(400),expectNvs("workouts",1),expectNvs("sT",1),expectNvs("sS",12)
  },openClock,{
    tap("clock.day+"),wait(200),tap("clock.save"),wait(200),tapLabel("KEEP DATES"),wait(300),
    reboot(),wait(400),expectNvs("version",6),expectNvs("workouts",1),
    tap("log"),wait(200),tap("log.training"),wait(200),tapLabel("HISTORY"),wait(200),
    expectText("12/16 SENT"),tapLabel("4X4"),wait(200),expectText("12 SENT"),expectText("DEC 4"),shot("results"),
    tapLabel("HOME"),wait(300),tap("shortcut.session"),wait(250),tapLabel("VIEW"),wait(250),
    tap("entry.first"),wait(200),tapLabel("CHANGE TYPE"),wait(200),tapLabel("REST"),wait(250),
    expectNvs("workouts",0),expectNvs("sT",0),tapLabel("UNDO"),wait(300),
    expectNvs("workouts",1),expectNvs("sT",1),expectNvs("sS",12),
  }})});
  cases.push_back({"clock-correction-retains-reopened-rewards",kip,join({{wait(400),tap("attempt.only"),wait(300),tapLabel("V1"),wait(300),
    tap("shortcut.session"),wait(200),tap("summary.close"),wait(300),expectNvs("happy",52)},openClock,{
    tap("clock.day+"),wait(200),tap("clock.day+"),wait(200),tap("clock.day+"),wait(200),tap("clock.day+"),wait(200),tap("clock.day+"),wait(200),
    tap("clock.day+"),wait(200),tap("clock.day+"),wait(200),tap("clock.day+"),wait(200),tap("clock.day+"),wait(200),tap("clock.day+"),wait(200),
    tap("clock.save"),wait(300),tap("sheet.home"),wait(300),reboot(),wait(300),expectNvs("ymd",20261214),expectNvs("happy",52),
    tap("log"),wait(200),tap("log.history"),wait(200),tapLabel("DEC 4"),wait(300),tapLabel("REOPEN"),wait(300),
    tapLabel("VIEW"),wait(300),tap("entry.first"),wait(200),tapLabel("EDIT CLIMB"),wait(200),expectText("KEEP"),
    tapLabel("V2"),wait(400),expectText("V2"),expectNvs("happy",52),expectNvs("dA",1),expectNvs("energy",90),
  }})});
  cases.push_back({"pyramid-pages-reach-every-grade",kip,{
    wait(400),tap("send.only"),wait(250),tapLabel("V0"),wait(300),tap("send.only"),wait(250),tapLabel("V1"),wait(300),tap("send.only"),wait(250),tapLabel("V2"),wait(300),tap("send.only"),wait(250),tapLabel("V3"),wait(300),
    tap("log"),wait(300),tapLabel("PROGRESS"),wait(300),tapLabel("PYRAMID"),wait(300),
    expectText("PAGE 1/2"),tapLabel("NEXT"),wait(300),expectText("PAGE 2/2"),shot("pyramid"),expectText("V3"),
    tapLabel("PREV"),wait(300),expectText("V0"),tapLabel("RECORD"),wait(200),expectText("DAYS TOGETHER")
  }});
  cases.push_back({"stick-three-jumps-finish-in-quiet-rest",kip,{
    wait(600),tap("log"),wait(400),tap("break.timer"),wait(400),
    tap("rest.start"),wait(400),tap("rest.stick"),wait(945),
    tap("stick.jump"),wait(150),expectText("STUCK!"),wait(785),
    expectText("MOVE 2/3"),tap("stick.jump"),wait(1470),
    expectText("MOVE 3/3"),tap("stick.jump"),wait(800),
    expectText("3 MOVES STUCK"),expectText("TIME LEFT"),expectNvs("happy",50),
  }});
  cases.push_back({"stick-cost",kip,{
    wait(400),tap("log"),wait(300),tap("menu.more"),wait(300),tapLabel("REST MODE"),wait(300),
    tapLabel("START REST"),wait(300),tapLabel("STICK IT"),wait(500),expectText("TAP ON GREEN"),
    label("aim"),wait(5000),label("switch"),tapLabel("JUST REST"),wait(500),expectText("TIME LEFT"),
    label("quiet"),wait(5000),label("exit"),tapLabel("END REST"),wait(300)
  }});

  cases.push_back({"warm-up-guide-pause-complete-and-log",kipBeforeWrap,{
    wait(400),tap("log"),wait(200),tap("log.warmup"),wait(300),expectText("5:00"),shot("warm-setup"),
    tapLabel("-"),wait(200),tapLabel("-"),wait(200),tapLabel("-"),wait(200),tapLabel("-"),wait(200),
    expectText("1:00"),tapLabel("START"),wait(5500),expectText("MOVE"),tapLabel("PAUSE"),wait(21500),
    expectText("MOVE"),tapLabel("RESUME"),wait(20000),expectText("TRAVERSE"),shot("warm-guide"),
    wait(20000),expectText("CLIMB EASY"),expectBuzz(true),wait(20000),expectText("WARM-UP DONE"),
    expectBuzz(true),expectNvs("sW",0),tapLabel("LOG WARM-UP"),wait(300),expectNvs("sW",1),
    expectNvs("workouts",0),expectNvs("happy",53),expectNvs("energy",95),
    tap("undo"),wait(300),expectNvs("sW",0),expectNvs("happy",50)
  }});
  cases.push_back({"warm-up-stop-does-not-log",kip,{
    wait(400),tap("log"),wait(200),tap("log.warmup"),wait(300),tapLabel("START"),wait(200),
    tapLabel("PAUSE"),wait(200),tapLabel("STOP"),wait(200),expectText("QUICK LOG"),
    tapLabel("BACK"),wait(300),expectText("ACTIVITIES"),expectNvs("totalLogs",0)
  }});
  cases.push_back({"unchanged-edit-and-location-preserve-undo",kip,{
    wait(300),tap("attempt.only"),wait(300),tapLabel("V1"),wait(300),tap("send"),wait(300),
    tap("shortcut.session"),wait(200),tapLabel("GYM"),wait(200),expectText("SLEEP 5M"),
    tapLabel("VIEW"),wait(200),tap("entry.first"),wait(200),tapLabel("EDIT CLIMB"),wait(200),
    tapLabel("KEEP"),wait(200),tapLabel("HOME"),wait(250),tap("undo"),wait(300),expectNvs("sS",0),
    tap("shortcut.session"),wait(250),expectText("CRAG")
  }});
  for (bool remove : {false,true}) {
    cases.push_back({remove?"deletion-cancels-attempt-buzz":"edit-to-send-cancels-attempt-buzz",kip,{
      wait(400),tap("attempt"),wait(350),tap("shortcut.session"),wait(250),tapLabel("VIEW"),wait(200),
      tap("entry.first"),wait(200),tapLabel(remove?"DELETE":"EDIT CLIMB"),wait(200),
      tapLabel(remove?"DELETE":"SEND"),wait(200),tapLabel(remove?"HOME":"KEEP"),wait(300),
      expectNvs("sA",0),wait(200000),expectBuzz(false)
    }});
  }
  cases.push_back({"warm-up-hold-stops-at-minimum",kip,{
    wait(400),tap("log"),wait(200),tap("log.warmup"),wait(200),hold("training.shorter",2700),
    wait(200),expectText("1:00"),expectNvs("sW",0),tapLabel("+"),wait(200),expectText("2:00")
  }});
  addHoldCases(cases);
  addBatteryCases(cases);
  addRestTimerCases(cases);
  addHistVerCases(cases);
  addExportCases(cases);
  return cases;
}
