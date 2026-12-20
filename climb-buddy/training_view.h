#pragma once

// The menu frame and all touch targets are shared with the other sheets.
inline void drawTraining(M5Canvas &c) {
  const Workout &w = workout;
  WorkoutPage page = w.page;
  bool choose = page == WorkoutPage::Choose, setup = page == WorkoutPage::Setup;
  bool done = page == WorkoutPage::Done, rest = page == WorkoutPage::Rest;
  bool ready = page == WorkoutPage::Ready;
  char line[40], clock[12];
  auto mid = [&](const char *text, int y, int scale, uint16_t color) {
    drawCenteredText(c,0,y,320,scale*7,text,scale,color);
  };
  if (page == WorkoutPage::Records) {
    drawPx(c,21,19,"WORKOUTS",2,kName);
    if (!history.workouts.count) {
      menuIcon(c,139,56,Book,4);
      mid("NO WORKOUTS YET",119,1,kGood);
      mid("FINISH ONE AND TAP LOG WORKOUT",147,1,kPaper);
    } else {
      snprintf(line,sizeof(line),"%d / %d",nav.page+1,listPages());
      drawRightText(c,298,19,14,line,1,kPaper);
    }
    return;
  }
  if (page == WorkoutPage::Detail) {
    const WorkoutRecord &r = history.workouts.rows[nav.workoutRow];
    drawPx(c,21,19,protocolTitles[(int)r.protocol],2,kName);
    snprintf(line,sizeof(line),"%d / %u",nav.workoutRow+1,unsigned(history.workouts.count));
    drawRightText(c,298,19,14,line,1,kPaper);
    int year,month,day;
    unpackYmd(ymdSince2020(r.day),year,month,day);
    formatWhenFull(line,sizeof(line),year,month,day,r.minute/60,r.minute%60);
    mid(line,53,1,kPaper);
    workoutTime(clock,sizeof(clock),r.seconds);
    mid(clock,77,3,kGood);
    if (r.protocol == Protocol::FourByFour) {
      snprintf(line,sizeof(line),"%d SENT   %d TRIED",r.sends(),16-r.sends());
      mid(line,115,1,kPaper);
      for (int i=0; i<16; ++i) {
        bool sent = r.sentMask & (1u<<i);
        int x = 20 + i*17 + i/4*4;
        c.fillRect(x,131,14,16,sent ? kGood : kBlueText);
        drawCenteredText(c,x,131,14,16,sent ? "S" : "A",1,kInk);
      }
    } else if (r.protocol == Protocol::Arc) {
      mid("CONTINUOUS EASY CLIMB",126,1,kPaper);
    } else {
      snprintf(line,sizeof(line),"%d SET%s X %d HANG%s",r.sets,r.sets==1?"":"S",r.reps,r.reps==1?"":"S");
      mid(line,120,1,kPaper);
      mid(r.protocol == Protocol::Hangs ? "10S HANG" : "7S HANG / 3S OFF",139,1,kBlueText);
    }
    if (r.rest && (r.sets > 1 || r.protocol == Protocol::Hangs)) {
      snprintf(line,sizeof(line),"REST %d:%02d",r.rest/60,r.rest%60);
      mid(line,161,1,kName);
    }
    return;
  }
  bool sets = page == WorkoutPage::Sets;
  drawPx(c,21,19,choose ? "TRAINING" : sets ? "SETS" : protocolTitles[(int)w.protocol],2,kName);
  if (!choose && !setup && !sets && (!w.circuit() || w.paused)) {
    const char *tag = w.paused ? "PAUSED" : done ? "COMPLETE" : options.sound ? "SOUND ON" : "SILENT";
    drawRightText(c,298,19,14,tag,1,kPaper);
  }
  if (choose) return;
  if (sets) {
    mid("SETS",54,1,kBlueText);
    snprintf(line,sizeof(line),"%d",w.sets);
    mid(line,71,2,kPaper);
    mid("BETWEEN SETS",105,1,kBlueText);
    workoutTime(clock,sizeof(clock),w.recovery);
    mid(clock,123,2,kPaper);
    workoutTime(clock,sizeof(clock),w.totalSeconds());
    snprintf(line,sizeof(line),"%d HANGS   %s TOTAL",w.sets*w.reps(),clock);
    mid(line,160,1,kGood);
    return;
  }
  bool recovery = page == WorkoutPage::Recovery;
  workoutTime(clock,sizeof(clock),done ? w.totalSeconds() : setup ? w.duration() : w.seconds);
  if (setup) {
    const char *detail = "";
    const char *tip = "WARM UP FIRST";
    switch (w.protocol) {
      case Protocol::Repeaters:
        snprintf(line,sizeof(line),"%d REP%s   7S HANG / 3S OFF",w.reps(),w.reps()==1?"":"S");
        detail = line;
        tip = "TIME PER SET / WARM UP FIRST";
        break;
      case Protocol::FourByFour:
        detail = "4 CLIMBS PER SET / 4 SETS";
        tip = "SAVES UNGRADED CLIMBS";
        break;
      case Protocol::Hangs:
        detail = "6 X 10S HANG / 2 MIN REST";
        tip = "HANGBOARD / WARM UP FIRST";
        break;
      case Protocol::WarmUp:
        detail = "MOVE / TRAVERSE / CLIMB";
        tip = "START EASY AND BUILD UP";
        break;
      case Protocol::Arc:
        detail = "CLIMB CONTINUOUSLY";
        tip = "KEEP THE EFFORT EASY";
        break;
    }
    mid(detail,56,1,kPaper);
    mid(w.circuit() ? "BETWEEN SETS" : "DURATION",79,1,kBlueText);
    mid(clock,99,3,kGood);
    mid(tip,143,1,kName);
    mid(w.circuit() ? "ADD GRADES IN SESSION" : "5 SEC TO GET READY",162,1,kPaper);
    return;
  }
  if (w.circuit() && !rest) {
    // One row per set. Letters keep attempts and sends distinct in dim light.
    for (int i=0; i<16; ++i) {
      int x = 25 + (i%4)*31, y = 54 + (i/4)*29;
      bool next = i == w.climbs;
      uint16_t fill = i < w.climbs ? (w.sent[i] ? kGood : kBlueText) :
                      next ? kName : scale565(kPaper,1,4);
      c.fillRect(x,y,26,23,fill);
      if (i <= w.climbs)
        drawCenteredText(c,x,y,26,23,next ? ">" : w.sent[i] ? "S" : "A",2,kInk);
    }
    auto side = [&](const char *text,int y,int scale,uint16_t color) {
      drawCenteredText(c,150,y,152,7*scale,text,scale,color);
    };
    snprintf(line,sizeof(line),"SET %d/4",w.climbs/4+1);
    side(w.paused ? "PAUSED" : done ? "COMPLETE" : line,59,2,kName);
    snprintf(line,sizeof(line),"CLIMB %d/4",w.climbs%4+1);
    side(done ? "16 CLIMBS" : line,88,2,kPaper);
    snprintf(line,sizeof(line),"%d SENT   %d TRIED",w.sends,w.climbs-w.sends);
    side(line,120,1,kGood);
    side(done ? "CLIMBS SAVED" : w.paused ? "LOGS ARE KEPT" : "TAP A RESULT",147,1,kPaper);
    return;
  }
  if (done) {
    menuIcon(c,144,53,Star,3);
    if (w.warmUp()) {
      mid("WARM-UP DONE",97,2,kGood);
      mid(clock,130,1,kPaper);
      mid("LOG ONE WARM-UP?",156,1,kName);
      return;
    }
    mid("WORKOUT DONE",97,2,kGood);
    if (w.protocol == Protocol::Arc) snprintf(line,sizeof(line),"%s EASY CLIMBING",clock);
    else {
      int count = w.reps() * (w.protocol == Protocol::Repeaters ? w.sets : 1);
      snprintf(line,sizeof(line),"%d HANG%s   %s",count,count==1?"":"S",clock);
    }
    mid(line,131,1,kPaper);
    mid("LOG AS ONE TRAINING ACTIVITY?",156,1,kName);
    return;
  }
  const char *cue = ready ? "GET READY" : recovery ? "RECOVER" : rest ? "REST" :
                    w.protocol == Protocol::Arc ? "CLIMB EASY" : "HANG";
  int stage = 0;
  if (w.warmStage() >= 0) {
    stage = w.warmStage();
    const char *steps[] = {"MOVE", "TRAVERSE", "CLIMB EASY"};
    cue = steps[stage];
  }
  uint16_t color = w.paused || ready ? kName : (rest || recovery) ? kBlueText : kGood;
  mid(cue,54,3,color);
  mid(clock,89,5,kPaper);
  c.fillRect(32,137,256,8,scale565(kPaper,1,4));
  c.fillRect(32,137,256*w.seconds/w.phaseSeconds,8,color);
  if (w.paused) snprintf(line,sizeof(line),w.circuit() ? "STOP KEEPS LOGGED CLIMBS" : "STOP WITHOUT LOGGING?");
  else if (w.warmUp()) {
    const char *tips[] = {"1/3   GENTLE MOVEMENT", "2/3   STAY LOW AND EASY", "3/3   EASY ROUTES"};
    snprintf(line,sizeof(line),"%s",ready ? "THREE EASY STAGES" : tips[stage]);
  }
  else if (recovery) snprintf(line,sizeof(line),"NEXT SET %d/%d",w.set+1,w.sets);
  else if (w.protocol == Protocol::Repeaters && w.sets > 1)
    snprintf(line,sizeof(line),"SET %d/%d   REP %d/%d",w.set,w.sets,w.rep,w.reps());
  else if (w.circuit()) snprintf(line,sizeof(line),"%d/16 CLIMBS   NEXT SET %d/4",w.climbs,w.climbs/4+1);
  else if (w.protocol == Protocol::Arc) snprintf(line,sizeof(line),"STEADY LOW EFFORT");
  else snprintf(line,sizeof(line),"REP %d/%d   %s",w.rep,w.reps(),
                w.protocol == Protocol::Hangs ? "10S ON / 2M OFF" : "7S ON / 3S OFF");
  mid(line,161,1,color);
}
