#include "TouchCalibrationActivity.h"

#include <GfxRenderer.h>
#include <I18n.h>
#include <Logging.h>

#include <cstdio>

#include "CrossPointSettings.h"
#include "MappedInputManager.h"
#include "apps_local/ui/PixelMenuTheme.h"
#include "components/UITheme.h"
#include "fontIds.h"

namespace {
// Where the crosses sit, in hundredths of the screen: the four quarters and the
// middle, clear of the header and of the screen edges.
constexpr int kTargetX[] = {20, 80, 50, 20, 80};
constexpr int kTargetY[] = {25, 25, 57, 88, 88};
constexpr int kArm = 26;
constexpr int kStroke = 3;
}  // namespace

void TouchCalibrationActivity::target(const int n, int& x, int& y) const {
  x = renderer.getScreenWidth() * kTargetX[n] / 100;
  y = renderer.getScreenHeight() * kTargetY[n] / 100;
}

void TouchCalibrationActivity::onEnter() {
  Activity::onEnter();
  setEdgeBackEnabled(false);
  previousX = renderer.getTouchCorrectionX();
  previousY = renderer.getTouchCorrectionY();
  // Measure the panel itself, not the panel through the correction in use.
  renderer.setTouchCorrection({}, {});
  decided = false;
  restart();
}

void TouchCalibrationActivity::onExit() {
  if (!decided) renderer.setTouchCorrection(previousX, previousY);
  Activity::onExit();
}

void TouchCalibrationActivity::restart() {
  state = State::Aiming;
  index = 0;
  shiftX = shiftY = 0;
  requestUpdate();
}

void TouchCalibrationActivity::record(const int tapX, const int tapY) {
  int x = 0, y = 0;
  target(index, x, y);
  int targetPanelX = 0, targetPanelY = 0, tapPanelX = 0, tapPanelY = 0;
  renderer.logicalToPanel(x, y, targetPanelX, targetPanelY);
  renderer.logicalToPanel(tapX, tapY, tapPanelX, tapPanelY);
  panelX[index] = {targetPanelX, tapPanelX};
  panelY[index] = {targetPanelY, tapPanelY};
  shiftX += tapX - x;
  shiftY += tapY - y;
  LOG_INF("TOUCHCAL", "cross %d at (%d,%d): tap (%d,%d)", index + 1, x, y, tapX, tapY);
  if (++index < kTargets) {
    requestUpdate();
    return;
  }
  fittedX = fittedY = {};
  if (touch_calibration::fit(panelX, kTargets, fittedX) && touch_calibration::fit(panelY, kTargets, fittedY)) {
    showResult();
  } else {
    LOG_INF("TOUCHCAL", "taps refused: they disagree or ask for too large a correction");
    state = State::Failed;
  }
  requestUpdate();
}

void TouchCalibrationActivity::showResult() {
  state = State::Result;
  // Rounded mean of (tap - cross): positive is to the right and lower.
  const int meanX = (shiftX + (shiftX >= 0 ? kTargets / 2 : -kTargets / 2)) / kTargets;
  const int meanY = (shiftY + (shiftY >= 0 ? kTargets / 2 : -kTargets / 2)) / kTargets;
  LOG_INF("TOUCHCAL", "shift (%+d,%+d) px; panel x: %d permille %+d px; panel y: %d permille %+d px", meanX, meanY,
          fittedX.scalePermille, fittedX.offsetPx, fittedY.scalePermille, fittedY.offsetPx);
  char numbers[48];
  resultText = tr(STR_TOUCH_CAL_MEASURED);
  std::snprintf(numbers, sizeof(numbers), " %+d px, ", meanX);
  resultText += ": ";
  resultText += tr(STR_TOUCH_CAL_HORIZONTAL);
  resultText += numbers;
  std::snprintf(numbers, sizeof(numbers), " %+d px", meanY);
  resultText += tr(STR_TOUCH_CAL_VERTICAL);
  resultText += numbers;
  const char* options[] = {tr(STR_CANCEL), tr(STR_TOUCH_CAL_NONE), tr(STR_TOUCH_CAL_APPLY)};
  popup.showMessage(tr(STR_TOUCH_CALIBRATION), resultText.c_str(), options, 3, 2, [this](const int choice) {
    if (choice == 2) {
      keep(fittedX, fittedY);
    } else if (choice == 1) {
      keep({}, {});
    } else {
      cancel();
    }
  });
}

void TouchCalibrationActivity::keep(const touch_calibration::Axis x, const touch_calibration::Axis y) {
  SETTINGS.touchScaleX = x.scalePermille;
  SETTINGS.touchOffsetX = x.offsetPx;
  SETTINGS.touchScaleY = y.scalePermille;
  SETTINGS.touchOffsetY = y.offsetPx;
  SETTINGS.saveToFile();
  renderer.setTouchCorrection(x, y);
  decided = true;
  finish();
}

void TouchCalibrationActivity::cancel() {
  renderer.setTouchCorrection(previousX, previousY);
  decided = true;
  finish();
}

void TouchCalibrationActivity::loop() {
  if (decided) return;

  if (state == State::Result) {
    const bool handled = popup.handleInput(mappedInput, [this] { requestUpdate(); });
    if (decided) return;
    // A tap outside the dialog closes it without a choice: nothing changes.
    if (!popup.isActive() || mappedInput.wasPressed(MappedInputManager::Button::Back)) {
      cancel();
      return;
    }
    if (handled) return;
    return;
  }

  if (mappedInput.wasPressed(MappedInputManager::Button::Back)) {
    cancel();
    return;
  }
  int x = 0, y = 0;
  if (!mappedInput.wasScreenTapped(x, y)) return;
  if (state == State::Failed) {
    restart();
  } else {
    record(x, y);
  }
}

void TouchCalibrationActivity::render(RenderLock&&) {
  const auto& metrics = UITheme::getInstance().getMetrics();
  const int width = renderer.getScreenWidth();
  const int height = renderer.getScreenHeight();
  const int lineHeight = renderer.getLineHeight(UI_10_FONT_ID);

  renderer.clearScreen();
  pixelui::drawHeader(renderer, tr(STR_TOUCH_CALIBRATION), I18N.getLanguage() != Language::EN);

  const Rect textArea{metrics.contentSidePadding, height * 36 / 100, width - 2 * metrics.contentSidePadding,
                      3 * lineHeight};
  if (state == State::Aiming) {
    UITheme::drawCenteredWrappedText(renderer, textArea, UI_10_FONT_ID, tr(STR_TOUCH_CAL_AIM), 3);
    char progress[16];
    std::snprintf(progress, sizeof(progress), "%d / %d", index + 1, kTargets);
    renderer.drawCenteredText(UI_10_FONT_ID, textArea.y + textArea.height + 6, progress, true, EpdFontFamily::BOLD);
    int x = 0, y = 0;
    target(index, x, y);
    renderer.drawLine(x - kArm, y, x + kArm, y, kStroke, true);
    renderer.drawLine(x, y - kArm, x, y + kArm, kStroke, true);
  } else if (state == State::Failed) {
    UITheme::drawCenteredWrappedText(renderer, textArea, UI_10_FONT_ID, tr(STR_TOUCH_CAL_FAILED), 3);
  } else if (popup.processRender(renderer, mappedInput)) {
    return;
  }
  renderer.displayBuffer();
}
