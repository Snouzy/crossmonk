#pragma once
#include <cstdint>
namespace powermenu {
enum class ButtonAction : uint8_t { None, ShortPress, LongPress, DoublePress };
enum class PressAction : uint8_t { Sleep, Menu, ToggleLight, Warmth, Refresh, Home, Ignore, Count };
// A double press exists only when it is set to a real action other than Ignore.
constexpr bool doubleConfigured(uint8_t doubleAction) {
  return doubleAction < uint8_t(PressAction::Count) && doubleAction != uint8_t(PressAction::Ignore);
}
inline PressAction configuredAction(ButtonAction event, uint8_t shortAction, uint8_t longAction,
                                    uint8_t doubleAction = uint8_t(PressAction::Ignore)) {
  if (event == ButtonAction::None) return PressAction::Ignore;
  if (event == ButtonAction::DoublePress)
    return doubleConfigured(doubleAction) ? PressAction(doubleAction) : PressAction::Ignore;
  const unsigned value = event == ButtonAction::ShortPress ? shortAction : longAction;
  return value < uint8_t(PressAction::Count) ? PressAction(value)
         : event == ButtonAction::ShortPress ? PressAction::Sleep
                                             : PressAction::Menu;
}
class ButtonPolicy {
  enum class State : uint8_t { WaitingForRelease, Ready, Pressed, MenuOpened };
  State state = State::WaitingForRelease;

 public:
  ButtonAction update(bool held, bool released, uint32_t heldMs, bool allowed) {
    if (!allowed) {
      state = State::WaitingForRelease;
      return ButtonAction::None;
    }
    if (!held) {
      const bool sleep = released && state == State::Pressed;
      state = State::Ready;
      return sleep ? ButtonAction::ShortPress : ButtonAction::None;
    }
    if (state == State::Ready) state = State::Pressed;
    if (state == State::Pressed && heldMs >= 700) {
      state = State::MenuOpened;
      return ButtonAction::LongPress;
    }
    return ButtonAction::None;
  }
};
// Turns two short presses close together into one double press. It sits after
// ButtonPolicy and sees its events. While no double action is set, every event
// passes straight through, so the button stays as quick as it was.
class DoublePress {
 public:
  static constexpr uint32_t WINDOW_MS = 400;

  // `held` is the button level now; `configured` is doubleConfigured() of the setting.
  ButtonAction update(ButtonAction event, bool held, uint32_t now, bool configured) {
    if (!configured) {
      const bool waiting = pending;
      reset();
      return event != ButtonAction::None ? event : waiting ? ButtonAction::ShortPress : ButtonAction::None;
    }
    if (event == ButtonAction::LongPress) {
      reset();
      return event;
    }
    // A second press that goes down in time is judged at its release, however
    // long that takes: a timer must not fire the single press under the finger.
    if (pending && held && now - firstAt <= WINDOW_MS) secondContact = true;
    if (event == ButtonAction::ShortPress) {
      if (pending && (secondContact || now - firstAt <= WINDOW_MS)) {
        reset();
        return ButtonAction::DoublePress;
      }
      pending = true;
      secondContact = false;
      firstAt = now;
      return ButtonAction::None;
    }
    if (pending && !secondContact && now - firstAt > WINDOW_MS) {
      reset();
      return ButtonAction::ShortPress;
    }
    return ButtonAction::None;
  }

  // How long the main loop may idle before a waiting single press is due.
  uint32_t nextActionDelayMs(uint32_t now, uint32_t maximum) const {
    if (!pending || secondContact) return maximum;
    const uint32_t elapsed = now - firstAt;
    const uint32_t remaining = elapsed > WINDOW_MS ? 0 : WINDOW_MS + 1 - elapsed;
    return remaining < maximum ? remaining : maximum;
  }

 private:
  void reset() {
    pending = false;
    secondContact = false;
  }
  uint32_t firstAt = 0;
  bool pending = false;
  bool secondContact = false;
};
}  // namespace powermenu
