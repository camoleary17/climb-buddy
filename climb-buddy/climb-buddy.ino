/*
  climb-buddy

  A climbing pet for the M5Stack Core2.
  Use ATTEMPT or SEND, then a grade or LOG UNGRADED.
  MENU opens activities, session review, progress, history and settings.
  RETRY repeats the last grade. UNDO restores the last log for 15 seconds.

  Point values live in rewards.h. Where they stand is in layout.h.
*/

// Uncomment for a serial trace at 115200 baud. docs/device-guide.md says how to read it.
// #define CLIMB_BUDDY_TRACE 1

#include <M5Unified.h>
#include <Preferences.h>
#include <esp_sleep.h>
#include "play.h"
#include "day.h"
#include "rest.h"
#include "export.h"
#include "week.h"
#include "trace.h"
#ifdef ARDUINO_ARCH_ESP32
#include "startup.h"
#endif

History history;
History undoHistory;

int pickIndex = 0;
Screen screen = Screen::Play;
bool selectCanReturn = false;
int overlay = kOverlayNone;
Held held = {};
int detailSession = -1;
bool gradeSend = false;
// The toggle on the grade sheet. It is saved with the climb, not on its own.
int gradeRope = 0;
int pendingGrade = kGradeSkip;
bool dragScroll = false;
int dragX = 0;
int dragY = 0;
int dragOverlay = kOverlayNone;
const int kNoOwner = -1;
int ownerId = kNoOwner;

int clockYear = 2026;
int clockMonth = 12;
int clockDay = 4;
int clockHour = 12;
int clockMinute = 0;
bool needClock = false;
uint32_t clockRepeatAt = 0;
const uint32_t kClockRepeatDelayMs = 380;
const uint32_t kClockRepeatMs = 80;
uint32_t lastRtcAt = 0;
bool rtcPulled = false;
int clockSnapYear = 2026;
int clockSnapMonth = 12;
int clockSnapDay = 4;
int clockSnapHour = 12;
int clockSnapMinute = 0;

M5Canvas canvas(&M5.Display);
Scene shown = {};
// The Catch round. It lives in memory only, so the best score lasts
// until the board restarts.
Game game = {};

const uint16_t kHoldMs = 500;

uint32_t nextFrameAt = 0;

const uint32_t kPopMs = 900;
const int kPopRise = 28;
Pop popStart = {};
uint32_t popAt = 0;

const uint32_t kUndoMs = 15000;
Pet undoTo = {};
bool undoSaved = false;
// While a write is pending the UI allows read-only review. Keep the new values
// in RAM and retry the failed keys, without repeating the original action.
bool pendingPet = false, pendingOptions = false, pendingCharacter = false;
bool pendingClock = false;
bool pendingPreset = false;
bool trainingCue = false;
bool savePending() { return pendingPet || pendingOptions || pendingCharacter || pendingPreset; }
uint32_t undoSince = 0;

#include "navigation.h"
#include "navigation_view.h"

Navigation beforeReview;
int beforeReviewDetail = -1;

bool undoOpen(uint32_t now) {
  return undoSaved && now - undoSince < kUndoMs;
}

// A finger still on the chip when it closes holds nothing.
void closeUndo() {
  if (nav.corrected || (undoSaved && overlay == kTraining)) ++nav.revision;
  nav.corrected = false;
  undoSaved = false;
  if (held.part == HeldPart::Undo || (held.part == HeldPart::Menu && held.index == UndoKey)) {
    held = {};
  }
}

#ifdef CLIMB_BUDDY_TRACE
const char *heldName(const Held &h) {
  static char name[24];
  switch (h.part) {
    case HeldPart::Menu:
      snprintf(name, sizeof(name), "menu:%d", h.index);
      return name;
    case HeldPart::Bar:
      return h.bar == BarButton::Attempt ? "ATTEMPT" : h.bar == BarButton::Log ? "MENU" : h.bar == BarButton::Send ? "SEND" : "none";
    case HeldPart::Clock: {
      const char *what = h.clock == ClockControl::Save ? "SAVE" : h.clock == ClockControl::Cancel ? "CANCEL" : "none";
      const char *sign = "";
      for (const ClockStepper &stepper : kClockSteppers) {
        if (h.clock == stepper.minus || h.clock == stepper.plus) {
          what = stepper.label;
          sign = h.clock == stepper.plus ? "+" : "-";
        }
      }
      snprintf(name, sizeof(name), "clock:%s%s", what, sign);
      return name;
    }
    case HeldPart::Cave:
      if (h.cave == CaveButton::None) return "cave:none";
      if (h.cave == CaveButton::GridBack) return "cave:BACK";
      if (h.cave == CaveButton::GridHome) return "cave:HOME";
      if (h.cave == CaveButton::GridHistory) return "cave:HISTORY";
      if (h.cave == CaveButton::NoteBack) return "note:BACK";
      if (h.cave == CaveButton::NoteConfirm) return "note:CONFIRM";
      snprintf(name, sizeof(name), "cave:%s", kSelectNames[plateClimber(h.cave)]);
      return name;
    case HeldPart::Pet:
      return "pet";
    case HeldPart::Undo:
      return "undo";
    case HeldPart::None:
      break;
  }
  return "none";
}

// M5Unified moves base_msec to the release on a tap, so the press time is kept here.
uint32_t traceDownAt = 0;

void traceTouchDown(const m5::Touch_Class::touch_detail_t &t, const Held &h) {
  traceDownAt = millis();
  traceTouched();
  traceLine("touch down x=%d y=%d on=%s", t.x, t.y, heldName(h));
}

void traceTouchUp(const Held &h) {
  traceTouched();
  traceLine("touch up on=%s ms=%u", heldName(h), (unsigned)(millis() - traceDownAt));
}

void traceLog(const char *what) {
  traceLine("log %s points=%d happy=%d", what, pet.progress.gained - undoTo.progress.gained, pet.happiness);
}
#else
#define traceTouchDown(...)
#define traceTouchUp(...)
#define traceLog(...)
#endif

int loadCharacter() {
  Preferences prefs;
  if (!prefs.begin("climb-buddy", true)) {
    return -1;
  }
  int index = prefs.getInt("character", -1);
  prefs.end();
  return index;
}

bool saveCharacter(int index) {
  TracedPreferences prefs;
  if (!prefs.begin("climb-buddy", false)) {
    return false;
  }
  size_t wrote = prefs.putInt("character", index);
  prefs.end();
  return wrote == sizeof(int32_t);
}

StatsBoard currentStatsBoard() {
  const Pet &p = pet;
  // The birth date is day 1, and a clock set back before it still shows day 1.
  int together = p.growth.bornYmd != 0 && p.progress.ymd != 0 ? daysBetween(p.growth.bornYmd, p.progress.ymd) + 1 : 1;
  const Stats &s = p.stats;
  return {p.growth.stage, p.growth.loggedDays, together < 1 ? 1 : together, s.totalAttempts + s.totalSends, s.totalSends,
          s.streak, s.bestStreak, s.weekGain, s.bestWeek, nav.statsPage ? nav.page+1 : 0};
}

// All history mutations pass through remember(), including failed saves.
bool shortcutsDirty = true;
void remember() {
  shortcutsDirty = true;
  pendingPet = !savePet(pet, world);
  if (!pendingPet) nav.saveReason = "PROGRESS";
}

Pop popOver(const Actor &actor, int kind, int points, int scale) {
  Pop pop = {kind, points, scale, actor.x + kSpriteW / 2, actor.y + kSpriteH - kCharacters[characterIndex].heartLift - kGlyphPx * scale - 4};
  Rect r = popRect(pop);
  if (r.x < 2) {
    pop.x += 2 - r.x;
  }
  if (r.x + r.w > kScreenW - 2) {
    pop.x -= r.x + r.w - (kScreenW - 2);
  }
  if (pop.y < kSceneTop + 2 + kPopRise) {
    pop.y = kSceneTop + 2 + kPopRise;
  }
  return pop;
}

void startPop(int kind, int points, int scale) {
  PlayScene staged = {};
  stageClimber(staged, characterIndex, pet.happiness, millis(), tired(pet.energy));
  stagePresence(staged, millis());
  popStart = popOver(staged.actor, kind, points, scale);
  popAt = millis();
}

int popRise(uint32_t age) {
  float left = 1.0f - (float)age / kPopMs;
  return (int)(kPopRise * (1.0f - left * left * left));
}

void snapshotUndo(bool correction) {
  undoTo = pet;
  undoHistory = history;
  undoSaved = true;
  undoSince = millis();
  nav.corrected = correction;
}

void logAct(LogKind kind, int decision) {
  bool training = overlay == kTraining || (overlay == kVisit && nav.visitBack == kTraining);
  bool circuitClimb = training && (kind == LogKind::Send || kind == LogKind::Attempt);
  // The date may have turned since the last pull, and a log counts toward the new day.
  int today = readRtc();
  int n = openEntries(history);
  if (n && n < 255 && today && decision == NoKey) {
    int lastDay = n > history.journal.first ? history.activityDates[n-1] : history.sessions[history.open].start;
    if (lastDay != daysSince2020(today)) {
      nav.visitBack = overlay;
      nav.proposed = kind;
      overlay = kVisit;
      return;
    }
  }
  overlay = kOverlayNone;
  int act = kind == LogKind::Send ? kActClimb : kind == LogKind::Attempt ? kActTry :
            kind == LogKind::Rest ? kActRest : kActBoost;
  beginAct(characterIndex, act);
  snapshotUndo(false);
  nav.autoSplit = openEntries(history) >= 255;
  if (nav.autoSplit || decision == NewSessionKey) {
    historyClose(history);
    pet.session = {};
  }
  uint8_t item = kind == LogKind::Attempt || kind == LogKind::Send
    ? packClimb(kind == LogKind::Send, gradeRope, pendingGrade)
    : 40 + (int)kind - (int)LogKind::WarmUp;
  bool flash = kind == LogKind::Send && pendingGrade != kGradeSkip &&
               historySameTries(history,gradeRope,pendingGrade) == 0;
  bool best = kind == LogKind::Send && beatsPersonalBest(history,gradeRope,pendingGrade);
  historyAdd(history, pet, item);
  if (training && kind == LogKind::Training && workout.page == WorkoutPage::Done) {
    int entry = openEntries(history)-1;
    history.workouts.add(workout.result(history.activityDates[entry],clockHour*60+clockMinute,entry));
  }
  int got = applyLog(pet, kind, today);
  if (got > 0) startPop(flash ? kPopFlash : best ? kPopBest : kPopPoints, got, kind == LogKind::Send ? 2 : 1);
  else if (logGain(kind)) startPop(kPopMax,0,1);
  else popStart = {};
  if (kind == LogKind::Attempt && !circuitClimb) armRest(millis(), openEntries(history)-1);
  else if (kind == LogKind::Send || nav.autoSplit || decision == NewSessionKey) cancelRest();
  startLevelUp(undoTo.growth.stage, pet.growth.stage, millis(), characterIndex, act);
  nav.saveReason = entryNames[(int)kind];
  traceLog(nav.saveReason);
  if (circuitClimb) {
    workout.record(kind == LogKind::Send, millis());
    trainingCue = workout.page != WorkoutPage::Work;
    overlay = kTraining;
  }
  remember();
}

void undo() {
  cancelRest();
  pet = undoTo;
  history = undoHistory;
  undoLevelUp(pet.growth.stage);
  if (nav.corrected && (overlay == kEntries || overlay == kOverlaySummary)) {
    overlay = kEntries;
    nav.filter = -1;
    nav.entriesPage = (openEntries(history) - 1 - nav.entry) / 3;
  }
  closeUndo();
  cancelAction();
  nav.saveReason = "UNDO";
  traceLine("undo happy=%d", pet.happiness);
  remember();
  startPop(kPopUndone, 0, 1);
}

void petClimber() {
  beginAct(characterIndex, kActPet);
  startPop(kPopHearts, 0, 1);
  traceLine("pet");
}

void openGrade(bool send) {
  gradeSend = send;
  nav.gradeOpened = millis();
  nav.guardRepeat = send && overlay == kOverlayNone;
  nav.editing = overlay == kEdit;
  gradeRope = nav.editing ? climbIsRope(openItem(nav.entry)) : history.rope;
  int last = nav.editing ? climbIndex(openItem(nav.entry)) : lastGrade(gradeRope);
  nav.page = last >= gradeCount(gradeRope) ? 0 : last / gradesPerPage(gradeRope);
  overlay = kOverlayGrade;
}

void revise(int replacement) {
  readRtc();
  if (replacement == openItem(nav.entry)) {
    nav.editing = false;
    overlay = kEntries;
    return;
  }
  if (restTimer.armed) {
    if (nav.entry == restTimer.entry && (replacement < 0 || entryKind(replacement) != LogKind::Attempt))
      cancelRest();
    else if (replacement < 0 && nav.entry < restTimer.entry) --restTimer.entry;
  }
  snapshotUndo(true);
  if (reviseEntry(history, pet, nav.entry, replacement)) {
    endLevelUp();
    cancelAction();
    nav.saveReason = replacement < 0 ? "DELETION" : "EDIT";
    remember();
  }
  nav.filter = -1;
  nav.editing = false;
  nav.entriesPage = std::max(0,openEntries(history)-1-nav.entry)/3;
  overlay = openEntries(history) ? kEntries : kOverlaySummary;
}

void commitGrade(int index) {
  if (nav.editing) {
    revise(packClimb(gradeSend, gradeRope, index));
    return;
  }
  pendingGrade = index;
  logAct(gradeSend ? LogKind::Send : LogKind::Attempt, NoKey);
}

void changePage(int direction) {
  int &page = overlay == kEntries ? nav.entriesPage : overlay == kOverlayHistory ? nav.historyPage : nav.page;
  page = std::max(0, std::min(page + direction, listPages()-1));
}

void backFromMenu() {
  switch (overlay) {
    case kVisit: overlay = nav.visitBack; break;
    case kChangeActivity: overlay = kEdit; break;
    case kOverlayLog: overlay = kOverlayNone; break;
    case kOverlayGrade: overlay = nav.editing ? kEntries : kOverlayNone; nav.editing = false; break;
    case kOverlayClock: cancelClock(); break;
    case kMoveDates: overlay = kOverlayClock; break;
    case kLimits: overlay = kOverlayHistory; break;
    case kActivities: overlay = nav.restHint ? kOverlayNone : kOverlayLog; nav.restHint = false; break;
    case kMore: case kOverlayStats: overlay = kOverlayLog; break;
    case kSettings: case kHelp: overlay = kMore; break;
    case kOverlaySummary: overlay = nav.sessionBack; break;
    case kEndSession: overlay = kOverlaySummary; break;
    case kEntries:
      overlay = nav.entriesBack;
      if (overlay == kOverlayDetail) {
        breakdown.fill(history.sessions[detailSession]);
        nav.page = std::min(nav.detailPage, listPages()-1);
      }
      break;
    case kEdit: overlay = kEntries; break;
    case kRemove: overlay = kEdit; break;
    case kOverlayDetail:
      if (nav.finding) {
        nav.finding = false;
        nav.filter = -1;
        nav.entriesBack = kOverlaySummary;
        nav.entriesPage = std::min(nav.findPage, pageCount(openEntries(history),3)-1);
        overlay = kEntries;
      } else overlay = kOverlayHistory;
      break;
    case kOverlayHistory:
      if (nav.reviewing) {
        nav = beforeReview;
        detailSession = beforeReviewDetail;
        if (detailSession >= 0 && detailSession < history.count) breakdown.fill(history.sessions[detailSession]);
        overlay = kSaveError;
      } else overlay = nav.historyBack;
      break;
  }
}

void openEntriesList(int filter) {
  nav.entriesBack = overlay;
  if (overlay == kOverlayDetail) {
    if (!nav.finding) nav.sessionBack = kOverlayLog;
    nav.detailPage = nav.page;
  } else nav.finding = false;
  nav.filter = filter;
  nav.entriesPage = 0;
  overlay = kEntries;
}

bool rememberPreset() {
  if (!memcmp(&savedPreset,static_cast<const WorkoutPreset *>(&workout),sizeof(savedPreset))) return true;
  pendingPreset = !saveWorkoutPreset(workout);
  if (pendingPreset) nav.saveReason = "WORKOUT PRESET";
  else savedPreset = workout;
  return !pendingPreset;
}

void trainingAction(int key, uint32_t now) {
  Workout &w = workout;
  if ((w.page == WorkoutPage::Setup || w.page == WorkoutPage::Sets) &&
      (key == StartKey || key == HomeKey || key == BackKey) && !rememberPreset()) return;
  if (w.page == WorkoutPage::Records && key >= RowKey && key < GradeKey) {
    nav.workoutRow = nav.page*3+key-RowKey;
    w.page = WorkoutPage::Detail;
    return;
  }
  if (key >= RepeatersKey && key <= ArcKey) {
    w.protocol = (Protocol)(key-RepeatersKey);
    w.page = WorkoutPage::Setup;
    return;
  }
  switch (key) {
    case BackKey:
      if (w.page == WorkoutPage::Choose || (w.warmUp() && w.page == WorkoutPage::Setup)) overlay = kActivities;
      else if (w.warmUp()) w.page = WorkoutPage::Setup;
      else if (w.page == WorkoutPage::Detail) w.page = WorkoutPage::Records;
      else if (w.page == WorkoutPage::Sets) w.page = WorkoutPage::Setup;
      else w.page = WorkoutPage::Choose;
      break;
    case WorkoutLogKey: nav.page = 0; w.page = WorkoutPage::Records; break;
    case UsePlanKey: w.usePlan(history.workouts.rows[nav.workoutRow]); break;
    case PrevKey: changePage(nav.page ? -1 : listPages()-1); break;
    case NextKey: changePage(nav.page+1 == listPages() ? -nav.page : 1); break;
    case VibrateKey: w.vibrate = !w.vibrate; break;
    case SetsKey: w.page = WorkoutPage::Sets; break;
    case FewerKey: if (w.sets>1) --w.sets; break;
    case MoreSetsKey: if (w.sets<10) ++w.sets; break;
    case LessRecoveryKey: if (w.recovery>30) w.recovery-=30; break;
    case MoreRecoveryKey: if (w.recovery<600) w.recovery+=30; break;
    case HomeKey: overlay = kOverlayNone; break;
    case ShorterKey: w.adjust(-1); break;
    case LongerKey: w.adjust(1); break;
    case StartKey: cancelRest(); w.begin(millis()); break;
    case PauseKey: w.togglePause(now); break;
    case StopWorkoutKey:
      w.paused = false;
      w.page = w.warmUp() ? WorkoutPage::Setup : WorkoutPage::Choose;
      break;
    case SkipRestKey: w.phase(WorkoutPage::Work,0,now); trainingCue = true; break;
    case QuickLogKey: case LogWorkoutKey:
      logAct(w.warmUp() ? LogKind::WarmUp : LogKind::Training,NoKey);
      break;
    case AttemptKey: case SendKey:
      gradeRope = false;
      pendingGrade = kGradeSkip;
      logAct(key == SendKey ? LogKind::Send : LogKind::Attempt,NoKey);
      break;
    case UndoKey:
      readRtc();
      if (w.climbs && undoOpen(millis())) {
        undo();
        w.undoClimb(now);
      }
      break;
  }
}

void menuAction(int key) {
  if (restOverlay(overlay)) {
    restAction(key,millis());
    return;
  }
  if (overlay == kTraining) {
    trainingAction(key,millis());
    return;
  }
  if (key >= GradeKey) {
    commitGrade(nav.page*gradesPerPage(gradeRope)+key-GradeKey);
  } else if (key >= RowKey) {
    int row = listPage()*3+key-RowKey;
    if (overlay == kEntries) {
      nav.entry = entryAtRow(row);
      overlay = kEdit;
    } else {
      if (overlay == kOverlayDetail) {
        openEntriesList(breakdown.items[row]);
        return;
      }
      nav.finding = false;
      detailSession = historySessionAt(history,row);
      if (detailSession < 0) return;
      breakdown.fill(history.sessions[detailSession]);
      nav.page = 0;
      overlay = kOverlayDetail;
    }
  } else if (key >= ActivityKey) {
    int index = key-ActivityKey;
    LogKind kind = (LogKind)((int)LogKind::WarmUp+index);
    if (overlay == kChangeActivity) revise(40 + index);
    else if (kind == LogKind::Training || kind == LogKind::WarmUp) {
      workout.protocol = kind == LogKind::WarmUp ? Protocol::WarmUp : Protocol::Repeaters;
      workout.page = workout.warmUp() ? WorkoutPage::Setup : WorkoutPage::Choose;
      overlay = kTraining;
    }
    else logAct(kind, NoKey);
  } else if (key >= OptionKey) {
    bool *values[] = {&options.retry,&options.reminder,&options.sound};
    bool &flag = *values[key-OptionKey];
    nav.previousOptions = options;
    flag = !flag;
    pendingOptions = !saveOptions();
    if (pendingOptions) nav.saveReason = key == OptionKey ? "REPEAT ATTEMPT" : key == OptionKey+1 ? "7 PM REMINDER" : "SOUND";
  } else if (key >= FieldKey) {
    nav.field = (ClockField)(key-FieldKey);
  } else switch (key) {
    case HomeKey:
      if (overlay == kOverlayClock) cancelClock();
      nav.editing = false;
      overlay = kOverlayNone;
      break;
    case BackKey: backFromMenu(); break;
    case MoreKey: overlay = kMore; break;
    case SettingsKey: overlay = kSettings; break;
    case HelpKey: nav.tip = 0; overlay = kHelp; break;
    case ClimberKey: openCave(); break;
    case StatsKey: nav.statsPage = 0; overlay = kOverlayStats; break;
    case StatsPageKey:
      nav.statsPage ^= 1;
      nav.page = 0;
      if (nav.statsPage) countGradeSends(history,sendsByGrade);
      break;
    case ExportKey: nav.exported = exportToSerial(history); break;
    case PlaceKey:
      if (historyFlipOutdoor(history)) {
        // The first entry has no previous location to preserve.
        if (undoSaved && openEntries(history) > 1) historyFlipOutdoor(undoHistory);
        nav.saveReason = "LOCATION";
        remember();
      }
      break;
    case ClockKey: openClock(); break;
    case SaveKey:
      if (openEntries(history) > history.journal.first &&
          packYmd(clockYear, clockMonth, clockDay) != todayYmd())
        overlay = kMoveDates;
      else saveClock(true);
      break;
    case MoveKey: saveClock(true); break;
    case KeepDatesKey: saveClock(false); break;
    case ContinueKey: case NewSessionKey: logAct(nav.proposed, key); break;
    case ReviewKey:
      beforeReview = nav;
      beforeReviewDetail = detailSession;
      nav.reviewing = true;
      nav.historyPage = 0;
      overlay = kOverlayHistory;
      break;
    case RollbackKey:
      options = nav.previousOptions;
      pendingOptions = false;
      nav.saveReason = "PROGRESS";
      if (!savePending()) overlay = nav.errorBack;
      break;
    case RetrySaveKey:
      if (pendingPreset) rememberPreset();
      if (pendingPet) remember();
      if (pendingOptions) pendingOptions = !saveOptions();
      if (pendingCharacter) pendingCharacter = !saveCharacter(characterIndex);
      if (!savePending()) {
        nav.saveReason = "PROGRESS";
        overlay = nav.errorBack;
        if (pendingClock) {
          pendingClock = false;
          writeClock();
        }
      }
      break;
    case LimitsKey: nav.exported = -1; overlay = kLimits; break;
    case UndoKey:
      readRtc();
      if (nav.corrected && undoOpen(millis())) undo();
      break;
    case ReopenKey:
      if (reopenLatest(history,pet,detailSession)) {
        closeUndo();
        updateActivityRange(history);
        nav.saveReason = "REOPEN SESSION";
        remember();
        if (nav.historyBack == kOverlaySummary) nav.historyBack = kOverlayLog;
        nav.sessionBack = kOverlayHistory;
        overlay = kOverlaySummary;
      }
      break;
    case RestModeKey:
      restBack = overlay;
      restMode.page = RestPage::Setup;
      overlay = kRestMode;
      break;
    case RestHintKey: case ActivitiesKey:
      nav.restHint = key == RestHintKey;
      overlay = kActivities;
      break;
    case HistoryKey:
      if (overlay != kOverlayDetail) {
        if (overlay != kOverlaySummary || nav.sessionBack != kOverlayHistory)
          nav.historyBack = overlay;
        nav.historyPage = 0;
      }
      overlay = kOverlayHistory;
      break;
    case SessionKey:
      if (overlay != kEntries && overlay != kEdit)
        nav.sessionBack = overlay == kOverlayHistory ? kOverlayLog : overlay;
      overlay = kOverlaySummary;
      break;
    case EndKey: overlay = kEndSession; break;
    case FinishKey:
      cancelRest();
      closeUndo();
      historyClose(history);
      pet.session = {};
      nav.saveReason = "END SESSION";
      remember();
      overlay = kOverlayNone;
      break;
    case EntriesKey: openEntriesList(-1); break;
    case ClearFilterKey: nav.filter = -1; nav.entriesPage = 0; break;
    case FindKey:
      nav.finding = nav.entriesBack == kOverlaySummary || nav.finding;
      nav.findPage = nav.entriesPage;
      detailSession = history.open;
      breakdown.fill(history.sessions[detailSession]);
      nav.page = 0;
      overlay = kOverlayDetail;
      break;
    case EditKey:
      if (isActivity(openItem(nav.entry))) overlay = kChangeActivity;
      else openGrade(climbIsSend(openItem(nav.entry)));
      break;
    case RemoveKey: overlay = kRemove; break;
    case DeleteKey: revise(-1); break;
    case PrevKey: changePage(listPage() ? -1 : listPages()-1); break;
    case NextKey:
      if (overlay == kHelp) nav.tip = (nav.tip+1)%5;
      else changePage(listPage()+1 == listPages() ? -listPage() : 1);
      break;
    case AttemptKey: case SendKey: gradeSend = key == SendKey; break;
    case BoulderKey: case RopeKey: {
      gradeRope = key == RopeKey;
      int last = lastGrade(gradeRope);
      nav.page = last == kGradeUnset ? 0 : last/gradesPerPage(gradeRope);
      break;
    }
    case KeepGradeKey:
      if (nav.editing) {
        uint8_t item = openItem(nav.entry);
        gradeRope = climbIsRope(item);
        commitGrade(climbIndex(item));
      } else commitGrade(lastGrade(gradeRope));
      break;
    case UngradedKey: commitGrade(kGradeSkip); break;
    case RetryKey: {
      int index = retryIndex();
      if (index < 0) break;
      int v = history.climbs[index];
      gradeRope = climbIsRope(v);
      pendingGrade = climbIndex(v);
      logAct(LogKind::Attempt, NoKey);
      break;
    }
  }
}

void clampClockDay() {
  int last = daysInMonth(clockYear, clockMonth);
  if (clockDay > last) {
    clockDay = last;
  }
  if (clockDay < 1) {
    clockDay = 1;
  }
}

// Hour stays on the same side of noon: 12 steps to 1, AM/PM is its own field.
void stepClock(ClockField field, int dir) {
  if (field == ClockField::Hour) {
    bool pm = hourIsPm(clockHour);
    int hour = hourTo12(clockHour) + dir;
    if (hour > 12) hour = 1;
    if (hour < 1) hour = 12;
    clockHour = hourTo24(hour, pm);
  } else if (field == ClockField::Minute) {
    clockMinute += dir;
    if (clockMinute > 59) clockMinute = 0;
    if (clockMinute < 0) clockMinute = 59;
  } else if (field == ClockField::AmPm) {
    clockHour = (clockHour + 12) % 24;
  } else if (field == ClockField::Month) {
    clockMonth += dir;
    if (clockMonth > 12) clockMonth = 1;
    if (clockMonth < 1) clockMonth = 12;
    clampClockDay();
  } else if (field == ClockField::Day) {
    int last = daysInMonth(clockYear, clockMonth);
    clockDay += dir;
    if (clockDay > last) clockDay = 1;
    if (clockDay < 1) clockDay = last;
  } else {
    clockYear += dir;
    if (clockYear > 2099) clockYear = 2024;
    if (clockYear < 2024) clockYear = 2099;
    clampClockDay();
  }
}

void snapshotClock() {
  clockSnapYear = clockYear;
  clockSnapMonth = clockMonth;
  clockSnapDay = clockDay;
  clockSnapHour = clockHour;
  clockSnapMinute = clockMinute;
}

void restoreClock() {
  clockYear = clockSnapYear;
  clockMonth = clockSnapMonth;
  clockDay = clockSnapDay;
  clockHour = clockSnapHour;
  clockMinute = clockSnapMinute;
}

void readRtcIntoClock() {
  m5::rtc_datetime_t dt = M5.Rtc.getDateTime();
  if (rtcTrusted(dt)) {
    clockYear = dt.date.year;
    clockMonth = dt.date.month;
    clockDay = dt.date.date;
    clockHour = dt.time.hours;
    clockMinute = dt.time.minutes;
  } else if (pet.progress.ymd != 0) {
    // An untrusted clock starts from the last day the board saved, at noon.
    unpackYmd(pet.progress.ymd, clockYear, clockMonth, clockDay);
    clockHour = 12;
    clockMinute = 0;
  }
}

void openClock() {
  nav.field = ClockField::Hour;
  readRtcIntoClock();
  snapshotClock();
  overlay = kOverlayClock;
}

void saveClock(bool moveDates) {
  clampClockDay();
  // Setting the clock relabels the current day. Only real days passing decay.
  // A power cut between the RTC write and the save must not leave the saved
  // day behind the RTC, or the next boot decays days that never passed, so the
  // write that moves the day back goes first. Either way the boot relabels.
  // The open sheet holds off the RTC's reads, so the saved day can lag the
  // RTC's. It catches up first, so a cut after the RTC write never leaves it
  // behind a day between the two.
  int day = packYmd(clockYear, clockMonth, clockDay);
  int today = todayYmd();
  if (day != today) {
    closeUndo();
    // Relabel the saved day without adding decay on a later correction.
    // The latest closed session is still editable. Shift its reward
    // timeline too, without changing its displayed activity dates.
    int entries = openEntries(history);
    bool closed = canReopen(history, int(history.count)-1);
    if (closed) entries = history.sessions[history.count-1].kept;
    if (entries > history.journal.first) {
      int delta = daysBetween(pet.progress.ymd,day);
      Journal &j = history.journal;
      auto shifted = [delta](int old) { return std::max(0, old+delta); };
      relabel(j.initial,ymdSince2020(shifted(daysSince2020(j.initial.progress.ymd))));
      for (int i=j.first; i<entries; ++i) {
        j.dates[i] = shifted(j.dates[i]);
        if (!closed && moveDates) history.activityDates[i] = shifted(history.activityDates[i]);
      }
      updateActivityRange(history);
    }
  }
  if (pet.progress.ymd != 0 && pet.progress.ymd < today) {
    relabel(pet, today);
    remember();
  }
  if (day >= today) {
    relabel(pet, day);
    remember();
    if (pendingPet) {
      nav.saveReason = "CLOCK CHANGE";
      pendingClock = true;
      return;
    }
  }
  writeClock();
}

void writeClock() {
  int day = packYmd(clockYear, clockMonth, clockDay);
  bool forward = day >= todayYmd();
  m5::rtc_date_t date(clockYear, clockMonth, clockDay, -1);
  m5::rtc_time_t time(clockHour, clockMinute, 0);
  M5.Rtc.setDateTime(&date, &time);
  traceLine("clock set=%04d-%02d-%02dT%02d:%02d", clockYear, clockMonth, clockDay, clockHour, clockMinute);
  if (!forward) {
    relabel(pet, day);
    nav.saveReason = "CLOCK CHANGE";
    remember();
  }
  overlay = needClock ? kOverlayNone : kMore;
  needClock = false;
}

void cancelClock() {
  restoreClock();
  overlay = kMore;
}

void applyClock(ClockControl control) {
  if (control == ClockControl::Save) {
    saveClock(true);
    return;
  }
  if (control == ClockControl::Cancel) {
    cancelClock();
    return;
  }
  for (const ClockStepper &stepper : kClockSteppers) {
    if (control == stepper.minus || control == stepper.plus) {
      stepClock(stepper.field, control == stepper.plus ? 1 : -1);
    }
  }
}

// Returns today, or 0 when the RTC cannot be trusted.
int readRtc() {
  m5::rtc_datetime_t dt = M5.Rtc.getDateTime();
  if (!rtcTrusted(dt)) {
    return 0;
  }
  clockYear = dt.date.year;
  clockMonth = dt.date.month;
  clockDay = dt.date.date;
  clockHour = dt.time.hours;
  clockMinute = dt.time.minutes;
  int today = packYmd(clockYear, clockMonth, clockDay);
  if (today != pet.progress.ymd) {
    // The undo snapshot belongs to the old day.
    closeUndo();
    rollToToday(pet, today);
    remember();
  }
  return today;
}

// Elapsed time, not a deadline: the cave and the clock sheet skip pulls for as
// long as they stay open, and a deadline that old reads as the future.
void pullRtc(uint32_t now) {
  if (rtcPulled && now - lastRtcAt < 500) {
    return;
  }
  rtcPulled = true;
  lastRtcAt = now;
  readRtc();
}

BarButton buttonAt(int x) {
  if (x < 107) return BarButton::Attempt;
  if (x < 214) return BarButton::Log;
  return BarButton::Send;
}

Held heldAt(int x, int y) {
  Held h = {};
  if (screen == Screen::CaveNote) {
    h.part = HeldPart::Cave;
    h.cave = caveFooterAt(x, y, true);
  } else if (screen == Screen::CaveGrid) {
    h.part = HeldPart::Cave;
    h.cave = selectCanReturn && y >= 193 ? caveFooterAt(x, y, false) : plateAt(x, y);
  } else if (overlay != kOverlayNone) {
    ControlList buttons;
    menuControls(buttons);
    h.index = buttons.at(x,y);
    if (overlay == kChangeActivity && h.index == ActivityKey + (openItem(nav.entry)-40)) return {};
    if (h.index == MinusKey || h.index == PlusKey) {
      h.part = HeldPart::Clock;
      const auto &step = kClockSteppers[(int)nav.field];
      h.clock = h.index == MinusKey ? step.minus : step.plus;
    } else if (h.index) {
      h.part = HeldPart::Menu;
    }
  } else if (y >= kButtonY) {
    h.part = HeldPart::Bar;
    h.bar = buttonAt(x);
  } else if (shown.play.shortcuts.rest && inRect(kRestShortcut,x,y)) {
    h.part = HeldPart::Menu;
    h.index = RestModeKey;
  } else if (shown.play.shortcuts.retry && inRect(kRetryShortcut,x,y)) {
    h.part = HeldPart::Menu;
    h.index = RetryKey;
  } else if (shown.play.shortcuts.session && inRect(kSessionShortcut,x,y)) {
    h.part = HeldPart::Menu;
    h.index = SessionKey;
  } else if (undoOpen(millis()) && inRect(kUndoRect, x, y)) {
    h.part = HeldPart::Undo;
  } else if (shown.play.bubble.on && inRect(restTarget(shown.play.bubble),x,y)) {
    h.part = HeldPart::Menu;
    h.index = RestHintKey;
  } else if (inRect(petRect(shown.play.actor), x, y)) {
    h.part = HeldPart::Pet;
  }
  return h;
}

void release(const Held &h) {
  if (h.part == HeldPart::Bar) {
    if (h.bar == BarButton::Attempt) {
      openGrade(false);
    } else if (h.bar == BarButton::Log) {
      overlay = kOverlayLog;
    } else {
      openGrade(true);
    }
  } else if (h.part == HeldPart::Menu) {
    menuAction(h.index);
  } else if (h.part == HeldPart::Pet) {
    petClimber();
  } else if (h.part == HeldPart::Clock) {
    applyClock(h.clock);
  } else if (h.part == HeldPart::Undo) {
    // A date that turned since the last pull closes the undo first.
    readRtc();
    if (undoOpen(millis())) {
      undo();
    }
  } else if (h.cave == CaveButton::NoteBack) {
    pickIndex = characterIndex;
    screen = Screen::CaveGrid;
  } else if (h.cave == CaveButton::NoteConfirm) {
    confirmSelect();
  } else if (h.cave == CaveButton::GridHome || h.cave == CaveButton::GridHistory) {
    leaveSelect();
    if (h.cave == CaveButton::GridHome) overlay = kOverlayNone;
    else menuAction(HistoryKey);
  } else if (h.cave == CaveButton::GridBack) {
    leaveSelect();
  } else {
    pickIndex = plateClimber(h.cave);
    screen = Screen::CaveNote;
  }
}

void openCave() {
  nav.caveBack = overlay;
  pickIndex = characterIndex;
  selectCanReturn = true;
  screen = Screen::CaveGrid;
  overlay = kOverlayNone;
  cancelAction();
  endLevelUp();
}

void confirmSelect() {
  characterIndex = pickIndex;
  pendingCharacter = !saveCharacter(characterIndex);
  screen = Screen::Play;
  cancelAction();
  // First boot still asks for the time. Changing climber goes straight back
  // to play.
  if (!selectCanReturn && needClock) {
    openClock();
  } else {
    overlay = kOverlayNone;
  }
}

void leaveSelect() {
  screen = Screen::Play;
  overlay = nav.caveBack;
}

Scene buildScene(uint32_t now) {
  Scene scene = {};
  scene.screen = screen;
  if (screen != Screen::Play) {
    // The first boot's cave comes before any climber, so before the pet.
    int stage = selectCanReturn ? pet.growth.stage : 0;
    scene.cave = {pickIndex, ((now / 420) % 2) == 1, selectCanReturn, held.part == HeldPart::Cave ? held.cave : CaveButton::None, stage};
    return scene;
  }
  PlayScene &play = scene.play;
  play.who = characterIndex;
  // Staged first, so what sits by the head can make room for it.
  play.gear = gearFor(characterIndex, shownStage(pet.growth.stage, now));
  if (overlay == kOverlayNone) {
    stageClimber(play, characterIndex, pet.happiness, now, tired(pet.energy));
  } else {
    // Sheets only use the backdrop. Settle the action without posing hidden sprites.
    settleAction(characterIndex,now);
    int mood = gAct == kActIdle || gAct == kActPet ? moodFromHappiness(pet.happiness) : kMoodHappy;
    play.backdrop = kCharacters[characterIndex].backgrounds[mood];
  }
  stagePresence(play, now);
  play.levelUp = levelUpAt(now);
  // The level-up banner covers the gauge's corner, and a tired climber's
  // bubble can reach it, so both wait for the banner to go.
  if (overlay == kOverlayNone && !play.levelUp.on) {
    play.energy = {true, pet.energy.level};
    if (tired(pet.energy)) {
      stageTired(play, now);
    }
  }
  if (held.part == HeldPart::Pet) {
    play.pop = popOver(play.actor, kPopHearts, 0, 1);
  } else if (popStart.kind != kPopNone && now - popAt < kPopMs) {
    play.pop = popStart;
    play.pop.y -= popRise(now - popAt);
  }
  if (undoOpen(now)) {
    uint32_t left = kUndoMs - (now - undoSince);
    play.undo = {true, (int)((kUndoLineW * left + kUndoMs - 1) / kUndoMs), held.part == HeldPart::Undo};
  }
  // Read the power controller at most once a second, never on every animation frame.
  static uint32_t batteryAt = 0;
  static int battery = -1;
  if (overlay == kOverlayNone && (!batteryAt || now-batteryAt >= 1000)) {
    batteryAt = now;
    battery = M5.Power.getBatteryLevel();
  }
  play.status = {pet.happiness, clockMonth, clockDay, clockHour, clockMinute, battery};
  BarButton pressed = held.part == HeldPart::Bar ? held.bar : BarButton::None;
  play.buttons = {overlay, pressed};
  play.overlay.kind = overlay;
  play.overlay.pressed = held.part == HeldPart::Menu || held.part == HeldPart::Clock ? held.index : NoKey;
  When when = {clockYear, clockMonth, clockDay, clockHour, clockMinute};
  play.revision = nav.revision;
  if (restOverlay(overlay)) {
    play.overlay.seconds = restMode.seconds;
    play.overlay.quiet = restMode.page == RestPage::Quiet;
    if (restMode.page == RestPage::Stick) {
      play.overlay.stick = {restMode.markerX(), restMode.ledge,
                            restMode.motion == RestBreak::Jump ? restMode.flight : 0, restMode.motion};
    }
  } else if (overlay == kTraining) play.overlay.seconds = workout.seconds;
  if (overlay == kOverlayNone && !play.call.on) {
    Shortcuts &a = play.shortcuts;
    a.pressed = held.part == HeldPart::Menu ? held.index : NoKey;
    a.receipt = play.undo.on && !nav.corrected && now - undoSince < 3000 && openEntries(history);
    a.rest = play.undo.on && !nav.corrected && openEntries(history) &&
             entryKind(openItem(openEntries(history)-1)) == LogKind::Attempt;
    a.split = a.receipt && nav.autoSplit;
    a.session = true;
    a.entries = sessionCount();
    a.attempts = pet.progress.attempts;
    a.sends = pet.progress.sends;
    static int week, retry;
    static uint8_t last;
    if (shortcutsDirty) {
      week = weekClimbCount(history,pet.progress.ymd).count;
      retry = retryIndex();
      last = kGradeUnset;
      for (int i=history.climbCount-1; i>=0; --i) {
        if (!isActivity(history.climbs[i])) {
          last = history.climbs[i];
          break;
        }
      }
      shortcutsDirty = false;
    }
    a.week = week;
    a.lastClimb = a.attempts || a.sends ? last : kGradeUnset;
    a.startDay = openEntries(history) ? ymdSince2020(history.sessions[history.open].start) : 0;
    if (play.levelUp.on) {
      a.receipt = false;
    } else if (a.receipt) {
      a.item = openItem(openEntries(history)-1);
      a.points = pet.happiness - undoTo.happiness;
      a.energy = pet.energy.level - undoTo.energy.level;
      play.energy.on = false;
    }
    if (options.retry) {
      int index = retry;
      a.retry = index >= 0;
      if (a.retry) {
        a.retryItem = history.climbs[index];
        a.previous = index < history.climbCount - openEntries(history);
      }
    }
    // Keep the sleep marks clear of the two columns of shortcuts.
    if (play.zzz.on && play.undo.on && play.zzz.x + 28 > kUndoRect.x) play.zzz.x = kUndoRect.x-32;
    if (play.zzz.on && a.retry && play.zzz.x < 154) play.zzz.x = 158;
    if (play.bubble.on && play.bubble.y < 128) {
      if (a.rest || (a.retry && play.bubble.x < 154) || (play.undo.on && play.bubble.x + kBubbleW > 224))
        play.bubble.y = 128;
    }
    if (a.rest && play.bubble.on)
      play.bubble.x = std::min(play.bubble.x, kRestShortcut.x - kBubbleW - 8);
  } else if (overlay == kOverlayClock) {
    play.overlay.clock = {when, nav.field, needClock};
  } else if (overlay == kOverlayStats) {
    play.overlay.stats = {currentStatsBoard()};
  } else if (overlay == kOverlayGame) {
    play.overlay.game = gameSheet(game, characterIndex, now, play.gear);
  }
  return scene;
}

// How far the board leans toward its left edge (below 0) or its right edge,
// in thousandths of g.
int tiltMg() {
  float x = 0;
  float y = 0;
  float z = 0;
  // getAccel reports false when no new sample came in, yet still gives the last one.
  M5.Imu.getAccel(&x, &y, &z);
  // The MPU6886 reads the push that holds the board up, and M5Unified keeps its
  // axes on a Core2, so leaning toward the left edge reads x above 0.
  return (int)lroundf(-x * 1000.0f);
}

void paint(uint32_t now) {
  tracePaintStart();
  if (screen == Screen::Play && !clockDraft() && !savePending()) {
    pullRtc(now);
  }
  if (savePending() && overlay != kSaveError && !nav.reviewing) {
    nav.errorBack = overlay;
    overlay = kSaveError;
    held = {};
  }
  if (now - undoSince >= kUndoMs) {
    closeUndo();
  }
  if (now - popAt >= kPopMs) {
    popStart = {};
  }
  expireLevelUp(now);
  if (screen == Screen::Play && overlay == kOverlayGame) {
    bool wasOver = game.over;
    stepGame(game, now, tiltMg());
    if (wasOver != game.over) ++nav.revision;
  }
  // Static: a Damage is 2 KB, and the ESP32 Arduino loop task has an 8 KB stack.
  static Damage damage;
  Scene next = buildScene(now);
  sceneDamage(shown, next, damage);
  showScene(canvas, next, damage);
  shown = next;
  tracePaintEnd();
}

Presence presence = Presence::Awake;
// The last time a finger other than a resting thumb was down or a round of
// Catch was in play, or the board woke. A round is played by tilting, so it
// counts as a touch.
uint32_t touchedAt = 0;
// The touch interrupt ended the last light sleep. The finger may have lifted
// before the first read of the touch chip after the wake.
bool wokeByTouch = false;
// A finger in use has stayed down since the touch that woke the board. A
// finger that lands before then is part of that touch, so it presses nothing.
bool wakeTouchDown = false;
// The backlight level last set.
uint8_t light = kLightDay;
// When the call started, the next note of its tune, the motor's level, and
// the speaker volume to put back after the tune.
uint32_t callAt = 0;
int callNote = kCallNotes;
uint8_t buzz = 0;
uint8_t volumeBefore = 0;
// Reading the RTC is an I2C transfer, so an awake board looks for a due call
// twice a second.
uint32_t callCheckedAt = 0;
const uint32_t kCallCheckMs = 500;

bool fingerLanded() {
  for (int i = 0; i < M5.Touch.getCount(); ++i) {
    if (M5.Touch.getDetail(i).wasPressed()) {
      return true;
    }
  }
  return false;
}

bool fingerDown() {
  for (int i = 0; i < M5.Touch.getCount(); ++i) {
    if (M5.Touch.getDetail(i).isPressed()) {
      return true;
    }
  }
  return false;
}

// A thumb holding the board rests on the bezel below the glass. Once it has
// been down a hold it presses nothing, and it is not using the board. Timed
// from touch-down, because a thumb that shifts more than 8 px turns into a
// flick, which never reports a hold.
bool restingThumb(const m5::Touch_Class::touch_detail_t &t, uint32_t now) {
  return t.base_y >= kScreenH && now - t.base_msec >= kHoldMs;
}

bool fingerInUse(uint32_t now) {
  for (int i = 0; i < M5.Touch.getCount(); ++i) {
    const auto &t = M5.Touch.getDetail(i);
    if (t.isPressed() && !restingThumb(t, now)) {
      return true;
    }
  }
  return false;
}

bool roundInPlay() {
  return screen == Screen::Play && ((restOverlay(overlay) && restMode.running()) ||
         (overlay == kTraining && workout.active() && !workout.paused));
}

// The hour the scene shows. While the clock sheet is open its hour is being
// edited, so the scene keeps the hour from before it opened.
int sceneHour() {
  return clockDraft() ? clockSnapHour : clockHour;
}

bool nightScene() {
  return nightHour(sceneHour());
}

void sleepAtHome(PlayScene &scene, uint32_t now) {
  const Character &who = kCharacters[scene.who];
  const ArtFrame &frame = clipFrame(kSleeping[scene.who], now);
  int breath = (int)((now / kBreathMs) % 2);
  scene.actor = placeActor(frame, who.homeX, who.homeFeet - breath, false, false);
  scene.shadow = shadowAt(who.homeX, kSceneTop + who.homeFeet - kSpriteH + frame.opaqueBottom, breath, 0);
  scene.heart = {};
  // The Zzz rises beside the head, clear of any gear the climber wears.
  int zzzX = scene.actor.x + frame.headX + 6;
  Rect gear = gearRect(scene.actor, scene.gear);
  if (!rectEmpty(gear)) {
    zzzX = std::max(zzzX, gear.x + gear.w + 1);
  }
  scene.zzz = {true, zzzX, scene.actor.y + frame.headY - 2, (int)((now / 120) % 6)};
}

// The climber stands at home and waves in bursts under a bubble with a mark.
// The bubble keeps to the resting pose's head, so it bobs with the hop
// instead of jumping between the poses' heads, and it steps past any gear
// that would reach it, hopping or not.
void callAtHome(PlayScene &scene, uint32_t now) {
  const Character &who = kCharacters[scene.who];
  uint32_t into = now - callAt;
  bool waving = into % kWaveEveryMs < kWaveMs;
  bool up = waving && (into / kWaveStepMs) % 2 == 1;
  const ArtFrame &frame = clipFrame(!waving ? who.happy : up ? who.sendCheer : who.happyHop, now);
  int lift = up ? kWaveHop : 0;
  scene.actor = placeActor(frame, who.homeX, who.homeFeet - lift, false, false);
  scene.shadow = shadowAt(who.homeX, kSceneTop + who.homeFeet - kSpriteH + frame.opaqueBottom, lift, 0);
  scene.heart = {};
  scene.rain = {};
  scene.zzz = {};
  const ArtFrame &rest = clipFrame(who.happy, 0);
  int headX = who.homeX - kSpriteW / 2 + rest.headX;
  int headY = kSceneTop + who.homeFeet - kSpriteH + rest.headY;
  int x = headX + 10 - kCallBubbleTipX;
  int y = headY - 6 - kCallBubbleTipY;
  Rect gear = gearRect(placeActor(rest, who.homeX, who.homeFeet, false, false), scene.gear);
  Rect reach = {x, y - kCallBubbleBob, kCallBubbleW, kCallBubbleH + kCallBubbleBob};
  if (!rectEmpty(clipRect(reach, {gear.x, gear.y - kWaveHop, gear.w, gear.h + kWaveHop}))) {
    x = gear.x + gear.w + 1;
  }
  scene.call = {true, x, y - (up ? kCallBubbleBob : 0)};
}

// Night, the headlamp and the call change the climber stageClimber placed,
// so this runs right after it wherever the climber is staged.
void stagePresence(PlayScene &scene, uint32_t now) {
  if (nightScene()) {
    scene.backdrop = kNightPlaces[scene.who];
    scene.ambience = {};
    // A climber that levels up stays awake under the banner.
    if ((gAct == kActIdle || gAct == kActRest) && !levelingUp(now)) {
      sleepAtHome(scene, now);
    }
  }
  if (nightHour(sceneHour()) && (gAct == kActTry || gAct == kActClimb)) {
    scene.lamp = {true};
  }
  if (presence == Presence::Calling) {
    callAtHome(scene, now);
  }
}

// Today and the second of the day by the RTC, or false when it cannot be
// trusted. The clock fields can hold the clock sheet's edits, so this reads
// the RTC itself.
bool rtcClock(int &today, long &second) {
  m5::rtc_datetime_t dt = M5.Rtc.getDateTime();
  if (!rtcTrusted(dt)) {
    return false;
  }
  today = packYmd(dt.date.year, dt.date.month, dt.date.date);
  second = dt.time.hours * 3600L + dt.time.minutes * 60L + dt.time.seconds;
  return true;
}

// Rest counts as a log. The pet's day can be older than today, or later, and
// the next clock read moves a later day onto today with its log.
bool callOwed(int today) {
  bool logged = pet.progress.ymd >= today && pet.progress.protectedDay;
  return !logged && world.lastCallYmd != today;
}

// A sheet touched in the last minute holds the call until it closes. The
// minute is the dimming's.
bool draftOpen() {
  return clockDraft() || overlay == kTraining || overlay == kOverlayGrade || overlay == kVisit ||
         overlay == kChangeActivity || overlay == kRemove || overlay == kEndSession;
}

bool callDue(uint32_t now) {
  if (roundInPlay()) return false;
  if (!options.reminder || savePending() || screen != Screen::Play || presence == Presence::Calling) {
    return false;
  }
  if (draftOpen()) return false;
  if (overlay != kOverlayNone && now - touchedAt < kDimAfterMs) {
    return false;
  }
  int today;
  long second;
  return rtcClock(today, second) && callHour((int)(second / 3600)) && callOwed(today);
}

// The ESP32's sleep timer runs on an RC clock that can drift several percent,
// so a long wait stops a sixteenth short, which covers 6% slow, and the board
// wakes at most an hour on to read the RTC again.
const long kTimerCapS = 3600;

// Until the next 19:00 that could bring a call: today's if the call is still
// owed, else tomorrow's. The RTC can reach 19:00 after callDue() read it, so a
// call owed now wakes the board in a second.
uint64_t callTimerUs() {
  int today;
  long second;
  if (!options.reminder || savePending() || draftOpen() || screen != Screen::Play || !rtcClock(today, second)) {
    return M5.Power.sleep_no_timer;
  }
  bool owed = callOwed(today);
  long left = kCallFrom * 3600L - second;
  if (owed && callHour((int)(second / 3600))) {
    left = 1;
  } else if (left <= 0 || !owed) {
    left += 86400L;
  }
  long wait = left <= 10 ? left : left - left / 16 - 1;
  return (uint64_t)(wait < kTimerCapS ? wait : kTimerCapS) * 1000000ULL;
}

void setBuzz(uint8_t level) {
  if (level != buzz) {
    buzz = level;
    M5.Power.setVibration(level);
  }
}

// Run independently of the game, input and frame rate. Only release the
// vibration motor here if this timer took ownership of it.
void stepRestMode(uint32_t now) {
  static bool pulsing = false;
  if (restOverlay(overlay) && restMode.running() && ((int32_t)(now-nextFrameAt) >= 0 ||
                        now-restMode.startAt >= uint32_t(restMode.total)*1000)) {
    RestPage before = restMode.page;
    int seconds = restMode.seconds;
    if (restMode.tick(now)) {
      // Stick It and the countdown track their own moving regions.
      // The footer changes when a new game/extension becomes available.
      if (before != restMode.page || before == RestPage::Recall || before == RestPage::Pairs ||
          (seconds > 10 && restMode.seconds <= 10) || (seconds > 570 && restMode.seconds <= 570))
        ++nav.revision;
    }
    if (before != restMode.page) {
      // A finger on a game must lift before it can operate the new footer.
      held = {};
      ownerId = kNoOwner;
      wakeTouchDown = fingerDown();
      if (restMode.page == RestPage::Done) {
        overlay = kRestMode;
        touchedAt = nextFrameAt = now;
        pulsing = true;
      }
    }
  }
  if (pulsing) {
    uint32_t elapsed = now-restMode.phaseAt;
    pulsing = overlay == kRestMode && restMode.page == RestPage::Done && elapsed < 600;
    setBuzz(pulsing ? buzzAt(elapsed) : 0);
  }
}

// Keep the tones short, and shut off the amplifier once its buffers drain.
void stepTraining(uint32_t now) {
  static bool sounding = false;
  static uint32_t vibrationAt = 0;
  static int vibrationMs = 0;
  static uint32_t toneAt = 0;
  static uint8_t previousVolume = 0;
  if (vibrationMs) {
    uint32_t elapsed = now-vibrationAt;
    if (overlay != kTraining || workout.paused || elapsed >= uint32_t(vibrationMs)) {
      vibrationMs = 0;
      setBuzz(0);
    } else if (vibrationMs == 600) setBuzz(buzzAt(elapsed));
  }
  if (sounding && now-toneAt >= 350) {
    M5.Speaker.end();
    M5.Speaker.setVolume(previousVolume);
    sounding = false;
  }
  if (overlay != kTraining) return;
  WorkoutPage before = workout.page;
  int warmStage = workout.warmStage();
  bool manual = trainingCue;
  trainingCue = false;
  if (!workout.tick(now) && !manual) return;
  nextFrameAt = now;
  bool transition = before != workout.page || manual || warmStage != workout.warmStage();
  if (transition) ++nav.revision;
  if (transition && (workout.circuit() || workout.page == WorkoutPage::Done)) {
    // Never release a held SKIP onto SEND or PAUSE onto a new footer.
    held = {};
    ownerId = kNoOwner;
    touchedAt = now;
  }
  bool countIn = (before == WorkoutPage::Ready || before == WorkoutPage::Recovery ||
    (before == WorkoutPage::Rest && workout.protocol == Protocol::Hangs)) && workout.seconds <= 3;
  bool resting = workout.page == WorkoutPage::Rest || workout.page == WorkoutPage::Recovery;
  if (transition && workout.vibrate) {
    vibrationMs = workout.page == WorkoutPage::Done ? 600 : resting ? 240 : 100;
    vibrationAt = now;
    setBuzz(kBuzzLevel);
  }
  if (!options.sound || (!transition && !countIn)) return;
  if (!sounding) previousVolume = M5.Speaker.getVolume();
  M5.Speaker.setVolume(kCallVolume);
  int hz = !transition ? 660 : workout.page == WorkoutPage::Done ? 1320 :
           resting ? 440 : 990;
  M5.Speaker.tone(hz,!transition ? 60 : workout.page == WorkoutPage::Done ? 240 : 140,0,true);
  toneAt = now;
  sounding = true;
}

void endTune() {
  callNote = kCallNotes;
  M5.Speaker.end();
  M5.Speaker.setVolume(volumeBefore);
}

void stepCall(uint32_t now) {
  uint32_t into = now - callAt;
  while (callNote < kCallNotes && into >= kCallTune[callNote].at) {
    M5.Speaker.tone(kCallTune[callNote].hz, kCallTune[callNote].ms, 0, true);
    callNote++;
  }
  if (options.sound && callNote == kCallNotes && into >= kTuneMs && M5.Speaker.isRunning()) {
    endTune();
  }
  setBuzz(buzzAt(into));
}

// A call closes whatever sheet was left open and lights the screen. Its
// start and its end change the scene, so each makes a frame due at once.
void startCall(uint32_t now) {
  if (clockDraft()) restoreClock();
  overlay = kOverlayNone;
  nav.editing = false;
  cancelAction();
  world.lastCallYmd = readRtc();
  remember();
  // Only a sleeping display has its backlight off.
  bool dark = light == 0;
  presence = Presence::Calling;
  callAt = now;
  touchedAt = now;
  // Silent reminders only animate and vibrate. Leave the speaker untouched.
  callNote = options.sound ? 0 : kCallNotes;
  if (options.sound) {
    volumeBefore = M5.Speaker.getVolume();
    M5.Speaker.setVolume(kCallVolume);
  }
  stepCall(now);
  if (dark) {
    wakeScreen(now);
  } else {
    nextFrameAt = now;
    setLight(lightFor(presence, nightScene()));
  }
  traceLine("call");
}

void endCall(uint32_t now) {
  if (options.sound && (callNote < kCallNotes || M5.Speaker.isRunning())) {
    endTune();
  }
  setBuzz(0);
  presence = Presence::Awake;
  nextFrameAt = now;
}

void setLight(uint8_t level) {
  if (level != light) {
    light = level;
    M5.Display.setBrightness(level);
  }
}

// The panel wakes dark and lights only once a fresh frame is on it, so the
// frame from before the sleep never flashes.
void wakeScreen(uint32_t now) {
  M5.Display.setBrightness(0);
  light = 0;
  M5.Display.wakeup();
  // The ILI9342C takes commands only 5 ms after sleep-out, while the backlight is still off.
  delay(5);
  shown = {};
  paint(now);
  nextFrameAt = now + 33;
  setLight(lightFor(presence, nightScene()));
}

// Seconds since 1970-01-01. Two readings are the wall time a sleep took.
int64_t rtcUnix(const m5::rtc_datetime_t &dt) {
  return (int64_t)daysFromCivil(dt.date.year, dt.date.month, dt.date.date) * 86400 + dt.time.hours * 3600 + dt.time.minutes * 60 +
         dt.time.seconds;
}

void sleepNow() {
  uint32_t before = millis();
  m5::rtc_datetime_t rtcBefore = M5.Rtc.getDateTime();
  uint64_t us = std::min(callTimerUs(),restSleepUs(before));

  M5.Display.sleep();
  light = 0;
  M5.Power.lightSleep(us, true);
  uint32_t advanced = millis() - before;
  m5::rtc_datetime_t rtcAfter = M5.Rtc.getDateTime();
  int rtcSec = 0;
  if (rtcTrusted(rtcBefore) && rtcTrusted(rtcAfter)) {
    int64_t delta = rtcUnix(rtcAfter) - rtcUnix(rtcBefore);
    if (delta > 0 && delta < 86400) {
      rtcSec = (int)delta;
    }
  }
  // M5Unified wakes on the touch interrupt by ext0, as the Core2's GPIO39 is
  // an RTC pin, or by GPIO wakeup on a pin that is not. The single cause
  // reads as the timer when the touch and the timer wake the board together.
  uint32_t causes = esp_sleep_get_wakeup_causes();
  uint32_t requestedMs = us == M5.Power.sleep_no_timer ? 0 : (uint32_t)(us / 1000ULL);
  creditRestSleep(advanced, requestedMs, rtcSec, (causes & (1u << ESP_SLEEP_WAKEUP_TIMER)) != 0);
  wokeByTouch = causes & ((1u << ESP_SLEEP_WAKEUP_EXT0) | (1u << ESP_SLEEP_WAKEUP_GPIO));
  // M5.update() skips the touch chip within TOUCH_MIN_UPDATE_MSEC of its last
  // read, which came before the sleep, and would miss the touch that woke it.
  delay(m5::Touch_Class::TOUCH_MIN_UPDATE_MSEC + 1);
}

// Every change of presence happens here. Returns false when the touch woke
// the board, since that touch presses nothing, not even when held. The touch
// that ends a call presses as usual, since the call lit the screen.
bool stepPresence(uint32_t now) {
  bool landed = fingerLanded();
  bool touching = landed || fingerInUse(now);
  if (touching || roundInPlay()) {
    touchedAt = now;
  }
  wakeTouchDown = wakeTouchDown && touching;
  if (presence == Presence::Asleep) {
    if (restTimer.pulsing && !landed && !wokeByTouch) return false;
    // The date may have turned while the board slept.
    if (screen == Screen::Play && !clockDraft() && !savePending()) {
      readRtc();
    }
    if (landed || wokeByTouch) {
      wokeByTouch = false;
      wakeTouchDown = touching;
      presence = Presence::Awake;
      touchedAt = now;
      ownerId = kNoOwner;
      held = {};
      wakeScreen(now);
      return false;
    }
    if (callDue(now)) {
      startCall(now);
      return false;
    }
    return true;
  }
  if (presence == Presence::Calling) {
    if (!landed && now - callAt < kCallMs) {
      stepCall(now);
      return true;
    }
    endCall(now);
  }
  uint32_t idle = now - touchedAt;
  // Light sleep first waits for every finger to lift, and a tap in that wait
  // could not wake the board, so the board stays dim under a resting thumb.
  bool outdoor = history.open < history.count && (history.sessions[history.open].mark & kHistOutdoor);
  bool sleepy = idle >= (outdoor ? kCragSleepAfterMs : kSleepAfterMs) && !fingerDown();
  presence = sleepy ? Presence::Asleep : idle >= kDimAfterMs ? Presence::Dim : Presence::Awake;
  // A due call comes before sleep, and never under a finger in use or before
  // the release of the press it made.
  if (!touching && !holding(held) && (presence == Presence::Asleep || now - callCheckedAt >= kCallCheckMs)) {
    callCheckedAt = now;
    if (callDue(now)) {
      startCall(now);
      return true;
    }
  }
  if (presence == Presence::Asleep) {
    return true;
  }
  setLight(lightFor(presence, nightScene()));
  return true;
}

// setup() runs once, when the Core2 powers on or resets.
void setup() {
  historyClear(history);
  historyClear(undoHistory);
  M5.begin();
  M5.Display.setTextWrap(false);
  M5.Touch.setHoldThresh(1500);

  canvas.setColorDepth(16);
  canvas.setPsram(true);
  if (!canvas.createSprite(kScreenW, kScreenH)) {
    canvas.setPsram(false);
    if (!canvas.createSprite(kScreenW, kScreenH)) {
      M5.Display.setFont(&PressStart2P);
      M5.Display.setTextColor(kPaper);
      M5.Display.drawString("Not enough RAM for the screen.", 8, 104);
      M5.Display.drawString("Set Tools > PSRAM to Enabled.", 8, 124);
      traceBoot(nullptr);
      return;
    }
  }
  canvas.setTextWrap(false);
  traceBoot(canvas.getBuffer());

  int saved = loadCharacter();
  bool chosen = saved >= 0 && saved < kCharacterCount;
  if (chosen) {
    characterIndex = saved;
    pickIndex = saved;
  } else {
    screen = Screen::CaveGrid;
    pickIndex = 0;
  }
  loadPet(pet, world);
  loadOptions();
  savedPreset = loadWorkoutPreset();
  static_cast<WorkoutPreset &>(workout) = savedPreset;
#ifdef ARDUINO_ARCH_ESP32
  // Power-on/reset only. Light sleep, reminders and the climber menu bypass this.
  startup::play(canvas, saved, options.sound);
  M5.update();
  wakeTouchDown = fingerDown();
#endif
  // The welcome leaves the choice to the player. Roll the pet forward
  // only after a real climber has been chosen.
  if (!clockOk()) {
    needClock = true;
  } else if (chosen) {
    rollToToday(pet, todayYmd());
    remember();
  }
  // First boot: choose a climber, then set the clock if it is not set.
  // A saved climber skips the cave. A valid clock skips the time screen.
  // Holding later opens the cave again and returns straight to play.
  if (screen == Screen::Play && needClock) {
    openClock();
  }
  paint(millis());
  nextFrameAt = millis() + 33;
  touchedAt = millis();
}

// loop() runs over and over for as long as the board is on.
bool handleTouch(uint32_t now) {
  if (wakeTouchDown) {
    return false;
  }
  const m5::Touch_Class::touch_detail_t *pressed = nullptr;
  const m5::Touch_Class::touch_detail_t *owner = nullptr;
  for (int i = 0; i < M5.Touch.getCount(); ++i) {
    const auto &t = M5.Touch.getDetail(i);
    if (t.wasPressed()) {
      pressed = &t;
    } else if (t.isPressed() && t.id == ownerId) {
      owner = &t;
    }
  }
  // The newest press owns the touch. A finger that was already down does nothing more, even when it lifts.
  if (pressed) {
    Held was = held;
    ownerId = pressed->id;
    held = heldAt(pressed->x, pressed->y);
    // Timing follows touch-down, even when the player holds the button.
    if (held.part == HeldPart::Menu && held.index == JumpKey) {
      restMode.jump(now);
      held = {};
      return true;
    }
    // A second tap on SEND must not immediately commit the last grade.
    if (overlay == kOverlayGrade && nav.guardRepeat && held.index == KeepGradeKey &&
        now - nav.gradeOpened < 240) held = {};
    // The right button changes from START to SEND, and from SEND to
    // SKIP REST or LOG WORKOUT. Require a fresh tap after each change.
    if (overlay == kTraining && workout.circuit() &&
        (held.index == SendKey || held.index == SkipRestKey || held.index == LogWorkoutKey) &&
        now - workout.phaseStart < 180) held = {};
    nav.guardRepeat = false;
    dragScroll = false;
    dragX = pressed->x;
    dragY = pressed->y;
    dragOverlay = overlay;
    traceTouchDown(*pressed, held);
    clockRepeatAt = now + kClockRepeatDelayMs;
    return !sameHeld(held, was);
  }
  // getDetail(i) can repeat a finger still down in place of one that just lifted, so a missing owner has lifted.
  if (!owner) {
    if (ownerId == kNoOwner) {
      return false;
    }
    ownerId = kNoOwner;
    traceTouchUp(held);
    if (!holding(held)) {
      return false;
    }
    Held was = held;
    held = {};
    if (!was.repeating) {
      // Press feedback and clock edits have their own damage. Other menu
      // actions can replace the contents of a page without changing its kind.
      if (was.part == HeldPart::Menu && overlay != kOverlayClock) ++nav.revision;
      release(was);
    }
    return true;
  }
  bool acted = false;
  if (overlay == dragOverlay && listPages() > 1 && dragY >= 44 && dragY < 190) {
    int dx = abs(owner->x-dragX), dy = owner->y-dragY;
    if (!dragScroll && abs(dy) >= 30 && abs(dy) > dx) {
      changePage(dy < 0 ? 1 : -1);
      ++nav.revision;
      dragScroll = true;
      held = {};
      return true;
    }
    if (dragScroll) return false;
  }
  if (holding(held) && !sameHeld(heldAt(owner->x, owner->y), held)) {
    held = {};
    acted = true;
  }
  bool onBezel = owner->base_y >= kScreenH;
  if (holding(held) && restingThumb(*owner, now)) {
    held = {};
    acted = true;
  } else if (!onBezel && owner->base_y < kButtonY && (held.part == HeldPart::Pet || held.part == HeldPart::None) && owner->wasHold() && screen == Screen::Play && overlay == kOverlayNone) {
    held = {};
    openCave();
    acted = true;
  }
  bool adjustWorkout = overlay == kTraining && held.part == HeldPart::Menu && workoutStepper(held.index);
  if ((int32_t)(now - clockRepeatAt) >= 0 &&
      (adjustWorkout || (held.part == HeldPart::Clock && isStepper(held.clock)))) {
    if (adjustWorkout) {
      trainingAction(held.index,now);
      ++nav.revision;
      // At the limit the stepper disappears. Disarm this finger immediately.
      if (!sameHeld(heldAt(owner->x,owner->y),held)) held = {};
    } else applyClock(held.clock);
    held.repeating = holding(held);
    clockRepeatAt = now + kClockRepeatMs;
    acted = true;
  }
  return acted;
}

void loop() {
  traceLoop();
  if (!canvas.getBuffer()) {
    delay(1000);
    return;
  }
  M5.update();
  stepRest(millis());
  stepRestMode(millis());
  stepTraining(millis());
  bool changed = stepPresence(millis()) && handleTouch(millis());
  if (presence == Presence::Asleep) {
    if (restTimer.pulsing) delay(1);
    else sleepNow();
    return;
  }
  uint32_t now = millis();
  if (!changed && (int32_t)(now - nextFrameAt) < 0) {
    delay(1);
    return;
  }
  nextFrameAt = now + 33;
  paint(now);
}
