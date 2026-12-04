#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <utility>

#include "../../lib/GfxRenderer/TouchCalibration.h"

namespace {
int checks = 0, failed = 0;
void check(bool ok, const char* message) {
  ++checks;
  if (!ok) {
    ++failed;
    std::fprintf(stderr, "FAIL: %s\n", message);
  }
}
bool near(int a, int b, int tolerance) { return std::abs(a - b) <= tolerance; }
}  // namespace

int main() {
  using namespace touch_calibration;
  // Five targets along an 800 px axis, as the calibration screen places them.
  const int targets[] = {160, 640, 400, 160, 640};

  {
    Sample taps[5];
    for (int i = 0; i < 5; ++i) taps[i] = {targets[i], targets[i]};
    Axis axis;
    check(fit(taps, 5, axis), "exact taps give a correction");
    check(axis.scalePermille == 1000 && axis.offsetPx == 0, "exact taps need no correction");
  }
  {
    // The finger lands 14 px further along the axis than the cross.
    Sample taps[5];
    for (int i = 0; i < 5; ++i) taps[i] = {targets[i], targets[i] + 14};
    Axis axis;
    check(fit(taps, 5, axis), "a steady shift gives a correction");
    check(axis.scalePermille == 1000, "a steady shift is not a scale error");
    check(axis.offsetPx == -14, "a steady shift is taken back out");
    check(apply(axis, 414, 800) == 400, "a corrected tap lands on the target");
  }
  {
    // The sensor reports 0..760 across an 800 px panel.
    Sample taps[5];
    for (int i = 0; i < 5; ++i) taps[i] = {targets[i], targets[i] * 95 / 100};
    Axis axis;
    check(fit(taps, 5, axis), "a scale error gives a correction");
    check(near(axis.scalePermille, 1053, 2), "the scale is recovered");
    check(near(apply(axis, 152, 800), 160, 2), "near edge corrected");
    check(near(apply(axis, 608, 800), 640, 2), "far edge corrected");
  }
  {
    // A person's taps are never exact: a few pixels of scatter still fit.
    const int scatter[] = {3, -4, 2, -2, 4};
    Sample taps[5];
    for (int i = 0; i < 5; ++i) taps[i] = {targets[i], targets[i] + 12 + scatter[i]};
    Axis axis;
    check(fit(taps, 5, axis), "taps with a little scatter still fit");
    check(near(apply(axis, 412, 800), 400, 6), "and correct to within the scatter");
  }
  {
    // Five taps cannot tell a 2 % scale error from an unsteady finger: a tilt
    // that small is treated as scatter, and only the shift is corrected.
    const int tilt[] = {-5, 5, 0, -5, 5};
    Sample taps[5];
    for (int i = 0; i < 5; ++i) taps[i] = {targets[i], targets[i] + 10 + tilt[i]};
    Axis axis;
    check(fit(taps, 5, axis), "slightly tilted taps still fit");
    check(axis.scalePermille == 1000, "a tilt within the scatter is not a scale error");
    check(axis.offsetPx == -10, "its shift is still corrected");
  }
  {
    // One tap far from the others: the taps contradict each other.
    Sample taps[5];
    for (int i = 0; i < 5; ++i) taps[i] = {targets[i], targets[i] + 10};
    taps[2].measured += 70;
    Axis axis;
    check(!fit(taps, 5, axis), "taps that disagree are refused");
    check(axis.scalePermille == 1000 && axis.offsetPx == 0, "a refused fit leaves the axis alone");
  }
  {
    // A correction this large would mean the screen was not being aimed at.
    Sample taps[5];
    for (int i = 0; i < 5; ++i) taps[i] = {targets[i], targets[i] + 150};
    Axis axis;
    check(!fit(taps, 5, axis), "a shift beyond the limit is refused");
  }
  {
    Sample taps[5];
    for (int i = 0; i < 5; ++i) taps[i] = {targets[i], targets[i] * 70 / 100};
    Axis axis;
    check(!fit(taps, 5, axis), "a scale beyond the limit is refused");
  }
  {
    Sample one[] = {{400, 410}};
    Axis axis;
    check(!fit(one, 1, axis), "one tap is not enough");
    check(!fit(nullptr, 0, axis), "no taps are not enough");
  }
  {
    // Every target at the same place along this axis: only a shift can be told.
    Sample taps[] = {{400, 409}, {400, 411}, {400, 410}};
    Axis axis;
    check(fit(taps, 3, axis), "taps on one line still give a shift");
    check(axis.scalePermille == 1000 && axis.offsetPx == -10, "the shift alone is corrected");
  }

  check(apply(Axis{1000, -30}, 10, 800) == 0, "a corrected tap stays on the panel at the near edge");
  check(apply(Axis{1000, 30}, 790, 800) == 799, "and at the far edge");
  check(apply(Axis{}, 123, 800) == 123, "no correction leaves a tap where it is");

  check(isIdentity(Axis{}), "the default is no correction");
  check(!isIdentity(Axis{1000, -14}), "a shift is a correction");
  check(sane(Axis{1053, -14}), "a modest correction is accepted");
  check(!sane(Axis{2000, 0}) && !sane(Axis{1000, 500}) && !sane(Axis{0, 0}), "absurd values are not");
  const Axis stored = sanitized(1040, -20);
  check(stored.scalePermille == 1040 && stored.offsetPx == -20, "a stored correction is kept");
  check(isIdentity(sanitized(30000, 9)) && isIdentity(sanitized(1000, -900)), "a damaged stored value means none");

  // The calibration screen draws crosses in screen coordinates and needs them
  // on the panel's own axes, whichever way the screen is turned: the two
  // conversions must undo each other.
  for (const Rotation rotation : {Rotation::Portrait, Rotation::PortraitInverted, Rotation::LandscapeClockwise,
                                  Rotation::LandscapeCounterClockwise}) {
    bool roundTrip = true;
    for (const auto& point : {std::pair<int, int>{0, 0}, {799, 479}, {123, 45}, {640, 400}}) {
      int x = 0, y = 0, px = 0, py = 0;
      screenFromPanel(rotation, 800, 480, point.first, point.second, x, y);
      panelFromScreen(rotation, 800, 480, x, y, px, py);
      roundTrip = roundTrip && px == point.first && py == point.second;
    }
    check(roundTrip, "screen and panel conversions undo each other");
  }
  {
    // Portrait on the 800x480 panel: the screen is 480 wide and 800 tall.
    int x = 0, y = 0;
    screenFromPanel(Rotation::Portrait, 800, 480, 0, 479, x, y);
    check(x == 0 && y == 0, "portrait: the screen's top left is the panel's bottom left");
    screenFromPanel(Rotation::Portrait, 800, 480, 799, 0, x, y);
    check(x == 479 && y == 799, "portrait: the screen's bottom right is the panel's top right");
  }

  std::printf("%d checks, %d failed\n", checks, failed);
  return failed ? 1 : 0;
}
