#pragma once

#include "BLECharacteristic.h"
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>

constexpr const char* BLE_DEVICE_NAME = "VfdTime Mark I";
constexpr const char* BLE_SERVICE_UUID = "c180e15e-6fc4-4f57-872c-0d2f83b57200";
constexpr const char* BLE_CHAR_DATETIME = "c180e15e-6fc4-4f57-872c-0d2f83b57201";
constexpr const char* BLE_CHAR_PUSHMSG = "c180e15e-6fc4-4f57-872c-0d2f83b57202";

constexpr uint32_t BLE_CHAR_WO = BLECharacteristic::PROPERTY_WRITE;

class BLEWatchService {
private:
  bool m_isInitialized = false;
  BLEServer* m_bleServer = nullptr;
  BLEService* m_bleSvc = nullptr;
  BLECharacteristic m_charDateTime;
  BLECharacteristic m_charNotification;
public:
  BLEWatchService();
  bool setup();

  // Prevent copy
  BLEWatchService(const BLEWatchService&) = delete;
  BLEWatchService& operator=(const BLEWatchService&) = delete;
  BLEWatchService(BLEWatchService&&) = delete;
  BLEWatchService& operator=(BLEWatchService&&) = delete;
};
