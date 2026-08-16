#include "ble.h"
#include "BLECharacteristic.h"
#include "BLEDevice.h"

BLEWatchService::BLEWatchService() : m_charDateTime(BLE_CHAR_DATETIME, BLE_CHAR_WO),
                                     m_charNotification(BLE_CHAR_PUSHMSG, BLE_CHAR_WO) {
}

bool BLEWatchService::setup() {
  if (!BLEDevice::init(BLE_DEVICE_NAME)) {
    return false;
  }

  m_bleServer = BLEDevice::createServer();
  m_bleSvc = m_bleServer->createService(BLE_SERVICE_UUID);
  m_bleServer->advertiseOnDisconnect(true);

  m_bleSvc->addCharacteristic(&m_charDateTime);
  m_bleSvc->addCharacteristic(&m_charNotification);
  m_isInitialized = true;
  return true;
}
