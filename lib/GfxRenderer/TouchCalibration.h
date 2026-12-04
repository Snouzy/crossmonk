#pragma once

#include <cmath>
#include <cstdint>

// Correction between where a finger is aimed and where the touch panel reports
// it, measured by the owner on the touch calibration screen. One straight line
// per panel axis: it takes out a steady shift (a finger lands beside the point
// the eye aims at; the glass adds parallax) and a scale error (a sensor whose
// range is not exactly the panel's).
namespace touch_calibration {

struct Axis {
  int16_t scalePermille = 1000;
  int16_t offsetPx = 0;
};

// A correction outside these bounds is not a calibration, it is a mistake:
// refusing it keeps a careless run from making the screen unusable.
constexpr int kMinScalePermille = 850;
constexpr int kMaxScalePermille = 1150;
constexpr int kMaxOffsetPx = 80;
// Taps further than this from the fitted line contradict each other.
constexpr int kMaxResidualPx = 32;
// Below this spread of taps along an axis a scale cannot be told from a shift.
constexpr int kMinSpreadPx = 100;
// A handful of taps cannot tell a scale error this small from an unsteady
// finger: below it only the shift is corrected.
constexpr double kMinScaleError = 0.03;

constexpr bool isIdentity(Axis a) { return a.scalePermille == 1000 && a.offsetPx == 0; }
constexpr bool sane(int scalePermille, int offsetPx) {
  return scalePermille >= kMinScalePermille && scalePermille <= kMaxScalePermille && offsetPx >= -kMaxOffsetPx &&
         offsetPx <= kMaxOffsetPx;
}
constexpr bool sane(Axis a) { return sane(a.scalePermille, a.offsetPx); }
// For values read back from storage: anything out of bounds means no correction.
constexpr Axis sanitized(int scalePermille, int offsetPx) {
  return sane(scalePermille, offsetPx) ? Axis{static_cast<int16_t>(scalePermille), static_cast<int16_t>(offsetPx)}
                                       : Axis{};
}

// A reported position, corrected and kept on a panel `size` pixels long.
constexpr int apply(Axis a, int value, int size) {
  const int corrected = (value * a.scalePermille + 500) / 1000 + a.offsetPx;
  return corrected < 0 ? 0 : corrected >= size ? size - 1 : corrected;
}

struct Sample {
  int target;    // where the cross was
  int measured;  // where the panel reported the tap
};

// The line through the samples, by least squares. Returns false and leaves
// `out` alone when the taps are too few, contradict each other, or ask for a
// correction beyond the bounds above.
inline bool fit(const Sample* samples, int count, Axis& out) {
  if (!samples || count < 2) return false;
  double meanMeasured = 0, meanTarget = 0;
  int low = samples[0].measured, high = samples[0].measured;
  for (int i = 0; i < count; ++i) {
    meanMeasured += samples[i].measured;
    meanTarget += samples[i].target;
    if (samples[i].measured < low) low = samples[i].measured;
    if (samples[i].measured > high) high = samples[i].measured;
  }
  meanMeasured /= count;
  meanTarget /= count;

  double scale = 1.0;
  if (high - low >= kMinSpreadPx) {
    double sxx = 0, sxy = 0;
    for (int i = 0; i < count; ++i) {
      const double dm = samples[i].measured - meanMeasured;
      sxx += dm * dm;
      sxy += dm * (samples[i].target - meanTarget);
    }
    scale = sxy / sxx;
    if (std::fabs(scale - 1.0) < kMinScaleError) scale = 1.0;
  }
  const double offset = meanTarget - scale * meanMeasured;
  for (int i = 0; i < count; ++i) {
    if (std::fabs(scale * samples[i].measured + offset - samples[i].target) > kMaxResidualPx) return false;
  }
  const long scalePermille = std::lround(scale * 1000.0);
  const long offsetPx = std::lround(offset);
  if (!sane(static_cast<int>(scalePermille), static_cast<int>(offsetPx))) return false;
  out = Axis{static_cast<int16_t>(scalePermille), static_cast<int16_t>(offsetPx)};
  return true;
}

// Which way the screen is turned on the panel. The calibration is stored on the
// panel's own axes, so it holds however the screen is turned.
enum class Rotation : uint8_t { Portrait, PortraitInverted, LandscapeClockwise, LandscapeCounterClockwise };

// A point on the panel's axes, as a point on the screen as it is turned.
constexpr void screenFromPanel(Rotation rotation, int panelWidth, int panelHeight, int panelX, int panelY, int& x,
                               int& y) {
  switch (rotation) {
    case Rotation::Portrait:
      x = panelHeight - 1 - panelY;
      y = panelX;
      break;
    case Rotation::PortraitInverted:
      x = panelY;
      y = panelWidth - 1 - panelX;
      break;
    case Rotation::LandscapeClockwise:
      x = panelWidth - 1 - panelX;
      y = panelHeight - 1 - panelY;
      break;
    case Rotation::LandscapeCounterClockwise:
      x = panelX;
      y = panelY;
      break;
  }
}

// The reverse: a point on the screen, on the panel's axes.
constexpr void panelFromScreen(Rotation rotation, int panelWidth, int panelHeight, int x, int y, int& panelX,
                               int& panelY) {
  switch (rotation) {
    case Rotation::Portrait:
      panelX = y;
      panelY = panelHeight - 1 - x;
      break;
    case Rotation::PortraitInverted:
      panelX = panelWidth - 1 - y;
      panelY = x;
      break;
    case Rotation::LandscapeClockwise:
      panelX = panelWidth - 1 - x;
      panelY = panelHeight - 1 - y;
      break;
    case Rotation::LandscapeCounterClockwise:
      panelX = x;
      panelY = y;
      break;
  }
}

}  // namespace touch_calibration
