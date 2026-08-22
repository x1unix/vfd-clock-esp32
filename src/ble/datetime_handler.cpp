#include <BLEUUID.h>
#include <esp32-hal-log.h>
#include <sys/time.h>
#include "ble.h"
#include "datetime_handler.h"
#include "utils/datetime.h"

namespace ble {

DateTimeHandler::DateTimeHandler(EventQueue& events)
  : m_events(events), m_charDateTime(BLEUUID(CHAR_ID_CT), CHAR_RWN) {}

bool DateTimeHandler::setup(BLEServer* srv, BLEAdvertising* adv) {
  if (srv == nullptr || adv == nullptr) {
    return false;
  }

  m_svc = srv->createService(BLEUUID(SERVICE_ID));
  if (m_svc == nullptr) {
    return false;
  }

  m_charDateTime.setCallbacks(this);
  m_charDateTime.setAccessPermissions(ESP_GATT_PERM_READ_ENC_MITM | ESP_GATT_PERM_WRITE_ENC_MITM);
  m_clientConfig.setAccessPermissions(ESP_GATT_PERM_READ_ENC_MITM | ESP_GATT_PERM_WRITE_ENC_MITM);
  m_charDateTime.addDescriptor(&m_clientConfig);
  refreshCurrentTime(&m_charDateTime);
  m_svc->addCharacteristic(&m_charDateTime);
  if (!m_svc->start()) {
    return false;
  }

  adv->addServiceUUID(BLEUUID(SERVICE_ID));
  return true;
}

bool DateTimeHandler::refreshCurrentTime(BLECharacteristic* chr) {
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

void DateTimeHandler::onRead(BLECharacteristic* chr) {
  if (chr == &m_charDateTime && !refreshCurrentTime(chr)) {
    log_e("Failed to read current system time");
  }
}

void DateTimeHandler::onWrite(BLECharacteristic* chr) {
  if (chr != &m_charDateTime) {
    return;
  }

  datetime::CurrentTime currentTime = {};
  timeval newTime = {};
  if (!datetime::decodeCurrentTime(chr->getData(), chr->getLength(), currentTime)
      || !datetime::currentTimeToTimeval(currentTime, newTime)) {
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
  if (!m_events.tryPush(DateTimeEvent{
        .value = newTime,
        .adjustReason = currentTime.adjustReason,
      })) {
    log_w("Dropping datetime update because BLE event queue is full");
  }
  refreshCurrentTime(chr);
  chr->notify();
}

void DateTimeHandler::onNotify(BLECharacteristic* chr) {
  if (chr == &m_charDateTime && !refreshCurrentTime(chr)) {
    log_e("Failed to refresh Current Time notification");
  }
}

}  // namespace ble
