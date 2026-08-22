#include <string>
#include <utility>
#include <esp32-hal-log.h>
#include "ble.h"
#include "utils/string_value.h"
#include "watch_handler.h"

namespace ble {

WatchHandler::WatchHandler(EventQueue& events)
  : m_events(events), m_charPush(CHAR_ID_PUSHMSG, CHAR_WO) {}

bool WatchHandler::setup(BLEServer* srv, BLEAdvertising* adv) {
  if (srv == nullptr || adv == nullptr) {
    return false;
  }

  m_charPush.setCallbacks(this);
  m_charPush.setAccessPermissions(ESP_GATT_PERM_WRITE_ENC_MITM);
  m_svc = srv->createService(SERVICE_ID);
  if (m_svc == nullptr) {
    return false;
  }
  m_svc->addCharacteristic(&m_charPush);
  if (!m_svc->start()) {
    return false;
  }

  adv->addServiceUUID(SERVICE_ID);
  return true;
}

void WatchHandler::onWrite(BLECharacteristic* chr) {
  // Payload owned by BLE and has unknown lifetime.
  // Therefore, copy into heap.
  std::string str{
    reinterpret_cast<const char*>(chr->getData()),
    chr->getLength(),
  };

  // Helper type used by state and screen services.
  // State.h controls value lifetime and frees it when notification is cleared.
  auto txt = StringValue::fromOwned(std::move(str));
  if (!m_events.tryPush(NotificationEvent{
        .text = std::move(txt),
        .persist = false,
      })) {
    log_w("Dropping notification because BLE event queue is full");
  }
}

}  // namespace ble
