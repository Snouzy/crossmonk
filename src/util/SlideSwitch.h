#pragma once

#include <cstdint>

// The two-position slide switch of boards that have one (BOOX Picco).
namespace slide_switch {

// Persisted values: append, never reorder.
enum class Action : uint8_t { Ignore, TouchLock, Light, Count };

constexpr Action action(uint8_t stored) { return stored < uint8_t(Action::Count) ? Action(stored) : Action::Ignore; }

// Says when the switch position has to be applied: once at start-up, so the
// device follows a switch moved while it slept, then each time it moves.
class Tracker {
 public:
  bool update(bool nowOn) {
    if (known && nowOn == position) return false;
    known = true;
    position = nowOn;
    return true;
  }
  bool on() const { return position; }

 private:
  bool known = false;
  bool position = false;
};

}  // namespace slide_switch
