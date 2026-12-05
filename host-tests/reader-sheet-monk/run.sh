#!/bin/sh
# Builds and runs the CrossMonk reader sheet test on the host.
# An optional folder argument receives PBM previews of each tab.
set -eu
cd "$(dirname "$0")"
BUILD_DIR="${TMPDIR:-/tmp}/reader-sheet-monk-$(cd ../.. && pwd | cksum | cut -d' ' -f1)"
SDK=../../freeink-sdk
mkdir -p "$BUILD_DIR"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wno-comment -Wno-missing-field-initializers \
  -I../../test/language_pack/stubs -I"$SDK/libs/ui/FreeInkUI/include" -I"$SDK/libs/assets/Icons/include" \
  -I../../lib/EpdFont -I../../lib/I18n \
  test.cpp ../../src/apps_local/ui/PixelMenu.cpp ../../lib/I18n/I18n.cpp ../../lib/I18n/I18nStrings.cpp \
  ../../lib/I18n/LanguagePack.cpp "$SDK/libs/ui/FreeInkUI/src/FreeInkUI.cpp" -o "$BUILD_DIR/test"
"$BUILD_DIR/test" "$@"
