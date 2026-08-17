#include <BLEAdvertising.h>
#include <BLEDevice.h>
#include "ble.h"
#include "service.h"

namespace ble {

bool WatchService::setup() {
  // Uses bluedroid stack. I couldn't get NimBLE to work w/o build hacks.
  if (!BLEDevice::init(DEVICE_NAME)) {
    return false;
  }

  m_bleServer = BLEDevice::createServer();
  m_bleServer->advertiseOnDisconnect(true);
  BLEAdvertising* adv = BLEDevice::getAdvertising();

  // NOTE: callbacks are running on separate core (0).
  // Main loop runs on core 1.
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

bool WatchService::consumeClockUpdate() {
  return m_dtCtrl.consumeClockUpdate();
}

}  // namespace ble
