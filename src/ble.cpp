#include <BLECharacteristic.h>
#include <BLEDevice.h>
#include "ble.h"
#include "BLEUUID.h"

BLEDateTimeHandler::BLEDateTimeHandler() : m_charDateTime(BLEUUID(CHAR_ID_CT), BLE_CHAR_RWN) {}

bool BLEDateTimeHandler::setup(BLEServer* srv, BLEAdvertising* adv) {
  m_charDateTime.setCallbacks(this);
  m_svc = srv->createService(BLEUUID(SERVICE_ID));
  m_svc->addCharacteristic(&m_charDateTime);
  if (!m_svc->start()) {
    return false;
  }

  adv->addServiceUUID(BLEUUID(SERVICE_ID));
  return true;
}

void BLEDateTimeHandler::onRead(BLECharacteristic* chr) {
  // TODO: implement
}

void BLEDateTimeHandler::onWrite(BLECharacteristic* chr) {
  // TODO: implement
}

void BLEDateTimeHandler::onNotify(BLECharacteristic* chr) {
  // TODO: implement
}


BLEWatchHandler::BLEWatchHandler() : m_charPush(CHAR_ID_PUSHMSG, BLE_CHAR_RWN) {}

bool BLEWatchHandler::setup(BLEServer* srv, BLEAdvertising* adv) {
  m_charPush.setCallbacks(this);
  m_svc = srv->createService(SERVICE_ID);
  m_svc->addCharacteristic(&m_charPush);
  if (!m_svc->start()) {
    return false;
  }

  adv->addServiceUUID(SERVICE_ID);
  return true;
}

void BLEWatchHandler::onWrite(BLECharacteristic* chr) {
  // TODO: implement
}

bool BLEWatchService::setup() {
  if (!BLEDevice::init(BLE_DEVICE_NAME)) {
    return false;
  }

  m_bleServer = BLEDevice::createServer();
  m_bleServer->advertiseOnDisconnect(true);
  BLEAdvertising* adv = BLEDevice::getAdvertising();

  if (!m_dtCtrl.setup(m_bleServer, adv)) {
    return false;
  }

  if (!m_watchCtrl.setup(m_bleServer, adv)) {
    return false;
  }

  adv->setScanResponse(true);
  adv->setMinPreferred(0x06);  // functions that help with iPhone connections issue
  adv->setMaxPreferred(0x12);
  BLEDevice::startAdvertising();

  m_isInitialized = true;
  return true;
}
