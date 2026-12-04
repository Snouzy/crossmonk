# CrossMonk

[Español](README.es.md) · [Installation](docs/install.md) · [Issues](https://github.com/Snouzy/crossmonk/issues)

![CrossMonk: reading, study and games](docs/images/overview.png)

CrossMonk is open-source e-reader firmware for the **BOOX Picco** and the
**Xteink X4 Pro** (both ESP32-S3). It combines EPUB reading, a library, reading
statistics, study tools, small apps and games.

CrossMonk is an independent project built on
[CrossNext 2.0.2](https://github.com/manuelx900/CrossNext/releases/tag/2.0.2) by manuelx900,
which is based on [CrossPoint 2.0.0](https://github.com/crosspoint-reader/crosspoint-reader/releases/tag/2.0.0)
with the app and game foundation of [CrossPlay 1.14.2](https://github.com/ma-r-s/crossplay/releases/tag/v1.14.2).
It is not CrossNext and its author does not support it: report CrossMonk
problems in [this repository](https://github.com/Snouzy/crossmonk/issues).

## What CrossMonk changes

- **BOOX Picco.** A `picco` build that installs in the device's application
  slot only. The vendor bootloader, partition table and System Recovery stay in
  place.
- **Controls that match the device.** On the Picco the two side keys are named
  volume up and volume down, the power button takes a short press, a hold and
  an optional double press, and the slide switch locks the touchscreen or
  switches the frontlight.
- **Reader.** Drag a text selection with the finger that started it, and look
  up short selections of several words in the dictionary.
- **X4 Pro display speed.** Screen planes are uploaded in large pieces, and
  frames that follow a finger use a shorter waveform.

## Devices

| Device | Build | State |
| --- | --- | --- |
| BOOX Picco | `picco` | Runs on the maintainer's device. A young port: no Bluetooth page turner yet, and no update from the device (see below). |
| Xteink X4 Pro | `gh_release_x4pro` | Builds. Not tried on a device since the display and hardware libraries were updated for the Picco. |

Do not install these builds on the Xteink X4 or X3.

## Install

There is no published release yet: build from source with
[PlatformIO](docs/contributing/getting-started.md).

### BOOX Picco

Back up the device's whole 16 MB flash with `esptool` before the first write.
That backup is the way back to the stock firmware.

```sh
pio run -e picco
python3 scripts/picco_flash.py .pio/build/picco/firmware.bin          # checks only, writes nothing
python3 scripts/picco_flash.py .pio/build/picco/firmware.bin --write  # checks, then writes the application slot
```

`picco_flash.py` refuses to write unless the device is a Picco with its stock
partition table and the image is a Picco build that fits. Reach the vendor's
System Recovery, which opens the USB link, by holding Power and Volume Up for
about ten seconds on the stock firmware, or by holding both volume keys while
CrossMonk starts. After the write, hold Power and choose Restart.

The Picco has a single application slot, so it cannot update itself online or
from the microSD: every update goes through USB.

### Xteink X4 Pro

Build `gh_release_x4pro` and follow [installation, factory flashing and OTA](docs/install.md).
That guide was written for CrossNext; its routes apply to an X4 Pro image
built from this repository.

### Resources on the microSD

Reading fonts, interface languages and app artwork come from the CrossNext 2.0.2
resource pack, `CrossNext-Resources.NEW.zip` on
[that release](https://github.com/manuelx900/CrossNext/releases/tag/2.0.2).
Unpack it at the microSD root. Back up the card first, including the hidden
`/.crosspoint/` folder: it holds reading progress and app saves as well as
generated caches, so never clear it whole.

### Online updates

**Settings → Device → Check for Updates** queries only this repository's
releases, never CrossNext's, so a CrossMonk device is not offered a CrossNext
build. Until a first CrossMonk release exists, the check reports a failure.

## Inherited from CrossNext

The sections below describe CrossNext 2.0.2 features that CrossMonk keeps.
Their screenshots show an X4 Pro, and the Book Preparer is CrossNext's own
program, distributed with its releases.

## Make reading your own

Four home appearances are available: Carousel, Framed, Carousel2 and Bookshelf.
Library offers Recent, Collections and Filter, in list or cover views.
List views show book text directly. Cover views show default book placeholders
while images load; files without cover artwork retain their named fallback.
The home cover-loading notice can be enabled separately for each appearance.

![The four appearances](docs/images/appearances.png)

Open the book's lower panel to change font, size, weight, spacing, margins,
alignment and chapters. Configure how it opens under
**Settings → Controls → Buttons → Open book settings**. The default is a swipe
up from the bottom. Top-edge and bottom-edge taps are also available. The separate **Reading menu** option chooses a toolbar or
a list presentation; it does not choose the opening gesture.

![Book settings](docs/images/reading.png)
![Alternative interface](docs/images/alternative-ui.png)

The EPUB engine selector is under **Settings → Reading → EPUB engine**:
**New** or **Classic (1.4)**. Each engine keeps its own prepared pages.
[Download the original comparison EPUB](docs/downloads/CrossNext-EPUB-Comparison.epub)
and follow the [comparison guide](docs/epub-engine-comparison.md).
Both [the comparison book](docs/downloads/CrossNext-EPUB-Comparison.epub) and [the reader showcase](docs/downloads/CrossNext-Reader-Showcase.epub) contain only English. They include numbered passages, typography and PNG/JPEG patterns;
test the same book and layout on your reader, separating cold and warm openings.

## Reading, study and play

Statistics show time, pages, sessions, streaks, calendar and finished books.

![Reading statistics](docs/images/statistics.png)

PET grows through reading, with care, decoration, memories and previous generations.

![PET](docs/images/pet.png)

Reading Quest adds a campaign, repeatable Hunts, equipment and a shop extending
through level 150. Every battle has its own reading objective: extra minutes are
recorded in statistics and do not prepay the next battle. Repeat Hunts award EXP
and coins; unique outfits and other objects are obtained once.

![Reading Quest](docs/images/quest.png)

Study with Flashcards and saved Words. Small tools include Habits, Tasks, Notes,
Pomodoro, Wallpapers, Quotes, Calendar, Clock, Counter, Focus and Calculator.

![Flashcards and Words](docs/images/study.png)
![Apps](docs/images/apps.png)

Games include Chess, Checkers, Go, Minesweeper, Picross, Wordle, 2048, The Intercept,
Battleship, Solitaire, Hearts, Murdle, Carnivore, Connect four, Sudoku and Othello.

![Games](docs/images/games.png)

## Prepare books on your computer

**CrossNext Book Preparer 2.0.2** is the optional companion application for
**Windows and macOS**, compatible with firmware 2.0.2. Get its installers from
[release 2.0.2](https://github.com/manuelx900/CrossNext/releases/tag/2.0.2).
It prepares your microSD on the computer before you return
to the reader, so CrossNext can reuse the results instead of doing that work on
the device. Your books stay on your computer and card; they are not uploaded.

![CrossNext Book Preparer 2.0.2: card selection, formats, reading fonts, text sizes and EPUB engine](docs/images/book-preparer.png)

Using the real firmware preparation engine, it generates:

- **Book data:** metadata and cache indexes that the reader can reuse.
- **EPUB pages:** chapter pagination and processed images for your selected
  engine, fonts, sizes and reading layout.
- **Covers:** the image sizes used by the four home appearances and Library,
  for supported EPUB, XTC and XTCH books.

1. Close the book on the reader and safely remove the microSD. Connect it to the computer.
2. Windows: open `CrossNext-Book-Preparer-Windows-v2.0.2.exe`.
   macOS: open the matching arm64 (Apple Silicon) or x64 (Intel) `.dmg` and drag the application to Applications.
3. Select the **card root**, not the books folder. The program detects saved reading
   settings and installed fonts from `/fonts` and `/.fonts`.
4. Choose formats, fonts and sizes. Match the EPUB engine: **Modern** in the program
   corresponds to **New** on the reader; **Classic** corresponds to **Classic (1.4)**.
   Click **Prepare library**.
   Large libraries and many font/size combinations can take hours and use card space.
5. Cancel preserves completed outputs. Run again to continue, then safely eject the card.

The program writes generated cache files under `/.crosspoint/` and preserves books,
settings, progress and statistics. Changing engine, font, size, orientation or layout
can require new pages. It reuses compatible caches rather than deleting the library.
The prepared options must match those used on the reader. Preparing a book does
not lock its typography: you can still change it, and the reader will generate
any missing layout. Preparation does not change visual quality or the display's
physical refresh time.
See [Book Preparer instructions](docs/desktop-book-preparer.md) and
[on-reader preparation](docs/book-preparation.md). macOS packages are unsigned and
not Apple-notarized. The DMGs are created and verified on macOS; Windows packaging includes the same preparation-engine revision.

## Credits and licence

CrossMonk exists because of the projects it is built on. CrossNext, by
manuelx900, supplies this firmware's interface, apps and X4 Pro work; CrossPlay
supplies the app and game shelf and implementations; CrossPoint supplies the
reading foundation. See [CrossNext changes and references](docs/crossnext-changes.md).

Keep [LICENSE](LICENSE), [third-party notices](THIRD-PARTY-NOTICES.md), SDK licences
and bundled asset licences. The comparison book's original text and generated
patterns are dedicated under CC0 1.0.

If you enjoy what CrossNext brings to this firmware, support its author:

[![Support CrossNext on Ko-fi](site/assets/support-ko-fi.svg)](https://ko-fi.com/manuelx900)

## Fonts and editable translations

Install the matching Resources ZIP in the microSD root. Full book fonts are
loaded from `/fonts`, including the supplied Noto Serif and optional Noto Sans
families. Ubuntu remains the built-in reading fallback. Compact Noto Sans/Noto
Serif interface cuts stay in flash; the interface font is a separate setting.
See [SD fonts](docs/sd-card-fonts.md).

Resources language packs are designed for community corrections. `languages`
contains the CSV template, readable translation sources and a build guide. Edit
wording while preserving keys and format placeholders, then compile a `.cplang`
with `tools_local/language_packs.py`. Do not edit the binary pack as text.
Replace the matching pack on the card and restart. Please report context and the
language when suggesting a correction. See [language packs](docs/language-packs.md).
