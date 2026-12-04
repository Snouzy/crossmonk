#include "StockRecovery.h"

#include <Arduino.h>
#include <BoardConfig.h>
#include <Logging.h>
#include <esp_ota_ops.h>
#include <esp_partition.h>
#include <esp_system.h>

#include "RecoveryCombo.h"

namespace stock_recovery {

void rebootIfRequested() {
#if FREEINK_DEVICE_PICCO
  const int8_t up = BoardConfig::ACTIVE.input.up;
  const int8_t down = BoardConfig::ACTIVE.input.down;
  if (up < 0 || down < 0) return;
  // Both keys close to ground. InputManager::begin() configures them the same
  // way later; this runs before it on purpose.
  pinMode(up, INPUT_PULLUP);
  pinMode(down, INPUT_PULLUP);
  delay(2);  // let the pull-ups settle before the first sample
  const bool requested =
      recovery_combo::heldThrough([&] { return digitalRead(up) == LOW && digitalRead(down) == LOW; },
                                  [](const unsigned ms) { delay(ms); });
  if (!requested) return;

  const esp_partition_t* recovery =
      esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_FACTORY, nullptr);
  if (!recovery) {
    LOG_ERR("RECOVERY", "No factory recovery partition; continuing the normal boot");
    return;
  }
  // For a factory image this verifies it, then erases otadata: with no OTA
  // selection the bootloader starts the factory image. Nothing else is written.
  const esp_err_t err = esp_ota_set_boot_partition(recovery);
  if (err != ESP_OK) {
    LOG_ERR("RECOVERY", "Could not select the recovery image: %s", esp_err_to_name(err));
    return;
  }
  LOG_INF("RECOVERY", "Volume keys held: restarting into the stock recovery");
  delay(50);
  esp_restart();
#endif
}

}  // namespace stock_recovery
