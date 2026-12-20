// g++ -std=c++17 -Wall -Wextra tools/rest_test.cpp -o build/rest_test
#include "../climb-buddy/rest_games.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

static void timer() {
  RestBreak r{};
  assert(r.duration == 180 && !r.running());
  for (int i=0; i<30; ++i) r.adjust(30);
  assert(r.duration == 600);
  for (int i=0; i<30; ++i) r.adjust(-30);
  assert(r.duration == 30);
  uint32_t t = UINT32_MAX-4000;
  r.begin(t);
  r.tick(t+19999);
  assert(r.seconds == 11 && r.page == RestPage::Games);
  r.tick(t+20000);
  r.launch(RestPage::Catch,t+20000);
  assert(r.page == RestPage::Quiet);
  r.extend();
  r.launch(RestPage::Catch,t+22000);
  r.tick(t+59999);
  assert(r.seconds == 1 && r.page == RestPage::Catch);
  assert(r.tick(t+60000) && r.page == RestPage::Done);
  assert(!r.tick(t+60001));
  r.begin(t+61000,true);
  assert(r.seconds == 30 && r.page == RestPage::Quiet);
  for (RestPage p : {RestPage::Recall,RestPage::Pairs,RestPage::Stick,RestPage::CatchIntro,RestPage::Catch,RestPage::Quiet}) {
    r.begin(t);
    r.launch(p,t);
    r.tick(t+30000);
    assert(r.page == RestPage::Done && r.seconds == 0);
  }
}

static void recall() {
  RestBreak r{};
  r.begin(0);
  r.launch(RestPage::Recall,0);
  r.recall(r.route[0],100);
  assert(r.step == 0);
  r.tick(500);
  int start = r.lit;
  assert(start == r.route[0]);
  r.tick(960);
  assert(r.lit < 0);
  r.tick(2330);
  r.recall((start+1)%6,2400);
  assert(r.cue == RestBreak::Retry);
  r.tick(3050);
  r.tick(3550);
  assert(r.lit == start);
  for (int n=3; n<=5; ++n) {
    int mask = 0;
    assert(r.length == n);
    uint32_t t = r.phaseAt+500+n*610;
    r.tick(t);
    assert(r.cue == RestBreak::Copy);
    for (int i=0; i<n; ++i) {
      assert(!(mask & (1<<r.route[i])));
      mask |= 1<<r.route[i];
      r.recall(r.route[i],++t);
    }
    assert(r.cue == RestBreak::Correct);
    r.tick(t+550);
  }
  assert(r.page == RestPage::Quiet && r.result);
}

static void pairs() {
  RestBreak r{};
  r.begin(0);
  r.launch(RestPage::Pairs,0);
  r.flip(0,0);
  r.flip(0,10);
  assert(r.second == -1);
  int j = r.cards[0] == r.cards[1] ? 2 : 1;
  r.flip(j,100);
  r.flip(3,120);
  r.tick(889);
  assert(r.second == j);
  r.tick(890);
  assert(!r.revealed(j) && !r.revealed(0));
  for (int k=0; k<4; ++k) {
    uint32_t t = 1000+500*k;
    for (int i=0; i<8; ++i) if (r.cards[i] == k) r.flip(i,t);
    r.tick(t+390);
    assert(__builtin_popcount(r.found) == 2*(k+1));
  }
  assert(r.page == RestPage::Quiet && r.result);
}

static void stick() {
  RestBreak r{};
  r.begin(0);
  r.launch(RestPage::Stick,0);
  r.jump(0);
  r.tick(649);
  assert(r.motion == RestBreak::Miss);
  r.tick(650);
  assert(r.width == 160);
  for (int i=0; i<3; ++i) {
    uint32_t t = r.phaseAt+(1650-i*110)*r.target()/1000;
    r.tick(t);
    r.jump(t);
    r.jump(t+400);
    r.tick(t+500);
    assert(r.motion == RestBreak::Jump && r.ledge == i && r.flight == 500);
    r.tick(t+570);
  }
  assert(r.page == RestPage::Quiet && r.result);
}

int main() {
  timer();
  recall();
  pairs();
  stick();
  puts("Rest timer, rollover, all game interruptions and three puzzle rounds passed.");
}
