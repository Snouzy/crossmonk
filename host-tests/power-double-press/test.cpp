#include <cstdio>

#include "../../src/apps_local/power/PowerButtonPolicy.h"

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
  using namespace powermenu;
  constexpr auto None = ButtonAction::None;
  constexpr auto Short = ButtonAction::ShortPress;
  constexpr auto Long = ButtonAction::LongPress;
  constexpr auto Double = ButtonAction::DoublePress;
  const uint32_t window = DoublePress::WINDOW_MS;

  {
    // No double action chosen: the button answers at once, as before.
    DoublePress power;
    check(power.update(Short, false, 1000, false) == Short, "without a double action a short press is immediate");
    check(power.update(Long, true, 2000, false) == Long, "without a double action a long press is immediate");
    check(power.nextActionDelayMs(2000, 500) == 500, "nothing pending: the loop may idle as long as it likes");
  }
  {
    // A double action is chosen: one press waits for a possible second one.
    DoublePress power;
    check(power.update(Short, false, 1000, true) == None, "the first press is held back");
    check(power.nextActionDelayMs(1100, 5000) == window + 1 - 100, "the loop wakes when the wait ends");
    check(power.update(None, false, 1000 + window, true) == None, "still waiting at the end of the window");
    check(power.update(None, false, 1000 + window + 1, true) == Short, "then the single press goes through");
    check(power.update(None, false, 1000 + window + 50, true) == None, "and only once");
    check(power.nextActionDelayMs(1000 + window + 50, 5000) == 5000, "nothing pending afterwards");
  }
  {
    DoublePress power;
    check(power.update(Short, false, 1000, true) == None, "first press");
    check(power.update(Short, false, 1300, true) == Double, "a second press in time is a double press");
    check(power.update(None, false, 1300 + window + 1, true) == None, "a double press leaves no single press behind");
  }
  {
    // The second press starts in time but is released after the window.
    DoublePress power;
    check(power.update(Short, false, 1000, true) == None, "first press");
    check(power.update(None, true, 1000 + window - 50, true) == None, "second press goes down inside the window");
    check(power.nextActionDelayMs(1000 + window - 40, 5000) == 5000, "its release, not a timer, decides");
    check(power.update(None, true, 1000 + window + 100, true) == None, "held past the window: still one gesture");
    check(power.update(Short, false, 1000 + window + 150, true) == Double, "its release completes the double press");
  }
  {
    // The second press comes too late: two single presses.
    DoublePress power;
    check(power.update(Short, false, 1000, true) == None, "first press");
    check(power.update(None, true, 1000 + window + 20, true) == Short, "late second press: the first goes through");
    check(power.update(Short, false, 1000 + window + 120, true) == None, "and the second starts its own wait");
    check(power.update(None, false, 1000 + 2 * window + 121, true) == Short, "then goes through as a single press");
  }
  {
    // A hold after a first press is a long press; the first press is dropped.
    DoublePress power;
    check(power.update(Short, false, 1000, true) == None, "first press");
    check(power.update(None, true, 1200, true) == None, "second press goes down");
    check(power.update(Long, true, 1900, true) == Long, "held: a long press");
    check(power.update(None, false, 2500, true) == None, "nothing left over");
  }
  {
    // The double action is switched off while a press is waiting.
    DoublePress power;
    check(power.update(Short, false, 1000, true) == None, "first press");
    check(power.update(None, false, 1050, false) == Short, "switching the double action off releases it");
  }

  check(configuredAction(Double, 0, 1, uint8_t(PressAction::Home)) == PressAction::Home, "double press runs its action");
  check(configuredAction(Double, 0, 1) == PressAction::Ignore, "no double action given: nothing happens");
  check(configuredAction(Double, 0, 1, 255) == PressAction::Ignore, "an out-of-range double action does nothing");
  check(configuredAction(Short, 2, 0, uint8_t(PressAction::Home)) == PressAction::ToggleLight, "short press unchanged");
  check(configuredAction(Long, 2, 0, uint8_t(PressAction::Home)) == PressAction::Sleep, "long press unchanged");
  check(doubleConfigured(uint8_t(PressAction::Home)), "Home is a double action");
  check(!doubleConfigured(uint8_t(PressAction::Ignore)), "Ignore means no double press");
  check(!doubleConfigured(255), "an out-of-range value means no double press");

  std::printf("%d checks, %d failed\n", checks, failed);
  return failed ? 1 : 0;
}
