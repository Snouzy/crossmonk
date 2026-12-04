#pragma once

// Which partition a firmware update may be written to.
//
// Every updater here (SD card, online, dev upload) asks the OTA API for the
// "next" application slot and then erases and writes it directly. On a table
// with a single application slot -- the BOOX Picco keeps its stock table, with
// one `app` slot -- that next slot is the running one, and the erase would
// remove the firmware while it executes.

namespace update_slot {

// `next` when it is a slot other than `running`, otherwise nullptr.
template <typename Partition>
const Partition* writable(const Partition* next, const Partition* running) {
  if (!next || !running || next->address == running->address) return nullptr;
  return next;
}

}  // namespace update_slot
