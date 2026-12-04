#pragma once

// BOOX Picco: the way back to the vendor's System Recovery.
//
// The Picco has no boot-mode button (GPIO0 is a power rail enable, not a key),
// so a flashing tool reaches it only through the USB port of a running
// firmware. The stock firmware's own escape hatch is its recovery image, kept
// in the `safeboot` factory partition, which this firmware never overwrites:
// it brings USB up and can reinstall /update/firmware.bin from the SD card.
// Stock reaches it from a menu; this firmware reaches it by holding both
// volume keys while it starts, checked before anything that could fail.

namespace stock_recovery {

// Call first thing in setup(). Returns unless both volume keys are held through
// recovery_combo::HOLD_MS; then selects the recovery image for the next boot
// and restarts. A no-op on boards without a factory recovery partition.
void rebootIfRequested();

}  // namespace stock_recovery
