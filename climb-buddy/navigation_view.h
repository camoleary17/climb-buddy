#pragma once

// Pixel icons share the game's palette and its unfiltered sprite scale.
enum Icon { Bolt, Book, Bars, Cog, Star, Flag, Heart };
inline void menuIcon(M5Canvas &c, int x, int y, Icon id, int scale = 2) {
  static const uint16_t masks[][11] = {
    {14,28,56,112,255,510,28,56,112,224,128},
    {510,1023,1023,1023,771,1023,771,1023,799,1023,510},
    {7,7,7,119,119,119,1911,1911,1911,1911,1911},
    {112,886,1022,2047,1823,1807,1823,2047,1022,886,112},
    {32,112,112,2047,1022,508,248,508,476,774,0},
    {1022,1023,1022,1020,1022,512,512,512,512,512,512},
    {910,2047,2047,2047,2047,1022,508,248,112,32,0}
  };
  for (int j = 0; j < 11; j++) for (int i = 0; i < 11; i++) {
    if (!(masks[id][j] & (1024 >> i))) continue;
    uint16_t color = id == Heart ? rgb565(255,98,112) : id == Cog ? kBlueText :
      id == Book ? kPaper : id == Bars && i < 7 ? (i < 4 ? kGood : kBlueText) : kName;
    c.fillRect(x+i*scale, y+j*scale, scale, scale, color);
  }
}

inline void entryIdentity(uint8_t item, int pos, char *line, size_t size) {
  const char *scale = isActivity(item) ? "" : climbIsRope(item) ? " ROPE" : " BOULDER";
  snprintf(line, size, "#%d%s", pos+1, scale);
}

inline void itemGrade(uint8_t item, char *buf, size_t len) {
  if (isActivity(item)) buf[0] = 0;
  else if (climbSkipped(item)) snprintf(buf, len, "NO GRADE");
  else gradeName(climbIsRope(item), climbIndex(item), buf, len);
}

inline void shortDate(int ymd, char *text, size_t size) {
  int year, month, day;
  unpackYmd(ymd,year,month,day);
  snprintf(text,size,"%s %d",monthName(month),day);
}

void drawShortcuts(M5Canvas &c, const PlayScene &s) {
  const Shortcuts &a = s.shortcuts;
  char buf[32], grade[12];
  if (a.receipt && meetsClip(c,{4,22,200,46})) {
    itemGrade(a.item, grade, sizeof(grade));
    drawFill(c, s.who, 4, 22, 200, 46, kBtnSlice, false);
    drawFrame(c, s.who, false, 4, 22, 200, 46);
    snprintf(buf, sizeof(buf), "%s%s%s SAVED", grade, grade[0] ? " " : "", entryNames[(int)entryKind(a.item)]);
    drawPx(c,16,33,buf,1,kGood);
    if (a.split) snprintf(buf,sizeof(buf),"255 FULL / NEW SESSION");
    else snprintf(buf,sizeof(buf),"+%d HAPPY  %+d ENERGY",a.points,a.energy);
    drawPx(c,16,48,buf,1,kPaper);
  }
  if (a.session && s.energy.on && !a.receipt && meetsClip(c,{4,24,200,32})) {
    c.fillRectAlpha(138,24,66,14,170,kInk);
    snprintf(buf,sizeof(buf),"WEEK %d/%d",a.week,kWeekClimbDays);
    drawPx(c,139,27,buf,1,kPaper);
    grade[0] = 0;
    if (a.lastClimb != kGradeUnset && !climbSkipped(a.lastClimb))
      itemGrade(a.lastClimb,grade,sizeof(grade));
    snprintf(buf,sizeof(buf),"%d ATT %d SEND%s%s",a.attempts,a.sends,grade[0]?" ":"",grade);
    c.fillRectAlpha(4,40,200,16,170,kInk);
    drawPx(c,8,44,buf,1,kPaper);
  }
  if (a.rest && meetsClip(c,kRestShortcut)) {
    const Rect &r = kRestShortcut;
    drawRockButton(c,s.who,r.x,r.y,r.w,r.h,"BREAK TIMER",a.pressed == RestModeKey,kGood);
  }
  if (a.retry && meetsClip(c,kRetryShortcut)) {
    itemGrade(a.retryItem,grade,sizeof(grade));
    snprintf(buf,sizeof(buf),"RETRY %s",grade);
    const Rect &r = kRetryShortcut;
    bool pressed = a.pressed == RetryKey;
    if (a.previous) {
      drawFill(c,s.who,r.x,r.y,r.w,r.h,kBtnSlice,pressed);
      drawFrame(c,s.who,false,r.x,r.y,r.w,r.h);
      drawCenteredText(c,r.x,r.y+11+pressed,r.w,7,buf,1,kName);
      drawCenteredText(c,r.x,r.y+24+pressed,r.w,7,"PREV SESSION",1,kPaper);
    } else drawRockButton(c,s.who,r.x,r.y,r.w,r.h,buf,pressed,kName);
  }
  if (a.session && meetsClip(c,kSessionShortcut)) {
    const Rect &r = kSessionShortcut;
    bool pressed = a.pressed == SessionKey;
    if (!a.startDay) {
      drawRockButton(c,s.who,r.x,r.y,r.w,r.h,"SESSION >",pressed);
    } else {
      drawFill(c,s.who,r.x,r.y,r.w,r.h,kBtnSlice,pressed);
      drawFrame(c,s.who,false,r.x,r.y,r.w,r.h);
      snprintf(buf,sizeof(buf),"SESSION %d",a.entries);
      drawCenteredText(c,r.x,r.y+11+pressed,r.w,7,buf,1,kPaper);
      shortDate(a.startDay,buf,sizeof(buf));
      drawCenteredText(c,r.x,r.y+24+pressed,r.w,7,buf,1,kName);
    }
  }
}

const char *const protocolTitles[] = {"REPEATERS","4X4","10S HANGS","ARC","WARM-UP"};
inline void workoutTime(char *text, size_t size, uint32_t seconds) {
  if (seconds >= 3600)
    snprintf(text,size,"%u:%02u:%02u",unsigned(seconds/3600),unsigned(seconds/60%60),unsigned(seconds%60));
  else snprintf(text,size,"%u:%02u",unsigned(seconds/60),unsigned(seconds%60));
}

inline const char *keyText(int key) {
  switch (key) {
    case BackKey:
      if (overlay == kOverlayGrade || clockDraft() || overlay == kVisit || overlay == kChangeActivity || overlay == kRemove) return "< CANCEL";
      return overlay == kEndSession ? "< KEEP OPEN" : "< BACK";
    case HomeKey: return "HOME";
    case ReopenKey: return "REOPEN";
    case MoveKey: return "MOVE & SAVE";
    case KeepDatesKey: return "KEEP DATES";
    case ContinueKey: return "CONTINUE";
    case NewSessionKey: return "NEW SESSION";
    case RollbackKey: return "REVERT";
    case ReviewKey: return "VIEW LOG";
    case FindKey: return "FILTER";
    case ClearFilterKey: return "SHOW ALL";
    case RetrySaveKey: return "RETRY SAVE";
    case LimitsKey: return "LIMITS";
    case UndoKey: return "UNDO";
    case HistoryKey: return "HISTORY";
    case SessionKey: return "SESSION";
    case ActivitiesKey: return "ACTIVITIES";
    case StatsKey: return "PROGRESS";
    case ClimberKey: return "CLIMBER";
    case MoreKey: return "MORE";
    case ClockKey: return "CLOCK";
    case SettingsKey: return "SETTINGS";
    case HelpKey: return "HELP";
    case RestModeKey: return "REST MODE";
    case StartKey: return "START";
    case QuickLogKey: return "QUICK LOG";
    case WorkoutLogKey: return "HISTORY";
    case UsePlanKey: return "USE PLAN";
    case VibrateKey: return workout.vibrate ? "BUZZ ON" : "BUZZ OFF";
    case FewerKey: case LessRecoveryKey: return "-";
    case MoreSetsKey: case MoreRecoveryKey: return "+";
    case StatsPageKey: return nav.statsPage ? "RECORD" : "PYRAMID";
    case ExportKey: return "EXPORT";
    case PlaceKey: return history.sessions[history.open].mark & kHistOutdoor ? "CRAG" : "GYM";
    case LogWorkoutKey: return workout.warmUp() ? "LOG WARM-UP" : "LOG WORKOUT";
    case ShorterKey: return "-";
    case LongerKey: return "+";
    case PauseKey: return workout.paused ? "RESUME" : "PAUSE";
    case StopWorkoutKey: return "STOP";
    case SkipRestKey: return "SKIP REST";
    case EntriesKey: return overlay == kOverlayDetail ? "EDIT LOG" : "VIEW / EDIT";
    case EndKey: return "END SESSION";
    case FinishKey: return "SAVE & END";
    case RemoveKey: case DeleteKey: return "DELETE";
    case EditKey: return isActivity(openItem(nav.entry)) ? "CHANGE TYPE" : "EDIT CLIMB";
    case PrevKey: return overlay == kOverlayGrade ? "<" : listPage() ? "< PREV" : "< LAST";
    case NextKey: return overlay == kOverlayGrade ? ">" : overlay != kHelp && listPage()+1 == listPages() ? "FIRST >" : "NEXT >";
    case SaveKey: return "SAVE";
    case MinusKey: return "-";
    case PlusKey: return "+";
    case AttemptKey: return "ATTEMPT";
    case SendKey: return "SEND";
    case BoulderKey: return "BOULDER";
    case RopeKey: return "ROPE";
    default: return "";
  }
}

inline void menuButton(M5Canvas &c, const MenuButton &btn) {
  const Rect &r = btn.box;
  int k = btn.key, i = k - RowKey;
  bool step = k == MinusKey || k == PlusKey || workoutStepper(k);
  bool down = (held.part == HeldPart::Menu && held.index == k) ||
              (step && held.part == HeldPart::Clock && held.index == k);
  bool selected = (overlay == kActivities && nav.restHint && k == ActivityKey+3) ||
    (overlay == kChangeActivity && k >= ActivityKey && k < RowKey && openItem(nav.entry) == 40+k-ActivityKey) ||
    (overlay == kOverlayGrade && ((k == AttemptKey && !gradeSend) || (k == SendKey && gradeSend))) ||
    (k == BoulderKey && !gradeRope) || (k == RopeKey && gradeRope) ||
    (k >= FieldKey && k < OptionKey && k-FieldKey == (int)nav.field);
  int x = r.x, y = r.y + (down ? 1 : 0);
  drawFill(c,characterIndex,x,r.y,r.w,r.h,kBtnSlice,down);
  if (selected && !down) c.fillRect(x+6,y+6,r.w-12,r.h-12,rgb565(104,60,29));
  drawFrame(c,characterIndex,false,x,r.y,r.w,r.h);
  char line[32] = {};
  auto center = [&](const char *s,int top,uint16_t col) { drawCenteredText(c,x,top,r.w,7,s,1,col); };
  if (k == SetsKey) {
    snprintf(line,sizeof(line),"SETS %d >",workout.sets);
    center(line,y+18,kName);
    return;
  }
  if (k >= RepeatersKey && k <= ArcKey) {
    int index = k-RepeatersKey;
    const char *hints[] = {"7 ON / 3 OFF","4 SETS OF 4","6 HANGS","EASY CLIMB"};
    // A miniature timeline for each kind of work.
    int n = index == 0 ? 6 : index == 1 ? 4 : index == 2 ? 6 : 1;
    for (int j=0; j<n; ++j) {
      int width = 84/n;
      int left = x+28+j*width;
      c.fillRect(left,y+12,width-1,6,scale565(kPaper,1,3));
      if (index == 1) {
        for (int a=0; a<4; ++a) c.fillRect(left+4*a,y+12,3,6,kName);
      } else c.fillRect(left,y+12,index==0 ? 10 : index==2 ? 4 : 83,6,index==2?kBlueText:kGood);
    }
    center(protocolTitles[index],y+26,kPaper);
    center(hints[index],y+41,kName);
    return;
  }
  if ((overlay == kOverlayLog || overlay == kMore) && y < 190) {
    Icon icon = Bolt;
    uint16_t accent = kName;
    switch (k) {
      case ActivitiesKey: snprintf(line,sizeof(line),"+%d/%d",pet.progress.gained,kDailyCap); break;
      case SessionKey: icon = Book; accent = kBlueText; snprintf(line,sizeof(line),"%d %s",sessionCount(),sessionCount()==1?"ENTRY":"ENTRIES"); break;
      case StatsKey: icon = Bars; accent = kGood; snprintf(line,sizeof(line),"%d DAY%s",pet.stats.streak,pet.stats.streak==1?"":"S"); break;
      case MoreKey: icon = Cog; snprintf(line,sizeof(line),"SETTINGS"); break;
      case ClockKey: icon = Book; snprintf(line,sizeof(line),"%d:%02d %s",hourTo12(clockHour),clockMinute,hourIsPm(clockHour)?"PM":"AM"); break;
      case RestModeKey: icon = Star; snprintf(line,sizeof(line),"TIMER+GAMES"); break;
      case SettingsKey: icon = Cog; accent = kBlueText; snprintf(line,sizeof(line),"SHORTCUTS"); break;
      case HelpKey: icon = Flag; accent = kGood; snprintf(line,sizeof(line),"QUICK TIPS"); break;
    }
    menuIcon(c,x+12,y+19,icon);
    drawCenteredText(c,x+36,y+19,98,7,keyText(k),1,down?kName:kPaper);
    drawCenteredText(c,x+36,y+35,98,7,line,1,accent);
    return;
  }
  if (overlay == kActivities && k == RestModeKey) {
    center("BREAK TIMER",y+13,kPaper);
    center("TIMER + GAMES",y+36,kGood);
    return;
  }
  if (k == PlaceKey) {
    center(keyText(k),y+10,kName);
    center(history.sessions[history.open].mark & kHistOutdoor ? "SLEEP 5M" : "SLEEP 90S",y+25,kPaper);
    return;
  }
  if (k >= ActivityKey && k < RowKey) {
    int n = k-ActivityKey;
    if (overlay == kChangeActivity) {
      center(activityNames[n],y+18,kPaper);
      center(selected ? "CURRENT" : "SET TYPE",y+36,selected ? kName : kGood);
      return;
    }
    LogKind kind = (LogKind)((int)LogKind::WarmUp+n);
    int gain = std::min(logGain(kind),std::min(kDailyCap-pet.progress.gained,100-pet.happiness));
    int delta = std::max(-pet.energy.level,std::min(100-pet.energy.level,energyChange(kind)));
    center(n == 3 ? "LOG REST" : n == 0 ? "WARM-UP >" : "TRAINING >",y+13,kPaper);
    menuIcon(c,x+18,y+34,Heart,1);
    menuIcon(c,x+72,y+33,Bolt,1);
    snprintf(line,sizeof(line),"+%d",gain);
    drawPx(c,x+35,y+36,line,1,kName);
    snprintf(line,sizeof(line),"%+d",delta);
    drawPx(c,x+88,y+36,line,1,delta<0?kWarn:kGood);
    return;
  }
  if (i >= 0 && i < 3) {
    if (overlay == kTraining) {
      const auto &record = history.workouts.rows[nav.page*3+i];
      drawPx(c,28,y+10,protocolTitles[(int)record.protocol],1,kName);
      workoutTime(line,sizeof(line),record.seconds);
      drawRightText(c,278,y+10,7,line,1,kPaper);
      shortDate(ymdSince2020(record.day),line,sizeof(line));
      drawPx(c,28,y+23,line,1,kPaper);
      if (record.protocol == Protocol::FourByFour) snprintf(line,sizeof(line),"%d/16 SENT",record.sends());
      else if (record.protocol == Protocol::Arc) snprintf(line,sizeof(line),"EASY CLIMB");
      else snprintf(line,sizeof(line),"%d X %d HANG%s",record.sets,record.reps,record.reps==1?"":"S");
      drawRightText(c,278,y+23,7,line,1,kGood);
      drawPx(c,285,y+17,">",1,kPaper);
    } else if (overlay == kOverlayDetail) {
      uint8_t v = breakdown.items[nav.page*3+i];
      itemGrade(v,line,sizeof(line));
      if (climbSkipped(v)) snprintf(line,sizeof(line),"%s UNGRADED",climbIsRope(v)?"ROPE":"BLDR");
      drawPx(c,28,y+17,entryNames[(int)entryKind(v)],1,climbIsSend(v)?kGood:kPaper);
      drawPx(c,110,y+17,line,1,kName);
      snprintf(line,sizeof(line),"x%d >",breakdown.counts[v]);
      drawRightText(c,292,y,41,line,1,kBlueText);
    } else if (overlay == kEntries) {
      int pos = entryAtRow(nav.entriesPage*3+i);
      uint8_t v = openItem(pos);
      itemGrade(v,line,sizeof(line));
      drawPx(c,29,y+23,entryNames[(int)entryKind(v)],1,kPaper);
      drawPx(c,125,y+23,line,1,kName);
      entryIdentity(v,pos,line,sizeof(line));
      drawPx(c,29,y+10,line,1,kBlueText);
      if (pos >= history.journal.first) {
        shortDate(ymdSince2020(history.activityDates[pos]),line,sizeof(line));
        drawPx(c,146,y+10,line,1,kPaper);
      }
      drawPx(c,233,y+17,pos<history.journal.first?"VIEW >":"EDIT >",1,kBlueText);
    } else {
      HistoryLine row = {};
      int idx = historySessionAt(history,nav.historyPage*3+i);
      fillHistoryRow(row,history,idx);
      const HistSession &s = history.sessions[idx];
      drawPx(c,28,y+17,row.date,1,row.now?kGood:kName);
      snprintf(line,sizeof(line),"%d %s  %d SENT",s.attempts,s.attempts==1?"TRY":"TRIES",s.sends);
      drawPx(c,116,y+10,line,1,kPaper);
      snprintf(line,sizeof(line),"%d LOG%s  %s",s.kept,s.kept==1?"":"S",row.best);
      drawPx(c,116,y+24,line,1,kName);
      drawPx(c,285,y+17,">",1,kPaper);
    }
    return;
  }
  if (k >= OptionKey && k < ActivityKey) {
    const char *labels[] = {"REPEAT ATTEMPT","7 PM REMINDER","SOUND"};
    bool values[] = {options.retry,options.reminder,options.sound};
    drawPx(c,30,y+17,labels[k-OptionKey],1,kPaper);
    bool on = values[k-OptionKey];
    drawRightText(c,289,y,42,on?"[ ON ]":"[ OFF ]",1,on?kGood:kWarn);
    return;
  }
  if (k >= FieldKey && k < OptionKey) {
    const ClockStepper &stepper = kClockSteppers[k-FieldKey];
    switch (stepper.field) {
      case ClockField::Hour: snprintf(line,sizeof(line),"%d",hourTo12(clockHour)); break;
      case ClockField::Minute: snprintf(line,sizeof(line),"%02d",clockMinute); break;
      case ClockField::AmPm: snprintf(line,sizeof(line),"%s",hourIsPm(clockHour)?"PM":"AM"); break;
      case ClockField::Month: snprintf(line,sizeof(line),"%s",monthName(clockMonth)); break;
      case ClockField::Day: snprintf(line,sizeof(line),"%d",clockDay); break;
      case ClockField::Year: snprintf(line,sizeof(line),"%d",clockYear); break;
    }
    center(stepper.label,y+10,kPaper);
    center(line,y+24,selected?kName:kPaper);
    if (selected) c.fillRect(x+30,y+32,33,2,kName);
    return;
  }
  if (k == KeepGradeKey) {
    if (nav.editing) itemGrade(openItem(nav.entry),line,sizeof(line));
    else gradeName(gradeRope,lastGrade(gradeRope),line,sizeof(line));
    center(nav.editing ? "KEEP" : "USE LAST",y+12,kName);
    center(line,y+26,kPaper);
    return;
  }
  if (k == UngradedKey) {
    center("UNGRADED",y+18,kPaper);
    return;
  }
  bool arrow = overlay == kOverlayGrade && (k == NextKey || k == PrevKey);
  bool decision = k == DeleteKey || k == SaveKey || k == ContinueKey;
  int scale = (step || arrow || decision) ? 2 : 1;
  uint16_t col = down || selected || step || arrow ? kName : kPaper;
  if (k == MoveKey || k == EndKey || k == DeleteKey || k == RemoveKey || k == StopWorkoutKey) col = kWarn;
  if (k == LogWorkoutKey || (overlay == kTraining && k == SendKey)) col = kGood;
  if (overlay == kTraining && k == AttemptKey) col = kBlueText;
  if (k == StartKey || k == FinishKey || k == KeepDatesKey || k == SaveKey) col = kGood;
  const char *label = keyText(k);
  if (k >= GradeKey) {
    int grade = nav.page*gradesPerPage(gradeRope)+k-GradeKey;
    gradeName(gradeRope,grade,line,sizeof(line));
    label = line;
    scale = 2;
  } else if (selected) {
    c.fillRect(x+20,y+31,r.w-40,2,kName);
  }
  drawCenteredText(c,x,y,r.w,r.h,label,scale,col);
}

#include "training_view.h"
#include "rest_view.h"

void drawNavigation(M5Canvas &c, const PlayScene &s) {
  if (restOverlay(overlay)) {
    drawRest(c,s);
    return;
  }
  c.fillScreen(kInk);
  c.pushImage(0,8,kBgW,kBgH,s.backdrop);
  drawPanel(c,s.who,5,3,310,187);
  c.fillRect(14,12,292,169,scale565(themeFill(s.who),2,3));
  char title[28] = {}, extra[32] = {}, buf[42] = {};
  const char *name = title;
  uint16_t accent = kName;
  auto mid = [&](const char *str,int y,uint16_t color,int scale=1) {
    drawCenteredText(c,0,y,320,7*scale,str,scale,color);
  };
  switch (overlay) {
    case kTraining:
      drawTraining(c);
      break;
    case kSaveError:
      name = "NOT SAVED";
      mid("STORAGE WRITE FAILED",53,kWarn);
      mid(pendingCharacter ? "CLIMBER" : nav.saveReason,76,kPaper,2);
      mid("CHANGE KEPT IN MEMORY",104,kPaper);
      mid("KEEP POWER ON AND RETRY",127,kName);
      mid(pendingOptions ? "REVERT CANCELS THIS SETTING" : "VIEW LOG IS READ ONLY",153,kPaper);
      break;
    case kVisit: {
      name = "NEXT VISIT?";
      char date[12], grade[12] = {};
      shortDate(ymdSince2020(history.sessions[history.open].start),date,sizeof(date));
      snprintf(buf,sizeof(buf),"OPEN SINCE %s   %d LOG%s",date,openEntries(history),openEntries(history)==1?"":"S");
      mid(buf,54,kPaper);
      if ((nav.proposed == LogKind::Attempt || nav.proposed == LogKind::Send) && pendingGrade != kGradeSkip)
        gradeName(gradeRope,pendingGrade,grade,sizeof(grade));
      snprintf(buf,sizeof(buf),"%s%s%s",entryNames[(int)nav.proposed],grade[0]?" ":"",grade);
      mid(buf,77,kName,2);
      mid("WHERE SHOULD THIS LOG GO?",111,kPaper);
      break;
    }
    case kMoveDates: {
      name = "MOVE DATES?";
      int from = pet.progress.ymd, to = packYmd(clockYear,clockMonth,clockDay);
      snprintf(buf,sizeof(buf),"%04d-%02d-%02d  >  %04d-%02d-%02d",
        from/10000,from/100%100,from%100,clockYear,clockMonth,clockDay);
      mid(buf,55,kPaper);
      int days = daysBetween(from,to), n = openEntries(history)-history.journal.first;
      snprintf(buf,sizeof(buf),"%+d DAY%s",days,abs(days)==1?"":"S");
      mid(buf,76,kWarn,2);
      snprintf(buf,sizeof(buf),"SHIFT %d OPEN LOG%s OR KEEP DATES?",n,n==1?"":"S");
      mid(buf,110,kPaper);
      break;
    }
    case kLimits:
      name = "HISTORY";
      snprintf(extra,sizeof(extra),"%d/%d BYTES",historyUsed(history),kHistBytes);
      mid("UP TO 30 SESSIONS",51,kName);
      mid("OLDEST SESSIONS DROP WHEN FULL",71,kPaper);
      snprintf(buf,sizeof(buf),"OPEN SESSION  %d/255",openEntries(history));
      mid(buf,91,kName);
      mid("LOG 256 STARTS A NEW SESSION",111,kPaper);
      mid("EXPORT VIA USB AT 115200 BAUD",134,kGood);
      if (nav.exported < 0) mid(nav.exported == -1 ? "OPEN SERIAL MONITOR FIRST" : "WRITE FAILED / TRY AGAIN",155,kWarn);
      else {
        snprintf(buf,sizeof(buf),"SENT %d SESSION%s / %d CLIMB%s",history.count,history.count==1?"":"S",
                 nav.exported,nav.exported==1?"":"S");
        mid(buf,155,kGood);
      }
      break;
    case kOverlayLog:
    case kMore:
      name = overlay == kMore ? "MORE" : "MENU";
      snprintf(extra,sizeof(extra),"%s",kSelectNames[s.who]);
      break;
    case kChangeActivity:
      name = "CHANGE TYPE";
      snprintf(extra,sizeof(extra),"ENTRY #%d",nav.entry+1);
      break;
    case kActivities:
      if (nav.restHint) {
        name = "NEED A REST?";
        mid("BREAK TIMER STARTS A COUNTDOWN",60,kPaper);
        mid("LOG REST RESTORES ENERGY",82,kGood);
        break;
      }
      name = "ACTIVITIES";
      snprintf(extra,sizeof(extra),"TODAY +%d/%d",pet.progress.gained,kDailyCap);
      accent = pet.progress.gained == kDailyCap ? kName : kPaper;
      break;
    case kOverlaySummary: {
      name = "SESSION";
      if (!(nav.corrected && undoSaved)) {
        if (openEntries(history)) {
          const HistSession &run = history.sessions[history.open];
          shortDate(ymdSince2020(run.start),buf,sizeof(buf));
          drawPx(c,20,35,"IN PROGRESS",1,kGood);
          drawRightText(c,205,33,10,buf,1,kPaper);
          if (run.mark & kHistMinuteValid) {
            int elapsed = daysBetween(ymdSince2020(run.start),pet.progress.ymd)*1440 +
                          clockHour*60+clockMinute-(run.mark & kHistMinuteMask);
            elapsed = std::max(0,elapsed);
            snprintf(buf,sizeof(buf),"%d:%02d",elapsed/60,elapsed%60);
            drawRightText(c,205,18,10,buf,1,kName);
          }
        } else snprintf(extra,sizeof(extra),"%s",sessionCount()?"IN PROGRESS":"NO ENTRIES");
      }
      accent = kGood;
      const Session &a = pet.session;
      const int values[] = {a.attempts,a.sends,a.warm,a.train,a.endure,a.rest};
      for (int i=0; i<6; ++i) {
        int x = 24+(i%2)*150, y = i<2 ? 54 : 84+((i-2)/2)*18;
        drawPx(c,x,y,i==0?"ATTEMPTS":i==1?"SENDS":activityNames[i-2],1,kPaper);
        snprintf(buf,sizeof(buf),"%d",values[i]);
        drawRightText(c,x+122,y-4,15,buf,i<2&&values[i]<100?2:1,i==0?kBlueText:i==1?kGood:kName);
      }
      if (!sessionCount()) mid("LOG A CLIMB OR ACTIVITY",144,kName);
      break;
    }
    case kEndSession:
      name = "END SESSION?";
      snprintf(buf,sizeof(buf),"%d ENTR%s",sessionCount(),sessionCount()==1?"Y":"IES");
      mid(buf,55,kName,2);
      snprintf(buf,sizeof(buf),"%d ATTEMPT%s  %d SEND%s",pet.session.attempts,
               pet.session.attempts==1?"":"S",pet.session.sends,pet.session.sends==1?"":"S");
      mid(buf,84,kPaper);
      if (openEntries(history) > history.journal.first) {
        mid("REOPEN FROM HISTORY TO EDIT",113,kGood);
        mid("NEXT LOG LOCKS THIS SESSION",141,kWarn);
      } else mid("OLDER COUNTS ARE READ ONLY",126,kWarn);
      break;
    case kOverlayGrade:
      if (!nav.editing && lastGrade(gradeRope)==kGradeUnset) {
        drawCenteredText(c,216,205,100,7,"USE LAST",1,kBlueText);
        drawCenteredText(c,216,219,100,7,"NONE",1,kPaper);
      }
      snprintf(buf,sizeof(buf),"%d / %d",nav.page+1,listPages());
      drawCenteredText(c,117,11,86,15,buf,1,kName);
      drawCenteredText(c,117,29,86,14,nav.editing?"TAP TO SET":"TAP TO LOG",1,kPaper);
      break;
    case kEntries:
    case kOverlayHistory: {
      drawPx(c,20,22,overlay == kEntries ? (nav.filter < 0 ? "ENTRIES" : "MATCHES") : nav.reviewing ? "READ ONLY" : "HISTORY",1,kName);
      int n = overlay == kEntries ? visibleEntries() : historyRows(history), first = listPage()*3;
      if (n) {
        if (overlay == kEntries && nav.filter < 0)
          snprintf(buf,sizeof(buf),"#%d-#%d",n-first,std::max(1,n-first-2));
        else if (overlay == kEntries) snprintf(buf,sizeof(buf),"PAGE %d/%d",listPage()+1,listPages());
        else snprintf(buf,sizeof(buf),"%d-%d OF %d",first+1,std::min(n,first+3),n);
        drawRightText(c,201,17,17,buf,1,kPaper);
      }
      else {
        menuIcon(c,142,64,Book,3);
        mid("NO SESSIONS YET",116,kName);
        mid("LOG A CLIMB OR ACTIVITY TO START.",142,kPaper);
      }
      break;
    }
    case kOverlayDetail: {
      const HistSession &run = history.sessions[detailSession];
      int y,m,d;
      unpackYmd(ymdSince2020(run.start),y,m,d);
      snprintf(title,sizeof(title),"%s %d",monthName(m),d);
      if (run.extra) {
        unpackYmd(ymdSince2020(run.start+run.extra),y,m,d);
        snprintf(extra,sizeof(extra),"TO %s %d",monthName(m),d);
      } else snprintf(extra,sizeof(extra),"%d LOG%s",run.kept,run.kept==1?"":"S");
      drawPx(c,21,14,title,1,kName);
      drawPx(c,85,14,extra,1,kPaper);
      title[0] = 0;
      snprintf(buf,sizeof(buf),"PAGE %d/%d",nav.page+1,listPages());
      drawPx(c,21,30,buf,1,kBlueText);
      if (canFilter()) {
        drawPx(c,113,30,"TAP TO FIND",1,kGood);
        break;
      }
      if (nav.reviewing) drawRightText(c,295,23,14,"READ ONLY",1,kWarn);
      for (int i=0; i<6 && nav.page*6+i<breakdown.size; ++i) {
        uint8_t v = breakdown.items[nav.page*6+i];
        int top = 54 + i*20;
        drawPx(c,25,top,entryNames[(int)entryKind(v)],1,entryKind(v)==LogKind::Send?kGood:kPaper);
        itemGrade(v,buf,sizeof(buf));
        if (climbSkipped(v)) snprintf(buf,sizeof(buf),"%s UNGRADED",climbIsRope(v)?"ROPE":"BLDR");
        drawPx(c,125,top,buf,1,kName);
        snprintf(buf,sizeof(buf),"x%d",breakdown.counts[v]);
        drawRightText(c,291,top,7,buf,1,kPaper);
      }
      break;
    }
    case kEdit:
    case kRemove: {
      uint8_t item = openItem(nav.entry);
      name = overlay == kEdit ? "EDIT ENTRY" : "DELETE?";
      entryIdentity(item,nav.entry,extra,sizeof(extra));
      mid(entryNames[(int)entryKind(item)],60,kPaper,2);
      itemGrade(item,buf,sizeof(buf));
      mid(buf,90,kName);
      if (nav.entry >= history.journal.first) {
        shortDate(ymdSince2020(history.activityDates[nav.entry]),buf,sizeof(buf));
        mid(buf,107,kBlueText);
      }
      if (overlay == kRemove) mid("REMOVE FROM THIS SESSION?",129,kPaper);
      else if (nav.entry < history.journal.first) mid("OLDER ENTRY / READ ONLY",139,kName);
      break;
    }
    case kSettings: name = "SETTINGS"; break;
    case kOverlayClock:
      name = "CLOCK";
      snprintf(extra,sizeof(extra),"%s",needClock?"SET DATE & TIME":"DATE / TIME");
      if (needClock) drawPx(c,18,212,"PICK FIELD THEN - / +",1,kPaper);
      break;
    case kOverlayStats:
      name = "PROGRESS";
      drawStatsBoard(c,s.who,s.overlay.stats.board);
      break;
    case kHelp: {
      const char *tips[][3] = {
        {"SESSION","REOPEN VIA HISTORY UNTIL","THE NEXT LOG LOCKS IT."},
        {"RETRY","RETRY LOGS YOUR LAST GRADE.","ATTEMPT LETS YOU PICK A GRADE."},
        {"REST","LOG REST GIVES UP TO 60 ENERGY.","2 REST DAYS PROTECTED PER WEEK."},
        {"BREAKS","TIMER + GAMES DO NOT LOG REST.","ATTEMPT BUZZES AFTER 3 MIN."},
        {"HAPPINESS","EARN UP TO 100 HAPPY PER DAY.","LOGS STILL COUNT AT THE LIMIT."}
      };
      name = "HELP";
      snprintf(extra,sizeof(extra),"%d OF 5",nav.tip+1);
      menuIcon(c,144,54,Book,3);
      for (int i=0;i<3;++i) mid(tips[nav.tip][i],100+23*i,i?kPaper:kName);
      break;
    }
  }
  if (name[0]) {
    drawPx(c,21,19,name,2,kName);
    if (extra[0]) drawRightText(c,298,19,14,extra,1,accent);
    if (overlay != kOverlaySummary) c.drawFastHLine(18,41,284,themeFill(s.who));
  }
  ControlList buttons;
  menuControls(buttons);
  for (int i = 0; i < buttons.count; ++i) {
    if (meetsClip(c,buttons.buttons[i].box)) menuButton(c,buttons.buttons[i]);
  }
}
