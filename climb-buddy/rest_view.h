#pragma once

// The same pixel gear appears in the picker and on the cards.
inline void restIcon(M5Canvas &c, int id, int x, int y, int scale, bool lit = false) {
  static const char *const rows[][8] = {
    {"...cccc..","..chhhhc.",".chhhcccd","chcccccdd","cccccdddd",".ddddd..d","..ddddd..","........."},
    {"...hhhcc","..hcccch",".hc...ch","hc....hh","cc....hh","cc...cc.",".ccccc..","..ddd..."},
    {"...hhh...","..hcccc..",".hcccccc.",".ccccccd.","ccccccccc","ddddddddd","..d...d..","...ddd..."},
    {"...hhh..",".cccccc.","hddddddc",".ccchcc.",".cchhhc.",".ccchcd.",".cccccd.","..dddd.."},
    {"......hh.",".....cch.","....ccch.","...cddccc","..cccchcc",".chhhcccd","hccccdd..","ddddd...."}
  };
  const uint16_t colors[][3] = {
    {rgb565(244,122,75),rgb565(255,202,117),rgb565(142,56,49)},
    {rgb565(71,174,149),kGood,rgb565(37,87,103)},
    {rgb565(229,99,84),kWarn,rgb565(153,51,56)},
    {rgb565(158,120,225),rgb565(231,198,255),rgb565(81,65,128)},
    {rgb565(244,172,67),rgb565(255,232,152),rgb565(146,83,36)}
  };
  for (int j=0; j<8; ++j) {
    const char *row = rows[id][j];
    for (int i=0; row[i]; ++i) {
      if (row[i] == '.') continue;
      int tone = row[i] == 'c' ? 0 : row[i] == 'h' ? 1 : 2;
      uint16_t color = lit ? (tone == 2 ? kName : kPaper) : colors[id][tone];
      c.fillRect(x-9*scale/2+i*scale,y-4*scale+j*scale,scale,scale,color);
    }
  }
}

inline void restBuddy(M5Canvas &c, int who, int x, int feet, bool cheer, bool small) {
  const Character &ch = kCharacters[who];
  const ArtFrame &f = clipFrame(cheer ? ch.sendCheer : ch.happy,0);
  bool flip = flipToFace(f,true);
  if (small && gameHalf(who)) blitHalf(c,f,x-kSpriteW/4,feet-f.opaqueBottom/2,flip);
  else blitSprite(c,f.pixels,x-kSpriteW/2,feet-f.opaqueBottom,flip);
}

inline void drawAimBar(M5Canvas &c, const RestBreak &r) {
  c.fillRect(8,151,304,36,kInk);
  c.fillRect(20,162,280,14,scale565(kPaper,1,3));
  c.fillRect(20+280*(r.target()-r.width)/1000,161,280*2*r.width/1000,16,kGood);
  int at = r.markerX();
  c.fillRect(at-4,156,9,26,kInk);
  c.fillRect(at-2,157,5,24,kPaper);
}

inline void drawStick(M5Canvas &c, int who, const RestBreak &r) {
  for (int i=0; i<=3; ++i) {
    int x = 43+i*78, y = 138-i*14;
    c.fillRect(x-29,y,58,9,kInk);
    c.fillRect(x-26,y+2,52,4,i <= r.ledge ? kGood : kName);
  }
  int t = r.motion == RestBreak::Jump ? r.flight : 0;
  int x = 43+78*r.ledge + 78*t/500;
  int y = 137-14*r.ledge - 14*t/500 - 4*30*t*(500-t)/250000;
  restBuddy(c,who,x,y,t > 0,true);
  drawAimBar(c,r);
}

inline const char *restLabel(int key) {
  switch (key) {
    case BackKey: return "BACK";
    case StartKey: return restMode.page == RestPage::Setup ? "START REST" :
                          restMode.page == RestPage::Catch ? "AGAIN" : "START";
    case GamesKey: return "GAMES";
    case QuietKey: return "JUST REST";
    case ReplayKey: return "REPLAY";
    case JumpKey: return "JUMP";
    case ShorterKey: return "-30 SEC";
    case LongerKey: return "+30 SEC";
    case EndRestKey: return restMode.page == RestPage::Done ? "TO WALL" : "END REST";
    default: return "";
  }
}

inline void drawRestControl(M5Canvas &c, int who, const MenuButton &button) {
  const RestBreak &r = restMode;
  int key = button.key;
  const Rect &b = button.box;
  bool down = held.part == HeldPart::Menu && held.index == key;
  int x = b.x+b.w/2, y = b.y+b.h/2+down;
  if (key == JumpKey && b.y < 193) return; // The timing bar itself.
  if (key >= RecallKey && key <= CatchKey) {
    static const char *const titles[] = {"BETA RECALL","GEAR PAIRS","STICK IT","CATCH"};
    static const char *const hints[] = {"REPEAT","MATCH","JUMP","TILT"};
    int i = key-RecallKey;
    drawRockButton(c,who,b.x,b.y,b.w,b.h,"",down);
    if (i == 3) menuIcon(c,x-11,y-22,Star);
    else restIcon(c,i,x,y-10,3);
    drawCenteredText(c,b.x,y+4,b.w,7,titles[i],1,kPaper);
    drawCenteredText(c,b.x,y+15,b.w,7,hints[i],1,kName);
  } else if (key >= RestCellKey) {
    int i = key-RestCellKey;
    bool recall = r.page == RestPage::Recall;
    bool lit = recall && i == r.lit;
    bool found = !recall && (r.found & (1<<i));
    drawRockButton(c,who,b.x,b.y,b.w,b.h,"",down || lit);
    if (lit || found) c.drawRect(b.x+5,b.y+5,b.w-10,b.h-10,lit ? kName : kGood);
    if (recall) restIcon(c,0,x,y+2,lit ? 6 : 5,lit);
    else if (r.revealed(i)) restIcon(c,1+r.cards[i],x,y,5);
    else drawCenteredText(c,b.x,b.y,b.w,b.h,"?",2,kBlueText);
  } else {
    bool accent = key == StartKey || key == JumpKey || key == QuietKey || r.page == RestPage::Done;
    drawRockButton(c,who,b.x,b.y,b.w,b.h,restLabel(key),down,accent ? kGood : kPaper);
  }
}

inline void drawRest(M5Canvas &c, const PlayScene &s) {
  const RestBreak &r = restMode;
  const RestPage p = r.page;
  // Marker-only clips are completely covered by the bar. Avoid composing
  // the backdrop, character, text and controls twice on each aiming tick.
  if (p == RestPage::Stick) {
    int32_t x,y,w,h;
    c.getClipRect(&x,&y,&w,&h);
    if (y == 156 && h == 26 && x >= 8 && x+w <= 312) {
      drawAimBar(c,r);
      return;
    }
  }
  c.fillScreen(kInk);
  c.pushImage(0,10,kBgW,kBgH,s.backdrop);
  c.fillRect(0,0,320,40,kInk);
  int seconds = p == RestPage::Setup ? r.duration : r.seconds;
  char time[12], line[36];
  snprintf(time,sizeof(time),"%d:%02d",seconds/60,seconds%60);
  const char *title = "REST BREAK";
  if (p == RestPage::Setup || p == RestPage::Quiet || p == RestPage::Done) {
    bool done = p == RestPage::Done;
    bool setup = p == RestPage::Setup;
    title = setup ? "REST MODE" : done ? "BREAK COMPLETE" : r.result ? r.result : "TAKE A BREATHER";
    restBuddy(c,s.who,55,149,done || (!setup && r.result),false);
    if (done || (!setup && r.result)) menuIcon(c,44,55,Heart);
    drawPanel(c,s.who,104,54,209,111);
    auto caption = [&](int y, const char *str, int size, uint16_t color) {
      drawCenteredText(c,104,y,209,7*size,str,size,color);
    };
    if (done) {
      caption(76,"REST DONE",2,kName);
      caption(109,"ANOTHER TRY?",1,kPaper);
      caption(131,"MORE TIME IS OK",1,kGood);
    } else {
      caption(73,setup ? "SET YOUR BREAK" : "TIME LEFT",1,kGood);
      caption(97,time,3,kPaper);
      caption(137,setup ? "MIN / SEC" : r.result ? "NICE ONE!" : "NO RUSH",1,kName);
    }
  } else if (p == RestPage::Recall || p == RestPage::Pairs || p == RestPage::Stick) {
    if (p == RestPage::Recall) {
      title = "BETA RECALL";
      const char *cue = r.cue == RestBreak::Watch ? "WATCH" : r.cue == RestBreak::Retry ? "WATCH AGAIN" :
                        r.cue == RestBreak::Copy ? "YOUR TURN" : "NICE!";
      snprintf(line,sizeof(line),"ROUTE %d/3   %s   %d/%d",r.length-2,cue,r.step,r.length);
    } else if (p == RestPage::Pairs) {
      title = "GEAR PAIRS";
      snprintf(line,sizeof(line),"MATCH THE GEAR    %d/4",__builtin_popcount(r.found)/2);
    } else {
      title = "STICK IT";
      const char *cue = r.motion == RestBreak::Miss ? "TRY AGAIN" :
                        r.motion == RestBreak::Jump ? "STUCK!" : "TAP ON GREEN";
      snprintf(line,sizeof(line),"MOVE %d/3   %s",r.ledge+1,cue);
      drawStick(c,s.who,r);
    }
    c.fillRect(0,34,320,18,kInk);
    drawCenteredText(c,0,34,320,18,line,1,kPaper);
  } else if (p == RestPage::CatchIntro || p == RestPage::Catch) {
    title = "CATCH";
    drawPanel(c,s.who,5,41,310,150);
    if (p == RestPage::Catch) drawRound(c,s.who,s.overlay.game);
    else {
      menuIcon(c,138,53,Star,4);
      drawCenteredText(c,0,108,320,16,"< TILT TO MOVE >",2,kName);
      drawCenteredText(c,0,139,320,10,"25 SEC   HOLDS 1   GOLD 3",1,kPaper);
      drawCenteredText(c,0,158,320,10,"STOPS WHEN REST ENDS",1,kGood);
    }
  }
  if (r.running()) {
    int top = p == RestPage::Catch ? 19 : 10;
    drawPx(c,14,top,title,p == RestPage::Quiet ? 1 : 2,kName);
    drawRightText(c,p == RestPage::Catch ? 204 : 306,top,14,time,2,seconds <= 10 ? kWarn : kGood);
    c.fillRect(0,top+18,320*seconds/r.total,3,kGood);
  } else drawCenteredText(c,p == RestPage::Setup ? 80 : 0,0,p == RestPage::Setup ? 240 : 320,40,title,2,kName);
  ControlList buttons;
  menuControls(buttons);
  for (int i=0; i<buttons.count; ++i) drawRestControl(c,s.who,buttons.buttons[i]);
}
