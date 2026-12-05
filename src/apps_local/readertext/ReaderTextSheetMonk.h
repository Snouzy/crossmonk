#pragma once
// The reader sheet in the CrossMonk look. Included at the end of
// ReaderTextSheetImpl.h: it draws the same controls, with the same action
// values and the same paging maths, so the three activities that drive the
// sheet need no change. It returns false for the layouts it does not draw yet
// (landscape, fixed-layout books); the stock sheet then draws them.
#include "../ui/MonkUi.h"

namespace readertext {
namespace monk {
namespace fui = freeink::ui;
using monkui::at;
using monkui::ink;
using monkui::paper;

// A setting is its heading (chip, name, value) and, right under it, a 48 px
// row of controls.
inline constexpr int kControlTop = monkui::kChip + 6;
inline constexpr int kSettingHeight = kControlTop + 48;

enum class Glyph : uint8_t { Family, Size, Weight, Spacing, Margin, Alignment, Word, Character, Indent, Paragraph };

inline fui::Paint paintOf(fui::Color color) {
  return color == fui::Color::DarkGray ? monkui::faded : fui::Paint::solid(color);
}
inline void put(fui::DrawTarget& target, fui::Rect box, const char* text, fui::FontId font,
                fui::TextAlign align = fui::TextAlign::Left, fui::Color color = fui::Color::Black, bool bold = false) {
  fui::TextStyle style;
  style.font = font;
  style.align = align;
  style.color = color;
  style.bold = bold;
  style.maxLines = 1;
  target.text(toybox::inkCentred(target, box, style), text, style);
}
// Up to two lines, centred as a block in the box.
inline void putWrapped(fui::DrawTarget& target, fui::Rect box, const char* text, fui::FontId font, fui::Color color) {
  fui::TextStyle style;
  style.font = font;
  style.color = color;
  const int line = target.lineHeight(font);
  style.maxLines = static_cast<uint8_t>(std::clamp(int(box.height) / std::max(1, line), 1, 2));
  int lines = 0;
  fui::layoutText(target, box, text, style, [&](const char*, fui::Rect) { ++lines; });
  const int height = std::min(int(box.height), std::max(1, lines) * line);
  target.text(fui::makeRect(box.x, box.y + (box.height - height) / 2, box.width, height), text, style);
}

// Setting pictograms, drawn for a 32 px chip.
inline void glyph(fui::DrawTarget& target, fui::Rect chip, Glyph kind, fui::Paint paint) {
  const int x = chip.x, y = chip.y;
  const auto bar = [&](int dx, int dy, int w, int h = 2) { target.fill(fui::makeRect(x + dx, y + dy, w, h), paint); };
  switch (kind) {
    case Glyph::Family:
      target.bitmap(chip.inset({5, 5, 5, 5}), fui::bitmapFromIcon(icon_reader_text_24), fui::BitmapMode::Contain,
                    paint);
      break;
    case Glyph::Size:
    case Glyph::Weight: {
      // A letter says it best: A for the size, a bold B for the weight.
      fui::TextStyle style;
      style.font = pixelui::kSmall;
      style.align = fui::TextAlign::Center;
      style.color = fui::Color::White;
      style.bold = kind == Glyph::Weight;
      target.text(toybox::inkCentred(target, chip, style), kind == Glyph::Size ? "A" : "B", style);
      break;
    }
    case Glyph::Spacing:
      bar(7, 8, 2, 16), bar(5, 8, 6), bar(5, 22, 6);
      bar(14, 9, 12), bar(14, 15, 12), bar(14, 21, 12);
      break;
    case Glyph::Margin:
      target.stroke(fui::makeRect(x + 7, y + 7, 18, 18), paint, 2);
      bar(12, 12, 8, 8);
      break;
    case Glyph::Alignment:
      bar(7, 9, 18), bar(7, 13, 12), bar(7, 17, 18), bar(7, 21, 12);
      break;
    case Glyph::Word:
      bar(6, 11, 8, 10), bar(18, 11, 8, 10);
      break;
    case Glyph::Character:
      bar(7, 10, 3, 12), bar(14, 10, 3, 12), bar(21, 10, 3, 12);
      break;
    case Glyph::Indent:
      bar(13, 10, 12), bar(7, 15, 18), bar(7, 20, 18);
      break;
    case Glyph::Paragraph:
      bar(7, 8, 18), bar(7, 12, 18), bar(7, 20, 18), bar(7, 24, 18);
      break;
  }
}

// What colour to draw over a control, given its state.
template <typename Screen>
fui::Color over(Screen& screen, fui::ActionId action, int control, bool enabled = true, bool selected = false) {
  if (!enabled) return fui::Color::DarkGray;
  const auto state = screen.frame().stateFor(action, control);
  if (fui::hasState(state, fui::StateActive)) return selected ? fui::Color::Black : fui::Color::White;
  if (fui::hasState(state, fui::StateFocused)) return fui::Color::Black;
  return selected ? fui::Color::White : fui::Color::Black;
}

// A control the stock sheet draws as an SDK button: same action, value and
// focus behaviour, CrossMonk shape.
template <typename Screen>
void press(Screen& screen, Work& work, fui::Rect box, const char* label, int control, uint8_t radius,
           bool enabled = true, bool selected = false, bool filled = false, fui::ActionId action = 6,
           fui::Insets hitPadding = {}, bool outlined = true) {
  work.button = {};
  auto& p = work.button;
  p.styles = monkui::controlStyles(radius, filled);
  if (!outlined) p.styles.normal.borderWidth = p.styles.selected.borderWidth = p.styles.disabled.borderWidth = 0;
  p.radius = radius;
  p.action = enabled ? action : fui::NO_ACTION;
  p.value = static_cast<int16_t>(control);
  p.label = label;
  p.text.font = pixelui::kSmall;
  p.text.align = fui::TextAlign::Center;
  p.text.bold = filled;
  p.minTouchSize = 0;
  p.hitPadding = hitPadding;
  p.state = !enabled ? fui::StateDisabled : selected ? fui::StateSelected : fui::StateNormal;
  screen.button(p, box);
}

// A row or card the stock sheet registers as a plain touch target.
template <typename Screen>
fui::Color surface(Screen& screen, fui::Rect box, int control, bool selected = false, uint8_t radius = monkui::kCard) {
  auto& target = screen.target();
  target.fill(box, selected ? ink : paper, radius);
  if (!selected) target.stroke(box, ink, monkui::kLine, radius);
  if (fui::hasState(screen.frame().stateFor(6, control), fui::StateFocused)) {
    target.stroke(box, ink, 4, radius);
    if (selected) target.stroke(box.inset({4, 4, 4, 4}), paper, 2, static_cast<uint8_t>(std::max(0, radius - 4)));
  }
  screen.frame().hit(box, 6, control, fui::InputTouch);
  return selected ? fui::Color::White : fui::Color::Black;
}

// Chip, name of the setting, and its current value written out.
template <typename Screen>
void heading(Screen& screen, fui::Rect box, Glyph kind, const char* label, const char* value) {
  auto& target = screen.target();
  glyph(target, monkui::chip(target, box.x, box.y), kind, paper);
  // The value takes the room it needs, the name gets the rest.
  fui::TextStyle valueStyle;
  valueStyle.font = pixelui::kSmall;
  valueStyle.bold = true;
  const int valueWidth =
      value && *value ? std::min(box.width / 2, target.measureText(valueStyle.font, value, valueStyle).width + 12) : 0;
  put(target, fui::makeRect(box.x + 42, box.y, box.width - 42 - valueWidth - 8, monkui::kChip), label,
      pixelui::kSmall);
  if (valueWidth)
    put(target, fui::makeRect(box.right() - valueWidth, box.y, valueWidth, monkui::kChip), value, pixelui::kSmall,
        fui::TextAlign::Right, fui::Color::Black, true);
}

// - and + at the two ends, one notch per step between them: passed steps are
// filled, the current one is the large knob.
template <typename Screen>
void stepper(Screen& screen, Work& work, fui::Rect box, Glyph kind, const char* label, const char* value, int current,
             int count, int down, int up) {
  auto& target = screen.target();
  heading(screen, box, kind, label, value);
  const int y = box.y + kControlTop;
  const auto minus = fui::makeRect(box.x, y, 56, 48), plus = fui::makeRect(box.right() - 56, y, 56, 48);
  press(screen, work, minus, "", down, 24, current > 0);
  press(screen, work, plus, "", up, 24, current < count - 1);
  const auto minusPaint = paintOf(over(screen, 6, down, current > 0));
  const auto plusPaint = paintOf(over(screen, 6, up, current < count - 1));
  target.fill(fui::makeRect(minus.x + 20, minus.y + 22, 16, 3), minusPaint);
  target.fill(fui::makeRect(plus.x + 20, plus.y + 22, 16, 3), plusPaint);
  target.fill(fui::makeRect(plus.x + 26, plus.y + 16, 3, 16), plusPaint);
  const int cells = std::clamp(count, 1, 15);
  const int left = minus.right() + 12, span = plus.x - 12 - left, cy = y + 24;
  int knob = 0;
  for (int n = 0; n < cells; ++n)
    if (n * count / cells <= current) knob = n;
  for (int n = 0; n < cells; ++n) {
    const int cx = left + (2 * n + 1) * span / (2 * cells);
    if (n == knob)
      target.fill(fui::makeRect(cx - 11, cy - 11, 22, 22), ink, 11);
    else if (n < knob)
      target.fill(fui::makeRect(cx - 5, cy - 5, 10, 10), ink, 5);
    else
      target.stroke(fui::makeRect(cx - 5, cy - 5, 10, 10), ink, 2, 5);
  }
}

template <typename Screen>
void alignment(Screen& screen, Work& work, fui::Rect box, int current, const char* value) {
  auto& target = screen.target();
  heading(screen, box, Glyph::Alignment, tr(STR_ALIGNMENT), value);
  const auto band = fui::makeRect(box.x, box.y + kControlTop, box.width, 48);
  static constexpr int actions[] = {AlignmentJustify, AlignmentLeft, AlignmentCenter, AlignmentRight, AlignmentBook};
  const int width = (band.width - 8) / 5;
  for (int n = 0; n < 5; ++n) {
    const auto option = fui::makeRect(band.x + 4 + n * width, band.y + 4, width, 40);
    press(screen, work, option, "", actions[n], 20, true, n == current, false, 6, fui::Insets{4, 0, 4, 0}, false);
    const auto paint = paintOf(over(screen, 6, actions[n], true, n == current));
    const int cx = option.x + width / 2;
    if (n == 4) {
      target.bitmap(fui::makeRect(cx - 12, option.y + 8, 24, 24), fui::bitmapFromIcon(icon_book_24),
                    fui::BitmapMode::Contain, paint);
      continue;
    }
    for (int line = 0; line < 4; ++line) {
      const int w = n == 0 || line % 2 == 0 ? 24 : 15;
      const int x = n == 2 ? cx - w / 2 : n == 3 ? cx + 12 - w : cx - 12;
      target.fill(fui::makeRect(x, option.y + 10 + line * 6, w, 2), paint);
    }
  }
  target.stroke(band, ink, monkui::kLine, 24);
}

// Label on the left, a switch on the right; the whole row is the target.
template <typename Screen>
void toggle(Screen& screen, fui::Rect box, Glyph kind, bool chipped, const char* label, int control, bool on) {
  auto& target = screen.target();
  surface(screen, box, control);
  int textLeft = box.x + 16;
  if (chipped) {
    glyph(target, monkui::chip(target, box.x + 12, box.y + (box.height - monkui::kChip) / 2), kind, paper);
    textLeft = box.x + 54;
  }
  const auto track = fui::makeRect(box.right() - 68, box.y + (box.height - 30) / 2, 52, 30);
  putWrapped(target, fui::makeRect(textLeft, box.y + 4, track.x - textLeft - 10, box.height - 8), label,
             pixelui::kSmall, fui::Color::Black);
  if (on) {
    target.fill(track, ink, 15);
    target.fill(fui::makeRect(track.right() - 26, track.y + 4, 22, 22), paper, 11);
  } else {
    target.stroke(track, ink, monkui::kLine, 15);
    target.fill(fui::makeRect(track.x + 6, track.y + 6, 18, 18), ink, 9);
  }
}

// "Use as defaults": the switch, and an (i) that explains it. Three targets,
// as in the stock sheet: the name, the (i), the switch.
template <typename Screen>
void defaultsRow(Screen& screen, fui::Rect box, bool on) {
  auto& target = screen.target();
  target.stroke(box, ink, monkui::kLine, monkui::kCard);
  const auto switchZone = fui::makeRect(box.right() - 76, box.y, 76, box.height);
  const auto info = fui::makeRect(switchZone.x - 52, box.y, 52, box.height);
  const auto name = fui::makeRect(box.x, box.y, info.x - box.x, box.height);
  putWrapped(target, fui::makeRect(name.x + 16, name.y + 4, name.width - 20, name.height - 8),
             tr(STR_TEXT_COPY_DEFAULTS), pixelui::kSmall, fui::Color::Black);
  const auto circle = fui::makeRect(info.x + 12, info.y + (info.height - 28) / 2, 28, 28);
  target.stroke(circle, ink, monkui::kLine, 14);
  target.fill(fui::makeRect(circle.x + 12, circle.y + 12, 3, 10), ink);
  target.fill(fui::makeRect(circle.x + 12, circle.y + 6, 3, 3), ink);
  const auto track = fui::makeRect(switchZone.x + 8, box.y + (box.height - 30) / 2, 52, 30);
  if (on) {
    target.fill(track, ink, 15);
    target.fill(fui::makeRect(track.right() - 26, track.y + 4, 22, 22), paper, 11);
  } else {
    target.stroke(track, ink, monkui::kLine, 15);
    target.fill(fui::makeRect(track.x + 6, track.y + 6, 18, 18), ink, 9);
  }
  if (fui::hasState(screen.frame().stateFor(6, CopyDefaults), fui::StateFocused))
    target.stroke(box, ink, 4, monkui::kCard);
  if (fui::hasState(screen.frame().stateFor(6, DefaultsInfo), fui::StateFocused))
    target.stroke(circle, ink, 4, 14);
  screen.frame().hit(name, 6, CopyDefaults, fui::InputTouch);
  screen.frame().hit(switchZone, 6, CopyDefaults, fui::InputTouch);
  screen.frame().hit(info, 6, DefaultsInfo, fui::InputTouch);
}

template <typename Screen>
void pager(Screen& screen, Work& work, fui::Rect band, int page, int pages, int previous, int next) {
  auto& target = screen.target();
  const int width = 56, height = std::min(44, int(band.height)), middle = 96;
  const int x = band.x + (band.width - 2 * width - middle) / 2, y = band.y + (band.height - height) / 2;
  const auto before = fui::makeRect(x, y, width, height), after = fui::makeRect(x + width + middle, y, width, height);
  press(screen, work, before, "", previous, 22, page > 1);
  press(screen, work, after, "", next, 22, page < pages);
  monkui::chevron(target, before.x + width / 2, y + height / 2, -1, paintOf(over(screen, 6, previous, page > 1)));
  monkui::chevron(target, after.x + width / 2, y + height / 2, 1, paintOf(over(screen, 6, next, page < pages)));
  char label[24];
  std::snprintf(label, sizeof(label), "%d / %d", page, pages);
  put(target, fui::makeRect(before.right(), y, middle, height), label, pixelui::kSmall, fui::TextAlign::Center);
}

// A back pill and the title of a sub-page.
template <typename Screen>
void subHeading(Screen& screen, Work& work, fui::Rect band, const char* title, int back) {
  const auto pill = fui::makeRect(band.x, band.y + (band.height - 44) / 2, 56, 44);
  press(screen, work, pill, "", back, 22);
  monkui::chevron(screen.target(), pill.x + 28, pill.y + 22, -1, paintOf(over(screen, 6, back)));
  put(screen.target(), fui::makeRect(band.x + 68, band.y, band.width - 68, band.height), title, pixelui::kSmall,
      fui::TextAlign::Left, fui::Color::Black, true);
}

template <typename Screen>
bool build(Screen& screen, const Model& model, Work& work) {
  if (screen.device().width > screen.device().height || model.fixed) return false;
  const bool families = model.view == SheetView::Families;
  const bool style = !families && model.tab == 3 && model.view == SheetView::Style;
  auto& target = screen.target();
  const auto rect = sheetRect(screen.device(), model.fixed, model.minTop);
  fui::SheetProps sheet;
  sheet.anchor = fui::SheetEdge::Bottom;
  sheet.radius = 24;
  sheet.ruleWidth = monkui::kLine;
  sheet.grabberHeight = sheet.grabberMargin = sheet.grabberInset = 0;
  sheet.dismissAction = 1;
  screen.sheet(sheet, rect.height);
  screen.insetContent(fui::Insets{4, 10, 8, 10});
  const int gap = kSectionGap;

  const auto grip = screen.takeTop(28);
  target.fill(fui::makeRect(grip.x + grip.width / 2 - 24, grip.y + 11, 48, 5), ink, 2);
  screen.frame().hit(fui::makeRect(grip.x, grip.bottom() - 44, grip.width, 44), 1, 0, fui::InputTouch);

  const auto doneBand = screen.takeBottom(52, gap);
  pixelui::copyNatural(work.label, sizeof(work.label), tr(STR_DONE));
  press(screen, work, doneBand, work.label, 0, 26, true, false, true, 1);

  if (families) {
    subHeading(screen, work, screen.takeTop(52, gap), tr(STR_TEXT_FONT_FAMILY), FontBack);
    const int capacity = fontRowsPerPage(screen.device(), model.minTop);
    const int pages = std::max(1, (model.fontCount + capacity - 1) / capacity);
    pager(screen, work, screen.takeBottom(44, gap), model.fontPage + 1, pages, FontPrevious, FontNext);
    const auto list = screen.body();
    const int first = model.fontPage * capacity;
    const int rowHeight = std::min(int(kFontRowHeight), int(list.height) / std::max(1, capacity));
    for (int n = 0; n < capacity && first + n < model.fontCount; ++n) {
      const int index = first + n;
      const bool selected = index == model.fontSelected;
      const auto row = fui::makeRect(list.x, list.y + n * rowHeight, list.width, rowHeight - 8);
      press(screen, work, row, "", FontPick + index, monkui::kCard, true, selected);
      const auto color = over(screen, 6, FontPick + index, true, selected);
      put(target, fui::makeRect(row.x + 18, row.y, row.width - 64, row.height),
          model.fontLabel ? model.fontLabel(model.fontContext, index) : "", 4, fui::TextAlign::Left, color, selected);
      if (selected) monkui::check(target, fui::makeRect(row.right() - 44, row.y + (row.height - 24) / 2, 24, 24),
                                  paintOf(color));
    }
    return true;
  }

  // Tabs: icon over label, the current one in ink.
  {
    static constexpr StrId names[] = {StrId::STR_FONT, StrId::STR_LAYOUT, StrId::STR_TOOL_CONTENTS,
                                      StrId::STR_TOOL_MORE};
    static constexpr int order[] = {2, 0, 1, 3};
    const freeink::Icon* const icons[] = {&icon_reader_text_24, &icon_file_text_24, &icon_reader_contents_24,
                                          &icon_reader_more_24};
    int shown[4], count = 0;
    for (int n : order)
      if (n != 2 || model.contentsAvailable) shown[count++] = n;
    const auto band = screen.takeTop(72, gap);
    const int width = (band.width - 8) / std::max(1, count);
    for (int i = 0; i < count; ++i) {
      const int n = shown[i];
      const bool current = model.tab == n;
      const auto segment = fui::makeRect(band.x + 4 + i * width, band.y + 4, width, band.height - 8);
      if (current) target.fill(segment, ink, monkui::kCard);
      const auto color = current ? fui::Color::White : fui::Color::Black;
      target.bitmap(fui::makeRect(segment.x + (width - 24) / 2, segment.y + 6, 24, 24), fui::bitmapFromIcon(*icons[n]),
                    fui::BitmapMode::Contain, paintOf(color));
      pixelui::copyNatural(work.tabLabels[i], sizeof(work.tabLabels[i]), I18N.get(names[n]));
      put(target, fui::makeRect(segment.x, segment.y + 32, width, 28), work.tabLabels[i], pixelui::kSmall,
          fui::TextAlign::Center, color, current);
      screen.frame().hit(fui::makeRect(segment.x, band.y, width, band.height), 2, n, fui::InputTouch);
    }
    target.stroke(band, ink, monkui::kLine, 24);
  }

  if (style) {
    if (model.standalone)
      defaultsRow(screen, screen.takeBottom(64, gap), model.useDefaults);
    else
      subHeading(screen, work, screen.takeTop(44, gap), tr(STR_STYLE), StyleBack);
    const auto area = screen.body();
    static constexpr StrId labels[] = {StrId::STR_FOCUS_READING, StrId::STR_HYPHENATION, StrId::STR_EMBEDDED_STYLE,
                                       StrId::STR_TEXT_AA};
    const bool checks[] = {model.focus, model.hyphenation, model.embedded, model.antialiasing};
    const int height = std::min(72, (int(area.height) - 3 * gap) / 4);
    for (int n = 0; n < 4; ++n) {
      pixelui::copyNatural(work.label, sizeof(work.label), I18N.get(labels[n]));
      toggle(screen, fui::makeRect(area.x, area.y + n * (height + gap), area.width, height), Glyph::Paragraph, false,
             work.label, Focus + n, checks[n]);
    }
    return true;
  }

  if (model.tab == 2 || model.tab == 3) {
    const int capacity = sheetRowsPerPage(screen.device(), model.fixed, model.tab);
    const int pages = std::max(1, (model.listCount + capacity - 1) / capacity);
    const int page = std::clamp(model.listPage, 0, pages - 1);
    if (model.tab == 2 || pages > 1) {
      const auto band = screen.takeBottom(44, gap);
      pager(screen, work, band, page + 1, pages, SheetPrevious, SheetNext);
      if (model.tab == 2)
        press(screen, work, fui::makeRect(band.right() - 84, band.y, 84, band.height), tr(STR_READER_ALL_CHAPTERS),
              AllChapters, 22);
    }
    if (model.tab == 2) {
      const auto title = screen.takeTop(30, 10);
      put(target, fui::makeRect(title.x + 4, title.y, title.width * 2 / 3, title.height), tr(STR_SELECT_CHAPTER),
          pixelui::kSmall, fui::TextAlign::Left, fui::Color::Black, true);
      std::snprintf(work.label, sizeof(work.label), tr(STR_READER_CHAPTERS), model.listCount);
      put(target, fui::makeRect(title.x + title.width * 2 / 3, title.y, title.width / 3 - 4, title.height), work.label,
          pixelui::kSmall, fui::TextAlign::Right);
    }
    const auto area = screen.body();
    if (!model.listCount) put(target, area, tr(STR_NO_CHAPTERS), pixelui::kSmall, fui::TextAlign::Center);
    const int rowGap = 10;
    const int height = std::max(1, (int(area.height) - (capacity - 1) * rowGap) / capacity);
    for (int n = 0; n < capacity && page * capacity + n < model.listCount; ++n) {
      const int index = page * capacity + n;
      work.label[0] = 0;
      if (model.listLabel) model.listLabel(model.listContext, index, work.label, sizeof(work.label));
      const auto box = fui::makeRect(area.x, area.y + n * (height + rowGap), area.width, height);
      const bool here = model.tab == 2 && index == model.currentChapter;
      const auto color = surface(screen, box, (model.tab == 2 ? ChapterPick : MorePick) + index, here);
      const int chipY = box.y + (height - monkui::kChip) / 2;
      if (model.tab == 2) {
        // Where the reader is: chapters behind are ticked, the current one is the ink card.
        const auto mark = fui::makeRect(box.x + 14, chipY, monkui::kChip, monkui::kChip);
        if (here) {
          target.fill(mark, paper, 16);
          target.fill(fui::makeRect(mark.x + 10, mark.y + 10, 12, 12), ink, 6);
        } else if (model.currentChapter >= 0 && index < model.currentChapter) {
          target.fill(mark, ink, 16);
          monkui::check(target, mark, paper);
        } else {
          target.stroke(mark, ink, monkui::kLine, 16);
        }
        putWrapped(target, fui::makeRect(box.x + 58, box.y + 4, box.width - 74, height - 8), work.label, 4, color);
      } else {
        const freeink::Icon* const icons[] = {&icon_reader_text_24, &extra_carnivoro_search_32,
                                              &icon_bookmark_32,    &icon_book_32,
                                              &icon_file_32,        &extra_chart_64,
                                              &icon_check_32,       &extra_dictionary_32,
                                              &icon_refresh_cw_32};
        const auto mark = monkui::chip(target, box.x + 14, chipY);
        target.bitmap(mark.inset({6, 6, 6, 6}), fui::bitmapFromIcon(*icons[std::clamp(index, 0, 8)]),
                      fui::BitmapMode::Contain, paper);
        putWrapped(target, fui::makeRect(box.x + 58, box.y + 4, box.width - 98, height - 8), work.label,
                   pixelui::kSmall, color);
        monkui::chevron(target, box.right() - 24, box.y + height / 2, 1, ink);
      }
    }
    return true;
  }

  const auto content = screen.body();
  if (model.tab == 0) {
    const auto family = fui::makeRect(content.x, content.y, content.width, 56);
    surface(screen, family, Family, false, 28);
    glyph(target, monkui::chip(target, family.x + 12, family.y + 12), Glyph::Family, paper);
    put(target, fui::makeRect(family.x + 54, family.y, family.width / 2 - 54, family.height), tr(STR_TEXT_FONT_FAMILY),
        pixelui::kSmall);
    put(target, fui::makeRect(family.x + family.width / 2, family.y, family.width / 2 - 44, family.height),
        model.family, 4, fui::TextAlign::Right, fui::Color::Black, true);
    monkui::chevron(target, family.right() - 24, family.y + family.height / 2, 1, ink);

    const auto size = fui::makeRect(content.x, family.bottom() + 22, content.width, kSettingHeight);
    std::snprintf(work.value, sizeof(work.value), "%d pt", model.size);
    monk::stepper(screen, work, size, Glyph::Size, tr(STR_TEXT_FONT_SIZE), work.value, model.sizeIndex, model.sizeCount,
            SizeDown, SizeUp);

    // Weight: two cards that show what they do.
    const int top = size.bottom() + 22;
    heading(screen, fui::makeRect(content.x, top, content.width, monkui::kChip), Glyph::Weight,
            tr(STR_TEXT_FONT_WEIGHT), model.bold ? tr(STR_TEXT_WEIGHT_BOLD) : tr(STR_TEXT_WEIGHT_REGULAR));
    const int cardTop = top + kControlTop;
    const int cardHeight = std::clamp(int(content.bottom()) - cardTop, 48, 120);
    const int cardWidth = (content.width - 12) / 2;
    for (int n = 0; n < 2; ++n) {
      const auto card = fui::makeRect(content.x + n * (cardWidth + 12), cardTop, cardWidth, cardHeight);
      const auto color = surface(screen, card, n == 0 ? WeightDown : WeightUp, model.bold == (n == 1));
      const int label = cardHeight >= 84 ? 28 : 0;
      fui::TextStyle sample;
      sample.font = pixelui::kTitle;
      sample.bold = n == 1;
      sample.align = fui::TextAlign::Center;
      sample.color = color;
      target.text(toybox::inkCentred(target, fui::makeRect(card.x, card.y + 6, card.width, card.height - 12 - label),
                                     sample),
                  "Aa", sample);
      if (label)
        put(target, fui::makeRect(card.x + 8, card.bottom() - label - 8, card.width - 16, label),
            n == 0 ? tr(STR_TEXT_WEIGHT_REGULAR) : tr(STR_TEXT_WEIGHT_BOLD), pixelui::kSmall, fui::TextAlign::Center,
            color);
    }
    return true;
  }

  // Layout: the stock paging, so the activities' page maths still holds.
  const int pagerHeight = 44;
  const int capacity = layoutCapacity(screen.device(), model.minTop, model.standalone);
  const int firstPages = (3 + capacity - 1) / capacity;
  const int pages = layoutPageCount(screen.device(), model.minTop, model.standalone);
  const int page = std::clamp(model.layoutPage, 0, pages - 1);
  const bool advanced = page >= firstPages;
  const int first = (advanced ? page - firstPages : page) * capacity;
  const int count = std::min(capacity, (advanced ? 4 : 3) - first);
  const int toggleHeight = 64;  // room for a two-line name
  static constexpr int advancedOrder[] = {5, 6, 3, 4};
  const auto itemAt = [&](int n) { return advanced ? advancedOrder[first + n] : first + n; };
  int used = pagerHeight;
  for (int n = 0; n < count; ++n) used += itemAt(n) == 5 ? toggleHeight : kSettingHeight;
  const int rowGap = std::clamp((int(content.height) - used) / std::max(1, count), 6, 26);
  pager(screen, work, fui::makeRect(content.x, content.bottom() - pagerHeight, content.width, pagerHeight), page + 1,
        pages, LayoutPrevious, LayoutNext);
  int y = content.y;
  for (int n = 0; n < count; ++n) {
    const int item = itemAt(n);
    const auto control = fui::makeRect(content.x, y, content.width, item == 5 ? toggleHeight : kSettingHeight);
    y = control.bottom() + rowGap;
    switch (item) {
      case 0:
        monk::stepper(screen, work, control, Glyph::Spacing, tr(STR_LINE_SPACING), model.spacingLabel, model.spacing,
                model.spacingCount, SpacingDown, SpacingUp);
        break;
      case 1:
        std::snprintf(work.value, sizeof(work.value), "%d", model.margin);
        monk::stepper(screen, work, control, Glyph::Margin, tr(STR_SCREEN_MARGIN), work.value, model.marginIndex,
                model.marginCount, MarginDown, MarginUp);
        break;
      case 2:
        monk::alignment(screen, work, control, model.alignmentIndex, model.alignment);
        break;
      case 3:
        std::snprintf(work.value, sizeof(work.value), "%d%%", model.wordSpacing);
        monk::stepper(screen, work, control, Glyph::Word, tr(STR_WORD_SPACING), work.value, (model.wordSpacing - 50) / 25, 7,
                WordDown, WordUp);
        break;
      case 4:
        std::snprintf(work.value, sizeof(work.value), "%+d", model.characterSpacing - 2);
        monk::stepper(screen, work, control, Glyph::Character, tr(STR_CHARACTER_SPACING), work.value,
                model.characterSpacing, 5, CharacterDown, CharacterUp);
        break;
      case 5:
        toggle(screen, control, Glyph::Paragraph, true, tr(STR_EXTRA_SPACING), Paragraphs, model.paragraphs);
        break;
      case 6:
        std::snprintf(work.value, sizeof(work.value), "%d", model.indent);
        monk::stepper(screen, work, control, Glyph::Indent, tr(STR_PARAGRAPH_INDENTATION),
                model.indent ? work.value : tr(STR_STATE_OFF), model.indent, 6, IndentDown, IndentUp);
        break;
    }
  }
  return true;
}
}  // namespace monk
}  // namespace readertext
