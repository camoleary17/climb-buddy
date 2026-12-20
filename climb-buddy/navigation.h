#pragma once

#include "grade_sheet.h"
#include "training.h"

// Touch and paint both consume this list. Paged rows are whole buttons, so
// content from an adjacent page can never be pressed through the header.
enum MenuKey {
  NoKey, BackKey, HomeKey, HistoryKey, SessionKey, ActivitiesKey, MoreKey,
  StatsKey, ClimberKey, ClockKey, RestModeKey, SettingsKey, HelpKey, StartKey,
  EntriesKey, EndKey, FinishKey, RemoveKey, DeleteKey, EditKey, RetryKey,
  PrevKey, NextKey, AttemptKey, SendKey, BoulderKey, RopeKey, UngradedKey,
  SaveKey, MinusKey, PlusKey, KeepGradeKey, ReopenKey, UndoKey, LimitsKey,
  MoveKey, KeepDatesKey, RetrySaveKey, RollbackKey, ReviewKey,
  ContinueKey, NewSessionKey, RestHintKey, FindKey, ClearFilterKey,
  QuickLogKey, PauseKey, StopWorkoutKey, SkipRestKey, LogWorkoutKey,
  WorkoutLogKey, UsePlanKey, SetsKey, VibrateKey, FewerKey, MoreSetsKey,
  LessRecoveryKey, MoreRecoveryKey, ExportKey, PlaceKey, StatsPageKey,
  RepeatersKey, CircuitKey, HangsKey, ArcKey,
  ShorterKey, LongerKey, GamesKey, QuietKey, EndRestKey, ReplayKey, JumpKey,
  RecallKey, PairsKey, StickKey, CatchKey, RestCellKey,
  FieldKey = RestCellKey + 8, OptionKey = FieldKey + 6,
  ActivityKey = OptionKey + 3, RowKey = ActivityKey + 4, GradeKey = RowKey + 3
};

struct Navigation {
  int entriesBack = kOverlaySummary;
  int sessionBack = kOverlayLog;
  int historyBack = kOverlayLog;
  int caveBack = kOverlayNone;
  int page = 0, entriesPage = 0, historyPage = 0, tip = 0;
  int entry = -1, detailPage = 0, errorBack = kOverlayNone;
  int filter = -1, findPage = 0;
  int workoutRow = 0, statsPage = 0;
  int exported = -1;
  bool finding = false, reviewing = false, restHint = false;
  int visitBack = kOverlayNone;
  LogKind proposed = LogKind::Attempt;
  Options previousOptions = {};
  uint32_t gradeOpened = 0;
  bool guardRepeat = false;
  const char *saveReason = "PROGRESS";
  bool corrected = false;
  bool autoSplit = false;
  bool editing = false;
  ClockField field = ClockField::Hour;
  unsigned revision = 0;
};
Navigation nav;
const Rect kSessionShortcut = {208, 24, 108, 42};
const Rect kRetryShortcut = {4, 74, 120, 42};
inline Rect restTarget(const Bubble &b) { return {b.x-8,b.y-12,kBubbleW+16,42}; }
const uint16_t kGood = rgb565(182, 242, 150);
const uint16_t kWarn = rgb565(255, 165, 131);
const uint16_t kBlueText = rgb565(160, 220, 255);
const char *const activityNames[] = {"WARM-UP", "TRAINING", "ENDURANCE", "REST"};
const char *const entryNames[] = {"ATTEMPT", "SEND", "WARM-UP", "TRAINING", "ENDURANCE", "REST"};

struct MenuButton {
  int key;
  Rect box;
};
struct ControlList {
  MenuButton buttons[18];
  int count;
  void add(int key, Rect r) {
    if (key != NoKey && count < 18) buttons[count++] = {key, r};
  }
  void footer(int left, int middle, int right) {
    add(left, {4,193,100,44});
    add(middle, {110,193,100,44});
    add(right, {216,193,100,44});
  }
  int at(int x, int y) const {
    if (y >= 240 && x >= 0 && x < 320) {
      x = (x < 107 ? 54 : x < 214 ? 160 : 266);
      y = 215;
    }
    for (int i = 0; i < count; i++) if (inRect(buttons[i].box, x, y)) return buttons[i].key;
    return NoKey;
  }
};

inline uint8_t openItem(int index) {
  return history.climbs[history.sessions[history.open].from + index];
}

inline int lastGrade(bool rope) {
  return rope ? history.lastRope : history.lastBoulder;
}

// The two last-grade memories survive ungraded logs. Retry uses the last
// actual graded climb, even when the other scale was opened and skipped.
inline int retryIndex() {
  for (int i = history.climbCount - 1; i >= 0; --i) {
    uint8_t v = history.climbs[i];
    if (!isActivity(v) && !climbSkipped(v)) return i;
  }
  return -1;
}

inline int visibleEntries() {
  if (nav.filter < 0) return openEntries(history);
  int count = 0;
  for (int i=0; i<openEntries(history); ++i) if (openItem(i) == nav.filter) ++count;
  return count;
}

inline int entryAtRow(int row) {
  for (int i=openEntries(history)-1; i>=0; --i) {
    if ((nav.filter < 0 || openItem(i) == nav.filter) && row-- == 0) return i;
  }
  return -1;
}

inline bool canFilter() {
  return !nav.reviewing && detailSession == history.open && history.open != kNoSession;
}

inline int sessionCount() {
  const Session &s = pet.session;
  return s.attempts + s.sends + s.warm + s.train + s.endure + s.rest;
}

inline int pageCount(int items, int perPage) {
  return std::max(1, (items + perPage - 1) / perPage);
}

// One row for each distinct kind and grade. Include ungraded attempts and
// sends separately. No fixed sixteen-grade limit or unlabelled overflow.
struct Breakdown {
  uint8_t counts[256];
  uint8_t items[256];
  int size;
  void fill(const HistSession &s) {
    memset(counts, 0, sizeof(counts));
    size = 0;
    for (int i = 0; i < s.kept; ++i) ++counts[history.climbs[s.from+i]];
    for (bool send : {true, false}) {
      for (bool rope : {false, true}) {
        for (int g = gradeCount(rope) - 1; g >= -1; --g) {
          uint8_t v = packClimb(send, rope, g < 0 ? kGradeSkip : g);
          if (counts[v]) items[size++] = v;
        }
      }
    }
    for (int i = 40; i <= 43; ++i) if (counts[i]) items[size++] = i;
  }
};
Breakdown breakdown;

inline bool clockDraft() { return overlay == kOverlayClock || overlay == kMoveDates; }

Workout workout;
WorkoutPreset savedPreset;
inline int listPage() {
  return overlay == kOverlayHistory ? nav.historyPage : overlay == kEntries ? nav.entriesPage : nav.page;
}
inline int listPages() {
  if (overlay == kOverlayStats && nav.statsPage) return pageCount(pyramidFilled(sendsByGrade),kGradesPerPage);
  if (overlay == kTraining && workout.page == WorkoutPage::Records)
    return pageCount(history.workouts.count,3);
  if (overlay == kOverlayGrade) return pageCount(gradeCount(gradeRope), gradesPerPage(gradeRope));
  if (overlay == kOverlayHistory) return pageCount(historyRows(history), 3);
  if (overlay == kEntries) return pageCount(visibleEntries(), 3);
  if (overlay == kOverlayDetail) return pageCount(breakdown.size, canFilter() ? 3 : 6);
  return 1;
}

inline Rect tileBox(int i) { return {17 + i%2*146, 47 + i/2*66, 140, 61}; }
inline Rect rowBox(int i) { return {16, 49+i*47, 288, 41}; }

inline bool workoutStepper(int key) {
  return key == ShorterKey || key == LongerKey || (key >= FewerKey && key <= MoreRecoveryKey);
}

inline void trainingControls(ControlList &c) {
  const Workout &w = workout;
  if (w.page == WorkoutPage::Choose) {
    c.add(WorkoutLogKey,{195,5,112,42});
    for (int i=0; i<4; ++i) c.add(RepeatersKey+i,tileBox(i));
    c.footer(BackKey, HomeKey, QuickLogKey);
  } else if (w.page == WorkoutPage::Records) {
    for (int i=0; i<3 && nav.page*3+i<int(history.workouts.count); ++i)
      c.add(RowKey+i,rowBox(i));
    if (listPages()>1) c.footer(BackKey,PrevKey,NextKey);
    else c.footer(BackKey,HomeKey,NoKey);
  } else if (w.page == WorkoutPage::Detail) {
    c.footer(BackKey,HomeKey,UsePlanKey);
  } else if (w.page == WorkoutPage::Sets) {
    c.add(VibrateKey,{195,5,112,42});
    if (w.sets>1) c.add(FewerKey,{20,49,62,46});
    if (w.sets<10) c.add(MoreSetsKey,{238,49,62,46});
    if (w.recovery>30) c.add(LessRecoveryKey,{20,100,62,46});
    if (w.recovery<600) c.add(MoreRecoveryKey,{238,100,62,46});
    c.footer(BackKey,HomeKey,StartKey);
  } else if (w.page == WorkoutPage::Setup) {
    c.add(VibrateKey,{195,5,112,42});
    if (w.canAdjust(-1)) c.add(ShorterKey,{20,79,62,53});
    if (w.canAdjust(1)) c.add(LongerKey,{238,79,62,53});
    c.footer(BackKey, w.warmUp() ? QuickLogKey : w.protocol == Protocol::Repeaters ? SetsKey : HomeKey, StartKey);
  } else if (w.paused) {
    c.footer(StopWorkoutKey, NoKey, PauseKey);
  } else {
    if (w.circuit() && w.climbs && undoSaved) c.add(UndoKey,{209,5,96,42});
    if (w.page == WorkoutPage::Done) {
      c.add(BackKey,{4,193,94,44});
      c.add(HomeKey,{104,193,94,44});
      c.add(LogWorkoutKey,{204,193,112,44});
    } else if (w.circuit() && w.page == WorkoutPage::Work) c.footer(AttemptKey,PauseKey,SendKey);
    else c.footer(NoKey,PauseKey,w.circuit() ? SkipRestKey : NoKey);
  }
}

#include "rest_controls.h"

inline void menuControls(ControlList &c) {
  c.count = 0;
  if (restOverlay(overlay)) {
    restControls(c);
    return;
  }
  if (overlay == kTraining) {
    trainingControls(c);
    return;
  }
  int page = listPage();
  switch (overlay) {
    case kOverlayLog:
    case kChangeActivity:
    case kActivities:
    case kMore: {
      const int mainKeys[] = {ActivitiesKey, SessionKey, StatsKey, MoreKey};
      const int moreKeys[] = {ClockKey, RestModeKey, SettingsKey, HelpKey};
      const int activities[] = {ActivityKey, ActivityKey+1, RestModeKey, ActivityKey+3};
      for (int i = 0; i < 4; ++i) {
        if (overlay == kActivities && nav.restHint && i < 2) continue;
        int key = overlay == kActivities ? activities[i] : overlay == kChangeActivity ? ActivityKey+i :
                  overlay == kMore ? moreKeys[i] : mainKeys[i];
        c.add(key,tileBox(i));
      }
      if (overlay == kOverlayLog) c.footer(BackKey, HistoryKey, ClimberKey);
      else if (overlay == kChangeActivity) c.footer(BackKey, HomeKey, NoKey);
      else c.footer(BackKey, HomeKey, overlay == kMore ? ClimberKey : SessionKey);
      break;
    }
    case kSaveError:
      c.footer(ReviewKey, pendingOptions ? RollbackKey : NoKey, RetrySaveKey);
      break;
    case kMoveDates:
      c.add(MoveKey, {16,137,141,44});
      c.add(KeepDatesKey, {163,137,141,44});
      c.footer(BackKey, NoKey, NoKey);
      break;
    case kVisit:
      c.add(ContinueKey, {10,135,148,46});
      c.add(NewSessionKey, {163,135,141,46});
      c.footer(BackKey, NoKey, NoKey);
      break;
    case kLimits:
      c.footer(BackKey, HomeKey, ExportKey);
      break;
    case kOverlaySummary:
      if (nav.corrected && undoSaved) c.add(UndoKey, {216, 5, 90, 42});
      else if (openEntries(history)) c.add(PlaceKey,{213,5,94,42});
      if (openEntries(history)) c.add(EntriesKey, {17,126,140,46});
      if (sessionCount()) c.add(EndKey, {163,126,140,46});
      c.footer(BackKey, HomeKey, HistoryKey);
      break;
    case kEndSession:
    case kRemove:
      c.add(BackKey, {3,193,154,44});
      c.add(overlay == kRemove ? DeleteKey : FinishKey, {163,193,154,44});
      break;
    case kOverlayGrade: {
      c.add(AttemptKey, {12, 8, 105, 42});
      c.add(SendKey, {203, 8, 105, 42});
      if (page) c.add(PrevKey, {12, 53, 54, 42});
      c.add(BoulderKey, {70, 53, 88, 42});
      c.add(RopeKey, {162, 53, 88, 42});
      if (page+1 < listPages()) c.add(NextKey, {254, 53, 54, 42});
      int per = gradesPerPage(gradeRope);
      for (int i = 0; i < per && page*per+i < gradeCount(gradeRope); ++i)
        c.add(GradeKey+i, gradeBox(gradeRope,i));
      int last = lastGrade(gradeRope);
      c.footer(BackKey, UngradedKey, nav.editing || last != kGradeUnset ? KeepGradeKey : NoKey);
      break;
    }
    case kEntries:
    case kOverlayHistory:
    case kOverlayDetail: {
      bool log = overlay == kEntries, detail = overlay == kOverlayDetail;
      int n = log ? visibleEntries() : detail ? breakdown.size : historyRows(history);
      if (!detail || canFilter()) for (int i = 0; i < 3 && page*3+i < n; i++) c.add(RowKey+i, rowBox(i));
      int action = NoKey;
      if (nav.reviewing) {
        if (listPages() > 1) c.footer(BackKey, PrevKey, NextKey);
        else c.footer(BackKey, NoKey, NoKey);
        break;
      }
      if (detail) {
        if (canFilter()) action = EntriesKey;
        else if (canReopen(history,detailSession)) action = ReopenKey;
      } else if (!log) action = LimitsKey;
      else if (nav.corrected && undoSaved) action = UndoKey;
      else action = nav.filter >= 0 ? ClearFilterKey : FindKey;
      c.add(action, {210, 5, 96, 42});
      if (listPages() > 1) c.footer(BackKey, PrevKey, NextKey);
      else c.footer(BackKey, HomeKey, detail ? HistoryKey : SessionKey);
      break;
    }
    case kEdit:
      if (nav.entry >= history.journal.first) {
        c.add(EditKey, {17,124,140,47});
        c.add(RemoveKey, {163,124,140,47});
      }
      c.footer(BackKey, HomeKey, SessionKey);
      break;
    case kSettings:
      for (int i = 0; i < 3; ++i) c.add(OptionKey+i, rowBox(i));
      c.footer(BackKey, HomeKey, HistoryKey);
      break;
    case kOverlayClock:
      for (int i = 0; i < 6; ++i) c.add(FieldKey+i, clockFieldRect(i));
      c.add(MinusKey, {16,133,141,44});
      c.add(PlusKey, {163,133,141,44});
      c.footer(needClock ? NoKey : BackKey, needClock ? NoKey : HomeKey, SaveKey);
      break;
    case kHelp: c.footer(BackKey, HomeKey, NextKey); break;
    case kOverlayStats:
      c.add(StatsPageKey,{194,5,113,42});
      if (listPages()>1) c.footer(BackKey,PrevKey,NextKey);
      else c.footer(BackKey,HomeKey,HistoryKey);
      break;
  }
}

// Only called while the page layout is unchanged. A slide-off or a new
// touch owner must also restore the previously pressed button.
inline void addControlDamage(Damage &damage, int before, int after) {
  ControlList controls;
  menuControls(controls);
  for (int i = 0; i < controls.count; ++i) {
    const MenuButton &button = controls.buttons[i];
    if (button.key == before || button.key == after) addDamage(damage, button.box);
  }
}
