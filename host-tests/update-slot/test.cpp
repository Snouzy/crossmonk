#include <cstdint>
#include <cstdio>

#include "../../src/network/UpdateSlot.h"

namespace {
struct Slot {
  uint32_t address;
};
int checks = 0, failed = 0;
void check(bool ok, const char* message) {
  ++checks;
  if (!ok) {
    ++failed;
    std::fprintf(stderr, "FAIL: %s\n", message);
  }
}
}  // namespace

int main() {
  const Slot app0{0x10000};
  const Slot app1{0x7F0000};
  check(update_slot::writable(&app1, &app0) == &app1, "two slots: the other slot is offered");
  check(update_slot::writable(&app0, &app1) == &app0, "two slots, running from the second: the first is offered");

  // BOOX Picco stock table: one `app` slot. The OTA API names it as its own
  // successor; writing there erases the firmware that is running.
  const Slot only{0xE0000};
  const Slot sameSlotOtherObject{0xE0000};
  check(update_slot::writable(&only, &only) == nullptr, "single slot: the running slot is refused");
  check(update_slot::writable(&sameSlotOtherObject, &only) == nullptr,
        "single slot: compared by address, not by pointer");

  check(update_slot::writable<Slot>(nullptr, &app0) == nullptr, "no update slot at all");
  check(update_slot::writable<Slot>(&app1, nullptr) == nullptr, "running slot unknown: refuse rather than guess");

  std::printf("update-slot: %d checks, %d failed\n", checks, failed);
  return failed ? 1 : 0;
}
