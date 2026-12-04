#include <cstdio>

#include "../../src/util/ButtonGestures.h"
#include "../../src/util/SlideSwitch.h"

namespace {
int checks = 0, failed = 0;
void check(bool ok, const char* message) {
  ++checks;
  if (!ok) {
    ++failed;
    std::fprintf(stderr, "FAIL: %s\n", message);
  }
}
}  // namespace

int main() {
  using namespace slide_switch;
  {
    // The position counts at start-up, then each time the switch moves.
    Tracker tracker;
    check(tracker.update(true), "start-up with the switch on: apply it");
    check(tracker.on(), "it is on");
    check(!tracker.update(true), "unchanged: nothing to apply");
    check(tracker.update(false), "moved off: apply it");
    check(!tracker.on(), "it is off");
    check(!tracker.update(false), "unchanged again");
    check(tracker.update(true), "moved on: apply it");
  }
  {
    Tracker tracker;
    check(tracker.update(false), "start-up with the switch off is applied too");
    check(!tracker.on(), "it is off");
  }

  check(action(uint8_t(Action::TouchLock)) == Action::TouchLock, "touch lock is kept");
  check(action(uint8_t(Action::Light)) == Action::Light, "frontlight is kept");
  check(action(uint8_t(Action::Ignore)) == Action::Ignore, "ignore is kept");
  check(action(200) == Action::Ignore, "an unknown stored value does nothing");

  // A touch lock must always have a physical way out. With a home key that is
  // its long press; without one it is a long press on Power, whatever that
  // press is set to.
  using button_gestures::longPowerUnlocks;
  check(longPowerUnlocks(true, true, false), "no home key, locked: a long power press unlocks");
  check(!longPowerUnlocks(true, false, false), "not locked: the long press keeps its own action");
  check(!longPowerUnlocks(false, true, false), "a short press never unlocks");
  check(!longPowerUnlocks(true, true, true), "with a home key the home key is the way out");

  std::printf("%d checks, %d failed\n", checks, failed);
  return failed ? 1 : 0;
}
