#pragma once

RestBreak restMode;
int restBack = kOverlayNone;

inline void restControls(ControlList &c) {
  const RestBreak &r = restMode;
  int games = r.seconds > 10 ? GamesKey : NoKey;
  int more = r.seconds <= 570 ? LongerKey : NoKey;
  switch (r.page) {
    case RestPage::Setup:
      c.add(BackKey,{4,2,78,42});
      c.footer(r.duration > 30 ? ShorterKey : NoKey,StartKey,r.duration < 600 ? LongerKey : NoKey);
      break;
    case RestPage::Done:
      c.footer(LongerKey,NoKey,EndRestKey);
      break;
    case RestPage::Quiet:
      c.footer(games,more,EndRestKey);
      break;
    case RestPage::Games:
      for (int i=0; i<4; ++i) c.add(RecallKey+i,tileBox(i));
      c.footer(QuietKey,more,EndRestKey);
      break;
    case RestPage::Recall:
      for (int i=0; i<6; ++i) c.add(RestCellKey+i,{10+i%3*101,54+i/3*67,97,62});
      c.footer(games,r.cue == RestBreak::Correct ? NoKey : ReplayKey,QuietKey);
      break;
    case RestPage::Pairs:
      for (int i=0; i<8; ++i) c.add(RestCellKey+i,{10+i%4*76,54+i/4*67,72,62});
      c.footer(games,more,QuietKey);
      break;
    case RestPage::Stick:
      c.add(JumpKey,{8,146,304,46});
      c.footer(games,JumpKey,QuietKey);
      break;
    case RestPage::CatchIntro:
    case RestPage::Catch:
      c.footer(games,QuietKey,(r.page == RestPage::CatchIntro || game.over) && games ? StartKey : NoKey);
      break;
  }
}

inline void restAction(int key, uint32_t now) {
  RestBreak &r = restMode;
  if (key >= RestCellKey && key < FieldKey) {
    if (r.page == RestPage::Recall) r.recall(key-RestCellKey,now);
    if (r.page == RestPage::Pairs) r.flip(key-RestCellKey,now);
    return;
  }
  switch (key) {
    case BackKey: overlay = restBack; break;
    case EndRestKey:
      r.page = RestPage::Setup;
      overlay = kOverlayNone;
      break;
    case ShorterKey: r.adjust(-30); break;
    case LongerKey:
      if (r.page == RestPage::Setup) r.adjust(30);
      else if (r.page == RestPage::Done) r.begin(now,true);
      else r.extend();
      break;
    case StartKey:
      if (r.page == RestPage::Setup) {
        cancelRest();
        r.begin(now);
      }
      else if ((r.page == RestPage::CatchIntro || r.page == RestPage::Catch) && r.seconds > 10) {
        r.launch(RestPage::Catch,now);
        startGame(game,now);
        overlay = kOverlayGame;
      }
      break;
    case GamesKey:
      overlay = kRestMode;
      if (r.seconds > 10) r.page = RestPage::Games;
      else r.quiet();
      break;
    case QuietKey: overlay = kRestMode; r.quiet(); break;
    case RecallKey: r.launch(RestPage::Recall,now); break;
    case PairsKey: r.launch(RestPage::Pairs,now); break;
    case StickKey: r.launch(RestPage::Stick,now); break;
    case CatchKey: r.launch(RestPage::CatchIntro,now); break;
    case ReplayKey: if (r.cue != RestBreak::Correct) r.replay(now); break;
    case JumpKey: r.jump(now); break;
  }
}
