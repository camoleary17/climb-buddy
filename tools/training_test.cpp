// g++ -std=c++17 -Wall -Wextra tools/training_test.cpp -o build/training_test
#include "../climb-buddy/training.h"
#include <cassert>

static void repeaters() {
  Workout w;
  for (int i=0; i<100; ++i) w.adjust(-1);
  assert(w.duration() == 10 && w.reps() == 1);
  for (int i=0; i<100; ++i) w.adjust(1);
  assert(w.duration() == 600 && w.reps() == 60);
  uint32_t t = UINT32_MAX-11000;
  w.begin(t);
  w.tick(t+4999);
  assert(w.page == WorkoutPage::Ready && w.seconds == 1);
  for (int i=0; i<60; ++i) {
    uint32_t start = t+5000+i*10000;
    w.tick(start);
    assert(w.page == WorkoutPage::Work && w.rep == i+1 && w.seconds == 7);
    w.tick(start+6999);
    assert(w.page == WorkoutPage::Work && w.seconds == 1);
    w.tick(start+7000);
    assert(w.page == WorkoutPage::Rest && w.seconds == 3);
    w.tick(start+9999);
    assert(w.page == WorkoutPage::Rest && w.seconds == 1);
  }
  w.tick(t+605000);
  assert(w.page == WorkoutPage::Done && !w.active());
  w.begin(t);
  w.tick(t+11333);
  w.togglePause(t+11333);
  assert(!w.tick(t+140000) && w.seconds == 1);
  w.togglePause(t+140000);
  w.tick(t+140666);
  assert(w.page == WorkoutPage::Work);
  w.tick(t+140667);
  assert(w.page == WorkoutPage::Rest && w.seconds == 3);
  w.tick(t+800000);
  assert(w.page == WorkoutPage::Done);
}

static void circuits() {
  Workout w;
  w.protocol = Protocol::FourByFour;
  for (int i=0; i<30; ++i) w.adjust(-1);
  assert(w.duration() == 30);
  uint32_t t = UINT32_MAX-10000;
  w.begin(t);
  for (int i=1; i<=16; ++i) {
    w.record(i%2 == 0,t);
    assert(w.climbs == i && w.sends == i/2);
    if (i%4 == 0 && i < 16) {
      w.record(true,t);
      assert(w.climbs == i && w.page == WorkoutPage::Rest);
      w.tick(t+29999);
      assert(w.seconds == 1);
      t += 30000;
      w.tick(t);
      assert(w.page == WorkoutPage::Work);
    }
  }
  assert(w.page == WorkoutPage::Done);
  w.undoClimb(t);
  assert(w.page == WorkoutPage::Work && w.climbs == 15 && w.sends == 7);
  w.record(false,t);
  assert(w.page == WorkoutPage::Done && w.sends == 7);
}

static void multipleSets() {
  Workout w;
  w.sets = 10;
  w.repeaterSeconds = w.recovery = 600;
  uint32_t start = UINT32_MAX-7000;
  w.begin(start);
  w.tick(start+605000);
  assert(w.page == WorkoutPage::Recovery && w.seconds == 600);
  w.togglePause(start+606000);
  w.togglePause(start+609000);
  w.tick(start+1208000);
  assert(w.set == 2 && w.rep == 1 && w.seconds == 7);
  w.tick(start+11408000);
  assert(w.set == 10 && w.page == WorkoutPage::Done);
  auto r = w.result(1,90,0);
  assert(r.seconds == 11400 && r.reps == 60 && r.sets == 10);
  Workout copy;
  copy.usePlan(r);
  assert(copy.valid() && copy.totalSeconds() == 11400);
}

int main() {
  Workout warm;
  warm.protocol = Protocol::WarmUp;
  assert(warm.duration() == 300);
  for (int i=0; i<25; ++i) warm.adjust(1);
  assert(warm.duration() == 1200 && !warm.canAdjust(1));
  for (int i=0; i<25; ++i) warm.adjust(-1);
  assert(warm.duration() == 60 && !warm.canAdjust(-1));
  warm.begin(0);
  warm.tick(5000);
  assert(warm.warmStage() == 0);
  warm.tick(25000);
  assert(warm.warmStage() == 1);
  warm.tick(45000);
  assert(warm.warmStage() == 2);
  warm.tick(65000);
  assert(warm.page == WorkoutPage::Done);
  multipleSets();
  repeaters();
  circuits();
  Workout w;
  w.protocol = Protocol::Hangs;
  w.begin(0);
  w.tick(664999);
  assert(w.rep == 6 && w.seconds == 1 && w.page == WorkoutPage::Work);
  w.tick(665000);
  assert(w.page == WorkoutPage::Done);
  w.protocol = Protocol::Arc;
  w.begin(0);
  w.tick(1204999);
  assert(w.seconds == 1 && w.page == WorkoutPage::Work);
  w.tick(1205000);
  assert(w.page == WorkoutPage::Done);
}
