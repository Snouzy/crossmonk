#pragma once

#include <TouchCalibration.h>

#include <string>

#include "activities/Activity.h"
#include "components/OptionPopup.h"

// Measures where the owner's finger really lands: five crosses to tap, a line
// fitted through the taps on each panel axis, and the choice to keep that
// correction. While it runs, taps are read uncorrected.
class TouchCalibrationActivity final : public Activity {
 public:
  explicit TouchCalibrationActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
      : Activity("TouchCalibration", renderer, mappedInput) {}

  void onEnter() override;
  void onExit() override;
  void loop() override;
  void render(RenderLock&&) override;

 private:
  enum class State { Aiming, Result, Failed };
  static constexpr int kTargets = 5;

  State state = State::Aiming;
  int index = 0;
  bool decided = false;
  touch_calibration::Sample panelX[kTargets] = {};
  touch_calibration::Sample panelY[kTargets] = {};
  int shiftX = 0;  // summed (tap - cross) on the screen as it is turned
  int shiftY = 0;
  touch_calibration::Axis previousX, previousY, fittedX, fittedY;
  OptionPopup popup;
  std::string resultText;

  void target(int n, int& x, int& y) const;
  void restart();
  void record(int tapX, int tapY);
  void showResult();
  void keep(touch_calibration::Axis x, touch_calibration::Axis y);
  void cancel();
};
