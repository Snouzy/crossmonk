#pragma once

// Decides whether a key combination was held long enough at boot to mean it.
// Kept apart from the pins and the flash so the timing can be tested on a host.

namespace recovery_combo {

constexpr unsigned HOLD_MS = 2000;
constexpr unsigned STEP_MS = 20;

// True when `held()` stays true for `holdMs`, sampled every `stepMs` through
// `wait(ms)`. Returns at the first false sample, so a boot without the keys
// costs nothing.
template <typename Held, typename Wait>
bool heldThrough(Held held, Wait wait, const unsigned holdMs = HOLD_MS, const unsigned stepMs = STEP_MS) {
  for (unsigned elapsed = 0; elapsed < holdMs; elapsed += stepMs) {
    if (!held()) return false;
    wait(stepMs);
  }
  return held();
}

}  // namespace recovery_combo
