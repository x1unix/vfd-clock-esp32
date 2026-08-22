#pragma once

#include <BLECharacteristic.h>
#include <cstdint>

namespace ble {

constexpr const char* DEVICE_NAME = "VfdTime Mark I";

constexpr uint32_t CHAR_WO = BLECharacteristic::PROPERTY_WRITE;
constexpr uint32_t CHAR_RWN =
  BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_NOTIFY;

}  // namespace ble
