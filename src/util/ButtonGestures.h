#pragma once

// Rules shared by every board for the actions a physical key can ask for.
namespace button_gestures {

// Home is asked for by a key (the home key, or a power or side key set to
// Home). A board without a home key also goes home on a swipe up from the
// bottom edge; with a home key that swipe belongs to the reader menu.
constexpr bool goesHome(bool homeRequested, bool hasHomeKey, bool bottomEdgeSwipeUp) {
  return homeRequested || (!hasHomeKey && bottomEdgeSwipeUp);
}

// The touch lock is offered only where a physical key can take it off again.
constexpr bool touchLockAvailable(bool hasHomeKey, bool hasSideKeys) { return hasHomeKey || hasSideKeys; }

// A locked touchscreen must always have a physical way out. With a home key
// that is its long press; without one, a long press on Power unlocks, whatever
// that press is set to.
constexpr bool longPowerUnlocks(bool longPress, bool touchLocked, bool hasHomeKey) {
  return longPress && touchLocked && !hasHomeKey;
}

}  // namespace button_gestures
