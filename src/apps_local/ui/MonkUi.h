#pragma once
// The CrossMonk look: flat paper, 2 px ink outlines, pill-shaped controls and
// round icon chips. Screens ask `enabled` and draw their own CrossMonk variant;
// the stock looks are untouched when it is off.
#include <FreeInkUI.h>

#include <algorithm>

namespace monkui {
namespace fui = freeink::ui;
inline bool enabled = false;
inline constexpr auto ink = fui::Paint::solid(fui::Color::Black);
inline constexpr auto paper = fui::Paint::solid(fui::Color::White);
inline constexpr auto faded = fui::Paint::dither(fui::Color::DarkGray);
inline constexpr uint8_t kLine = 2;   // outline weight
inline constexpr uint8_t kCard = 20;  // corner radius of cards and rows
inline constexpr int kChip = 32;      // diameter of an icon chip

// The radius that turns a box into a pill.
inline uint8_t pill(fui::Rect box) {
  return static_cast<uint8_t>(std::min(120, std::min(int(box.width), int(box.height)) / 2));
}
inline fui::Point at(int x, int y) { return {static_cast<int16_t>(x), static_cast<int16_t>(y)}; }

// Outlined control that fills with ink when selected or pressed. `filled`
// starts from ink instead (the main action of a screen).
inline fui::StyleSet controlStyles(uint8_t radius, bool filled = false) {
  fui::StyleSet s;
  s.explicitlySet = true;
  s.normal.background = filled ? ink : paper;
  s.normal.foreground = filled ? paper : ink;
  s.normal.border = ink;
  s.normal.borderWidth = kLine;
  s.normal.radius = radius;
  s.selected = s.focused = s.active = s.disabled = s.normal;
  s.selected.background = s.active.background = filled ? paper : ink;
  s.selected.foreground = s.active.foreground = filled ? ink : paper;
  s.focused.background = paper;
  s.focused.foreground = ink;
  s.focused.borderWidth = 4;
  s.disabled.background = paper;
  s.disabled.border = s.disabled.foreground = faded;
  return s;
}

// Round ink chip that carries a paper glyph; returns the square to draw into.
inline fui::Rect chip(fui::DrawTarget& target, int x, int y, bool inverted = false, int size = kChip) {
  const auto box = fui::makeRect(x, y, size, size);
  target.fill(box, inverted ? paper : ink, static_cast<uint8_t>(size / 2));
  return box;
}
inline void chevron(fui::DrawTarget& target, int cx, int cy, int direction, fui::Paint paint, int size = 6) {
  target.line(at(cx - direction * size / 2, cy - size), at(cx + direction * size / 2, cy), 3, paint);
  target.line(at(cx + direction * size / 2, cy), at(cx - direction * size / 2, cy + size), 3, paint);
}
inline void check(fui::DrawTarget& target, fui::Rect box, fui::Paint paint) {
  const int cx = box.x + box.width / 2, cy = box.y + box.height / 2, u = std::max(3, int(box.width) / 8);
  target.line(at(cx - 2 * u, cy), at(cx - u / 2, cy + u + u / 2), 3, paint);
  target.line(at(cx - u / 2, cy + u + u / 2), at(cx + 2 * u, cy - u - u / 2), 3, paint);
}
}  // namespace monkui
