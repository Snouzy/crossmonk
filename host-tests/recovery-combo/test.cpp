#include <cstdio>

#include "../../src/util/RecoveryCombo.h"

namespace {
int checks = 0, failed = 0;
void check(bool ok, const char* message) {
  ++checks;
  if (!ok) {
    ++failed;
    std::fprintf(stderr, "FAIL: %s\n", message);
  }
}

// Keys held from boot until `releasedAtMs`; counts the time the check spent waiting.
struct Keys {
  unsigned releasedAtMs;
  unsigned waitedMs = 0;
  bool held() const { return waitedMs < releasedAtMs; }
  void wait(unsigned ms) { waitedMs += ms; }
};

bool run(Keys& keys) {
  return recovery_combo::heldThrough([&] { return keys.held(); }, [&](unsigned ms) { keys.wait(ms); });
}
}  // namespace

int main() {
  Keys untouched{0};
  check(!run(untouched), "keys not held: no recovery");
  check(untouched.waitedMs == 0, "keys not held: an ordinary boot pays no delay");

  Keys forever{1000000};
  check(run(forever), "keys held through the window: recovery");
  check(forever.waitedMs == recovery_combo::HOLD_MS, "the window is exactly HOLD_MS");

  Keys brushed{recovery_combo::HOLD_MS / 2};
  check(!run(brushed), "keys released halfway: no recovery");
  check(brushed.waitedMs < recovery_combo::HOLD_MS, "a release ends the wait at once");

  Keys lastStep{recovery_combo::HOLD_MS - 1};
  check(!run(lastStep), "keys released just before the end: no recovery");

  std::printf("recovery-combo: %d checks, %d failed\n", checks, failed);
  return failed ? 1 : 0;
}
