#include <cstdio>

#include "../../src/util/ButtonGestures.h"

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
  using namespace button_gestures;

  // X4 Pro: a capacitive home key. Home comes from a key; a swipe up from the
  // bottom edge belongs to the reader menu there.
  check(goesHome(true, true, false), "home key board: a key asking for Home goes home");
  check(!goesHome(false, true, true), "home key board: the bottom swipe is not Home");
  check(!goesHome(false, true, false), "home key board: nothing asked, nothing happens");

  // BOOX Picco: touch, no home key. The power button and the volume keys can
  // be set to Home; that request used to be dropped and only the swipe worked.
  check(goesHome(true, false, false), "no home key: a power or side key set to Home goes home");
  check(goesHome(false, false, true), "no home key: the bottom swipe still goes home");
  check(goesHome(true, false, true), "no home key: key and swipe together go home once");
  check(!goesHome(false, false, false), "no home key: nothing asked, nothing happens");

  // The touch lock can only be offered where a physical key takes it off again.
  check(touchLockAvailable(true, false), "home key: the lock can be released");
  check(touchLockAvailable(false, true), "side keys without a home key: the lock can be released");
  check(touchLockAvailable(true, true), "both: the lock can be released");
  check(!touchLockAvailable(false, false), "no key at all: the lock is never offered");

  std::printf("%d checks, %d failed\n", checks, failed);
  return failed ? 1 : 0;
}
