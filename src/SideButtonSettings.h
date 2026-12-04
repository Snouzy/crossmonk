#pragma once

#include <BoardConfig.h>
#include <I18n.h>

#include "CrossPointSettings.h"
#include "util/SideButtonActions.h"

namespace side_button {
inline constexpr StrId LABELS[] = {StrId::STR_SIDE_NAVIGATION,
                                   StrId::STR_SLEEP,
                                   StrId::STR_TOGGLE_FRONTLIGHT,
                                   StrId::STR_HOME_SHORTCUT,
                                   StrId::STR_READER_BOTTOM_SHEET,
                                   StrId::STR_BOOKMARK_OPTION,
                                   StrId::STR_DICTIONARY,
                                   StrId::STR_SAVE_CLIPPING,
                                   StrId::STR_KOSYNC,
                                   StrId::STR_FORCE_REFRESH,
                                   StrId::STR_TOGGLE_TOUCHSCREEN,
                                   StrId::STR_IGNORE,
                                   StrId::STR_SIDE_TOGGLE_WARMTH,
                                   StrId::STR_HOME_OPEN_SHORTCUT,
                                   StrId::STR_PAGE_TURN,
                                   StrId::STR_FOOTNOTES,
                                   StrId::STR_CONFIRM};
static_assert(sizeof(LABELS) / sizeof(LABELS[0]) == static_cast<unsigned>(SideButtonAction::Count));
// The two side keys are named after what they are on the device in hand. On
// the BOOX Picco they are its volume keys, one above the other on one edge:
// "left" and "right" describe nothing there.
inline bool volumeKeys() { return BoardConfig::isPicco(); }
inline StrId leftLabel() { return volumeKeys() ? StrId::STR_VOLUME_UP_ACTION : StrId::STR_SIDE_LEFT_ACTION; }
inline StrId rightLabel() { return volumeKeys() ? StrId::STR_VOLUME_DOWN_ACTION : StrId::STR_SIDE_RIGHT_ACTION; }
inline StrId layoutLabel() { return volumeKeys() ? StrId::STR_VOLUME_BTN_LAYOUT : StrId::STR_SIDE_BTN_LAYOUT; }
inline StrId holdLeftLabel() {
  return volumeKeys() ? StrId::STR_READER_TRIGGER_VOLUME_UP_HOLD : StrId::STR_READER_TRIGGER_LEFT_HOLD;
}
inline StrId holdRightLabel() {
  return volumeKeys() ? StrId::STR_READER_TRIGGER_VOLUME_DOWN_HOLD : StrId::STR_READER_TRIGGER_RIGHT_HOLD;
}
inline StrId holdEitherLabel() {
  return volumeKeys() ? StrId::STR_READER_TRIGGER_VOLUME_EITHER_HOLD : StrId::STR_READER_TRIGGER_EITHER_HOLD;
}
inline char* shortcutTarget(SideButtonKey key) {
  return key == SideButtonKey::Left ? SETTINGS.sideLeftShortcutTitle : SETTINGS.sideRightShortcutTitle;
}
}  // namespace side_button
