#include <BLEUUID.h>
#include <array>
#include <cmath>
#include <esp32-hal-log.h>
#include "ble.h"
#include "environmental_handler.h"

namespace ble {

EnvironmentalHandler::EnvironmentalHandler()
  : m_charTemperature(BLEUUID(CHAR_ID_TEMPERATURE), CHAR_RO),
    m_charHumidity(BLEUUID(CHAR_ID_HUMIDITY), CHAR_RO) {}

bool EnvironmentalHandler::setup(BLEServer* srv, BLEAdvertising* adv) {
  if (srv == nullptr || adv == nullptr) {
    return false;
  }

  m_svc = srv->createService(BLEUUID(SERVICE_ID));
  if (m_svc == nullptr) {
    return false;
  }

  m_charTemperature.setCallbacks(this);
  m_charTemperature.setAccessPermissions(ESP_GATT_PERM_READ_ENC_MITM);
  refreshCharacteristic(&m_charTemperature);
  m_svc->addCharacteristic(&m_charTemperature);

  m_charHumidity.setCallbacks(this);
  m_charHumidity.setAccessPermissions(ESP_GATT_PERM_READ_ENC_MITM);
  refreshCharacteristic(&m_charHumidity);
  m_svc->addCharacteristic(&m_charHumidity);

  if (!m_svc->start()) {
    return false;
  }

  adv->addServiceUUID(BLEUUID(SERVICE_ID));
  return true;
}

uint16_t EnvironmentalHandler::encodeTemperature(float temperature) {
  if (!std::isfinite(temperature) || temperature < -273.15f || temperature > 327.67f) {
    return TEMPERATURE_UNKNOWN;
  }

  const auto encoded = static_cast<int16_t>(std::lround(temperature * 100.0f));
  return static_cast<uint16_t>(encoded);
}

uint16_t EnvironmentalHandler::encodeHumidity(float humidity) {
  if (!std::isfinite(humidity) || humidity < 0.0f || humidity > 100.0f) {
    return HUMIDITY_UNKNOWN;
  }

  return static_cast<uint16_t>(std::lround(humidity * 100.0f));
}

void EnvironmentalHandler::publish(const ClimateState& climate) {
  uint16_t temperature = TEMPERATURE_UNKNOWN;
  uint16_t humidity = HUMIDITY_UNKNOWN;
  if (climate.error == 0) {
    temperature = encodeTemperature(climate.temperature);
    humidity = encodeHumidity(climate.humidity);
  }

  const uint32_t snapshot = (static_cast<uint32_t>(humidity) << 16) | temperature;
  m_snapshot.store(snapshot, std::memory_order_release);
}

void EnvironmentalHandler::refreshCharacteristic(BLECharacteristic* chr) {
  const uint32_t snapshot = m_snapshot.load(std::memory_order_acquire);
  uint16_t value = 0;
  if (chr == &m_charTemperature) {
    value = static_cast<uint16_t>(snapshot);
  } else if (chr == &m_charHumidity) {
    value = static_cast<uint16_t>(snapshot >> 16);
  } else {
    log_w("Ignoring read for unknown environmental characteristic");
    return;
  }

  const std::array<uint8_t, 2> encoded{
    static_cast<uint8_t>(value),
    static_cast<uint8_t>(value >> 8),
  };
  chr->setValue(encoded.data(), encoded.size());
}

void EnvironmentalHandler::onRead(BLECharacteristic* chr) {
  refreshCharacteristic(chr);
}

}  // namespace ble
