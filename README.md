# CrossMonk

A fork of [CrossNext](https://github.com/manuelx900/CrossNext), by manuelx900,
that adds a port to the **BOOX Picco**.

[![Support CrossNext on Ko-fi](site/assets/support-ko-fi.svg)](https://ko-fi.com/manuelx900)

Nearly everything this firmware does is CrossNext's work: the interface, the
reader, the library, the statistics, the study tools, the apps and the games.
CrossNext is itself built on
[CrossPoint 2.0.0](https://github.com/crosspoint-reader/crosspoint-reader/releases/tag/2.0.0),
with the app and game foundation of
[CrossPlay 1.14.2](https://github.com/ma-r-s/crossplay/releases/tag/v1.14.2).
CrossMonk starts from
[CrossNext 2.0.2](https://github.com/manuelx900/CrossNext/releases/tag/2.0.2)
and changes the small part listed below.

**If you own an Xteink X4 Pro, install CrossNext.** It is the original, it is
newer than the version this fork starts from, and it has releases.

[Español](README.es.md) · [Installation](docs/install.md) · [Issues](https://github.com/Snouzy/crossmonk/issues)

## What this fork changes

- **BOOX Picco.** A `picco` build that installs in the device's application
  slot only. The vendor bootloader, partition table and System Recovery stay in
  place.
- **Controls that match the Picco.** The two side keys are named volume up and
  volume down, the power button takes a short press, a hold and an optional
  double press, and the slide switch locks the touchscreen or switches the
  frontlight. A calibration screen corrects where taps land.
- **Reader.** Drag a text selection with the finger that started it, and look
  up short selections of several words in the dictionary.
- **X4 Pro display speed.** Screen planes are uploaded in large pieces, and
  frames that follow a finger use a shorter waveform.

For everything else, read
[CrossNext's own README](https://github.com/manuelx900/CrossNext/blob/2.0.2/README.md):
appearances, reading settings, statistics, PET, Reading Quest, Flashcards,
apps, games and the Book Preparer are described there, by the person who made
them.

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
That guide is CrossNext's; its routes apply to an X4 Pro image built from this
repository.

### Resources on the microSD

Reading fonts, interface languages and app artwork come from the CrossNext 2.0.2
resource pack, `CrossNext-Resources.NEW.zip` on
[that release](https://github.com/manuelx900/CrossNext/releases/tag/2.0.2).
Unpack it at the microSD root. Back up the card first, including the hidden
`/.crosspoint/` folder: it holds reading progress and app saves as well as
generated caches, so never clear it whole.

### Online updates

**Settings → Device → Check for Updates** queries only this repository's
releases, never CrossNext's, so a device running this fork is not offered a
CrossNext build made for another device. Until a first release exists here, the
check reports a failure.

## Problems and questions

Report anything that happens on CrossMonk in
[this repository](https://github.com/Snouzy/crossmonk/issues), not to CrossNext.
Its author did not make this port and cannot test it; he should not have to
answer for it.

## Documentation

The [docs](docs/README.md) folder is CrossNext's documentation, kept with the
code it describes. Its screenshots show an X4 Pro, and the Book Preparer it
mentions is CrossNext's own program, distributed with CrossNext's releases.

## Credits and licence

- **[CrossNext](https://github.com/manuelx900/CrossNext)**, by manuelx900: the
  interface, the apps and the X4 Pro work. See
  [CrossNext changes and references](docs/crossnext-changes.md).
- **[CrossPlay](https://github.com/ma-r-s/crossplay)**, by Mario Ruiz: the app
  and game shelf and their implementations.
- **[CrossPoint](https://github.com/crosspoint-reader/crosspoint-reader)**: the
  reading foundation.

The code is under the MIT licence, like the projects it comes from. Keep
[LICENSE](LICENSE), [third-party notices](THIRD-PARTY-NOTICES.md), SDK licences
and bundled asset licences with any copy. The comparison book's original text
and generated patterns are dedicated under CC0 1.0.

If you enjoy this firmware, the person to thank is CrossNext's author:
[ko-fi.com/manuelx900](https://ko-fi.com/manuelx900).
