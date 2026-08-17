#pragma once

#include <BLE2902.h>
#include <BLEAdvertising.h>
#include <BLECharacteristic.h>
#include <BLEServer.h>
#include <atomic>
#include <cstdint>

namespace ble {

/**
 * Manages date and time characteristics.
 *
 * Exposes a standard current time service and uses current time characteristic to set time.
 * Standard requires to implement both read, write and notify.
 */
class DateTimeHandler : BLECharacteristicCallbacks {
private:
  BLEService* m_svc = nullptr;
  BLECharacteristic m_charDateTime;
  BLE2902 m_clientConfig;
  std::atomic_bool m_clockUpdated = false;
  uint8_t m_adjustReason = 0;

  bool refreshCurrentTime(BLECharacteristic* chr);

public:
  static constexpr const uint16_t SERVICE_ID = 0x1805;               // Current time service
  static constexpr const uint16_t CHAR_ID_CT = 0x2A2B;               // Current time (date + time)
  static constexpr const uint16_t CHAR_ID_LOCAL_TIME_INFO = 0x2A0F;  // Local time info (tz + DST), unused.

  DateTimeHandler();
  bool setup(BLEServer* srv, BLEAdvertising* adv);
  bool consumeClockUpdate();
  void onRead(BLECharacteristic* chr) override;
  void onWrite(BLECharacteristic* chr) override;
  void onNotify(BLECharacteristic* chr) override;

  // Prevent copy
  DateTimeHandler(const DateTimeHandler&) = delete;
  DateTimeHandler& operator=(const DateTimeHandler&) = delete;
  DateTimeHandler(DateTimeHandler&&) = delete;
  DateTimeHandler& operator=(DateTimeHandler&&) = delete;
};

}  // namespace ble
