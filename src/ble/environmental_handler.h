#pragma once

#include <BLEAdvertising.h>
#include <BLECharacteristic.h>
#include <BLEServer.h>
#include <atomic>
#include <cstdint>
#include "state.h"

namespace ble {

/**
 * Exposes climate measurements through the Environmental Sensing Service.
 */
class EnvironmentalHandler : BLECharacteristicCallbacks {
private:
  static constexpr uint16_t TEMPERATURE_UNKNOWN = 0x8000;
  static constexpr uint16_t HUMIDITY_UNKNOWN = 0xFFFF;

  BLEService* m_svc = nullptr;
  BLECharacteristic m_charTemperature;
  BLECharacteristic m_charHumidity;
  std::atomic<uint32_t> m_snapshot{
    (static_cast<uint32_t>(HUMIDITY_UNKNOWN) << 16) | TEMPERATURE_UNKNOWN,
  };

  static uint16_t encodeTemperature(float temperature);
  static uint16_t encodeHumidity(float humidity);
  void refreshCharacteristic(BLECharacteristic* chr);

public:
  static constexpr uint16_t SERVICE_ID = 0x181A;
  static constexpr uint16_t CHAR_ID_TEMPERATURE = 0x2A6E;
  static constexpr uint16_t CHAR_ID_HUMIDITY = 0x2A6F;

  EnvironmentalHandler();
  bool setup(BLEServer* srv, BLEAdvertising* adv);
  void publish(const ClimateState& climate);
  void onRead(BLECharacteristic* chr) override;

  // Prevent copy
  EnvironmentalHandler(const EnvironmentalHandler&) = delete;
  EnvironmentalHandler& operator=(const EnvironmentalHandler&) = delete;
  EnvironmentalHandler(EnvironmentalHandler&&) = delete;
  EnvironmentalHandler& operator=(EnvironmentalHandler&&) = delete;
};

}  // namespace ble
