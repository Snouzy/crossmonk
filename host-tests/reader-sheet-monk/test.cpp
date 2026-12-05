// The CrossMonk reader sheet: same controls as the stock sheet, drawn in the
// CrossMonk look (pills, round icon chips, - / + steppers with a notch scale).
// Pass a folder as first argument to also get PBM previews of every tab.
#include <FreeInkUIDisplayTarget.h>
#include <I18n.h>

#include <array>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "../../src/apps_local/readertext/ReaderTextSheet.h"
#include "../../src/apps_local/ui/MonkUi.h"
#include "../../src/apps_local/ui/ToyboxScreen.h"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#include "../../src/apps_local/ui/fonts/ui_prose_10.h"
#include "../../src/apps_local/ui/fonts/ui_prose_14.h"
#pragma GCC diagnostic pop

namespace fui = freeink::ui;
namespace {
int checks = 0;
int failures = 0;
#define CHECK(expr)                                  \
  do {                                               \
    ++checks;                                        \
    if (!(expr)) {                                   \
      ++failures;                                    \
      std::printf("FAIL %d: %s\n", __LINE__, #expr); \
    }                                                \
  } while (0)

// The firmware's own Noto Sans interface cuts, as the Picco shows them.
struct FontBridge {
  std::array<fui::FontGlyph, 95> glyphs{};
  fui::BitmapFont font{};
  explicit FontBridge(const EpdFontData& source) {
    for (size_t n = 0; n < glyphs.size(); ++n) {
      const EpdGlyph& g = source.glyph[n];
      glyphs[n] = {static_cast<uint16_t>(g.dataOffset),
                   g.width,
                   g.height,
                   static_cast<uint8_t>(fp4::toPixel(g.advanceX)),
                   static_cast<int8_t>(g.left),
                   static_cast<int8_t>(-g.top)};
    }
    font = {source.bitmap, glyphs.data(), 32, 126, source.advanceY, static_cast<uint8_t>(source.ascender), 64, 64, 1};
  }
};

fui::DeviceContext makeDevice(fui::DisplayTarget& target) {
  auto d = target.deviceContext();
  d.hasTouch = true;
  return d;
}

using Control = std::pair<int, int>;

struct Canvas {
  int width, height;
  std::vector<uint8_t> pixels;
  FontBridge small{ui_prose_10}, body{ui_prose_14};
  fui::DisplayTarget target;
  fui::DeviceContext device;
  fui::InputSnapshot input{};
  toybox::Interactions interactions;
  toybox::Frame frame;
  toybox::Screen screen;

  Canvas(int w, int h)
      : width(w),
        height(h),
        pixels((w + 7) / 8 * h, 255),
        target(pixels.data(), w, h, (w + 7) / 8, fui::Orientation::LandscapeCounterClockwise),
        device(makeDevice(target)),
        frame(target, device, input, interactions),
        screen(frame) {
    for (fui::FontId slot : {0, 3, 4}) target.setFont(slot, small.font);
    for (fui::FontId slot : {1, 2}) target.setFont(slot, body.font);
  }

  std::set<Control> controls() const {
    std::set<Control> found;
    for (size_t n = 0; n < interactions.count(); ++n)
      found.insert({int(interactions.data()[n].action), int(interactions.data()[n].value)});
    return found;
  }

  const fui::Rect* rectOf(int action, int value) const {
    for (size_t n = 0; n < interactions.count(); ++n)
      if (interactions.data()[n].action == action && interactions.data()[n].value == value)
        return &interactions.data()[n].rect;
    return nullptr;
  }

  void write(const std::string& path) const {
    FILE* file = std::fopen(path.c_str(), "wb");
    if (!file) {
      std::perror(path.c_str());
      std::exit(2);
    }
    std::fprintf(file, "P4\n%d %d\n", width, height);
    for (const auto byte : pixels) std::fputc(byte ^ 255, file);
    std::fclose(file);
  }
};

const char* const kChapters[] = {"Down the Rabbit-Hole", "The Pool of Tears", "A Caucus-Race and a Long Tale",
                                 "The Rabbit Sends in a Little Bill", "Advice from a Caterpillar", "Pig and Pepper"};
const char* const kMore[] = {"Text style", "Search", "Bookmark", "Go to", "Highlights", "Statistics",
                             "Mark as read", "Dictionary", "Refresh"};

readertext::Model modelFor(int tab) {
  readertext::Model model;
  model.tab = tab;
  model.contentsAvailable = true;
  model.family = "Noto Serif";
  model.alignment = "Justify";
  model.spacingLabel = "Normal";
  model.size = 14;
  model.sizeIndex = 1;
  model.marginIndex = 2;
  model.margin = 15;
  model.listCount = tab == 2 ? 6 : 9;
  model.currentChapter = 1;
  model.listLabel = [](const void* context, int index, char* out, size_t size) {
    std::snprintf(out, size, "%s", (context ? kChapters : kMore)[index]);
  };
  model.listContext = tab == 2 ? &kChapters : nullptr;
  return model;
}

void paintPage(Canvas& c) {
  for (int line = 0; line < 9; ++line)
    c.target.text(fui::makeRect(24, 20 + line * 30, 432, 30), "Alice was beginning to get very tired of", {});
}


const char* const kFonts[] = {"Noto Serif", "Noto Sans", "Ubuntu", "Bookerly", "Literata",
                              "Atkinson Hyperlegible", "Open Dyslexic", "Lora"};

struct Scenario {
  const char* name;
  readertext::Model model;
};

std::vector<Scenario> scenarios() {
  std::vector<Scenario> all = {{"font", modelFor(0)}, {"layout", modelFor(1)}, {"contents", modelFor(2)},
                               {"more", modelFor(3)}};
  auto advanced = modelFor(1);
  advanced.layoutPage = 1;
  advanced.paragraphs = true;
  all.push_back({"layout-2", advanced});
  auto families = modelFor(0);
  families.view = readertext::SheetView::Families;
  families.fontCount = 8;
  families.fontSelected = 1;
  families.fontLabel = [](const void*, int index) { return kFonts[index]; };
  all.push_back({"families", families});
  auto style = modelFor(3);
  style.view = readertext::SheetView::Style;
  style.hyphenation = true;
  all.push_back({"style", style});
  // The global text settings show the same page with "use as defaults" under it.
  auto globalStyle = style;
  globalStyle.standalone = globalStyle.globalSettings = true;
  all.push_back({"style-global", globalStyle});
  // At both ends of a scale: the button that can go no further is not a target.
  auto bold = modelFor(0);
  bold.bold = true;
  bold.sizeIndex = bold.sizeCount - 1;
  all.push_back({"font-bold-largest", bold});
  return all;
}

}  // namespace

int main(int argc, char** argv) {
  for (const auto& scenario : scenarios()) {
    readertext::Work work;
    const auto& model = scenario.model;
    monkui::enabled = false;
    Canvas stock(480, 800);
    paintPage(stock);
    readertext::build(stock.screen, model, work);

    monkui::enabled = true;
    Canvas monk(480, 800);
    paintPage(monk);
    const auto before = monk.pixels;
    readertext::build(monk.screen, model, work);
    monkui::enabled = false;

    // Nothing the stock sheet lets the reader do is lost, and nothing is added
    // that the activities do not handle.
    CHECK(monk.controls() == stock.controls());
    // It really is another drawing.
    CHECK(monk.pixels != stock.pixels);

    // The book stays visible and untouched above the sheet.
    const auto sheet = readertext::sheetRect(monk.device);
    const int stride = (monk.width + 7) / 8;
    bool pageKept = true;
    for (int n = 0; n < sheet.y * stride; ++n) pageKept = pageKept && monk.pixels[n] == before[n];
    CHECK(pageKept);

    // One tap = one control: targets are finger-sized, on screen, and a tap in
    // the middle of one reaches it.
    CHECK(!monk.interactions.overflowed());
    for (size_t n = 0; n < monk.interactions.count(); ++n) {
      const auto& slot = monk.interactions.data()[n];
      const auto& r = slot.rect;
      CHECK(r.x >= 0 && r.y >= 0 && r.right() <= monk.width && r.bottom() <= monk.height);
      CHECK(r.width >= 48 && r.height >= 44);
      fui::InputSnapshot tap;
      tap.touchReleased = true;
      tap.touchX = static_cast<int16_t>(r.x + r.width / 2);
      tap.touchY = static_cast<int16_t>(r.y + r.height / 2);
      const auto event = monk.interactions.route(tap);
      CHECK(event.action == slot.action && event.value == slot.value);
    }

    // - and + sit at the two ends of their row, 56 x 48 at least.
    static constexpr int pairs[][2] = {{readertext::SizeDown, readertext::SizeUp},
                                       {readertext::SpacingDown, readertext::SpacingUp},
                                       {readertext::MarginDown, readertext::MarginUp}};
    for (const auto& pair : pairs) {
      const auto* down = monk.rectOf(6, pair[0]);
      const auto* up = monk.rectOf(6, pair[1]);
      // At the end of a scale one of the two is absent, as in the stock sheet.
      if (!down || !up) continue;
      CHECK(down->width >= 56 && down->height >= 48 && up->width >= 56 && up->height >= 48);
      CHECK(down->y == up->y && down->right() < up->x);
    }

    if (argc > 1) {
      monk.write(std::string(argv[1]) + "/monk-" + scenario.name + ".pbm");
      stock.write(std::string(argv[1]) + "/stock-" + scenario.name + ".pbm");
    }
  }

  // Layouts the CrossMonk sheet does not draw yet stay exactly the stock ones.
  for (int kind = 0; kind < 2; ++kind) {
    readertext::Work work;
    auto model = modelFor(1);
    model.fixed = kind == 1;
    const int w = kind == 0 ? 800 : 480, h = kind == 0 ? 480 : 800;
    Canvas stock(w, h), monk(w, h);
    readertext::build(stock.screen, model, work);
    monkui::enabled = true;
    readertext::build(monk.screen, model, work);
    monkui::enabled = false;
    CHECK(monk.pixels == stock.pixels);
    CHECK(monk.controls() == stock.controls());
  }
  std::printf("reader sheet (CrossMonk look): %d checks, %d failed\n", checks, failures);
  return failures ? 1 : 0;
}
