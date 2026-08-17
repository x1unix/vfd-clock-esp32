#include <BLE2902.h>
#include <BLECharacteristic.h>
#include <BLEDevice.h>
#include <BLEUUID.h>
#include <esp32-hal-log.h>
#include <sys/time.h>
#include <utility>
#include "ble.h"
#include "utils/datetime.h"
#include "utils/string_value.h"

BLEDateTimeHandler::BLEDateTimeHandler() : m_charDateTime(BLEUUID(CHAR_ID_CT), BLE_CHAR_RWN) {}

bool BLEDateTimeHandler::setup(BLEServer* srv, BLEAdvertising* adv) {
  if (srv == nullptr || adv == nullptr) {
    return false;
  }

  m_svc = srv->createService(BLEUUID(SERVICE_ID));
  if (m_svc == nullptr) {
    return false;
  }

  m_charDateTime.setCallbacks(this);
  m_charDateTime.addDescriptor(&m_clientConfig);
  refreshCurrentTime(&m_charDateTime);
  m_svc->addCharacteristic(&m_charDateTime);
  if (!m_svc->start()) {
    return false;
  }

  adv->addServiceUUID(BLEUUID(SERVICE_ID));
  return true;
}

bool BLEDateTimeHandler::refreshCurrentTime(BLECharacteristic* chr) {
  if (chr == nullptr) {
    return false;
  }

  timeval currentTime = {};
  if (gettimeofday(&currentTime, nullptr) != 0) {
    return false;
  }

  datetime::CurrentTime value = {};
  if (!datetime::timevalToCurrentTime(currentTime, m_adjustReason, value)) {
    return false;
  }

  const auto encoded = datetime::encodeCurrentTime(value);
  chr->setValue(encoded.data(), encoded.size());
  return true;
}

bool BLEDateTimeHandler::consumeClockUpdate() {
  return m_clockUpdated.exchange(false, std::memory_order_acquire);
}

void BLEDateTimeHandler::onRead(BLECharacteristic* chr) {
  if (chr == &m_charDateTime && !refreshCurrentTime(chr)) {
    log_e("Failed to read current system time");
  }
}

void BLEDateTimeHandler::onWrite(BLECharacteristic* chr) {
  if (chr != &m_charDateTime) {
    return;
  }

  datetime::CurrentTime currentTime = {};
  timeval newTime = {};
  if (!datetime::decodeCurrentTime(chr->getData(), chr->getLength(), currentTime) || !datetime::currentTimeToTimeval(currentTime, newTime)) {
    log_w("Ignoring invalid Current Time value");
    refreshCurrentTime(chr);
    return;
  }

  if (settimeofday(&newTime, nullptr) != 0) {
    log_e("Failed to set system time");
    refreshCurrentTime(chr);
    return;
  }

  m_adjustReason = currentTime.adjustReason;
  m_clockUpdated.store(true, std::memory_order_release);
  refreshCurrentTime(chr);
  chr->notify();
}

void BLEDateTimeHandler::onNotify(BLECharacteristic* chr) {
  if (chr == &m_charDateTime && !refreshCurrentTime(chr)) {
    log_e("Failed to refresh Current Time notification");
  }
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
  // TODO: wrap payload in StringValue and dispatch notification.
  std::string str{
    reinterpret_cast<const char*>(chr->getData()),
    chr->getLength(),
  };
  const auto txt = StringValue::fromOwned(std::move(str));
}

bool BLEWatchService::setup() {
  // Uses bluedroid stack. I couldn't get NimBLE to work w/o build hacks.
  if (!BLEDevice::init(BLE_DEVICE_NAME)) {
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

bool BLEWatchService::consumeClockUpdate() {
  return m_dtCtrl.consumeClockUpdate();
}
