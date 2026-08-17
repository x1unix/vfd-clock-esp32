#pragma once

#include <BLEAdvertising.h>
#include <BLECharacteristic.h>
#include <BLEServer.h>
#include "event_queue.h"

namespace ble {

/**
 * Manages pushes and other watch-specific stuff.
 */
class WatchHandler : BLECharacteristicCallbacks {
private:
  EventQueue& m_events;
  BLEService* m_svc = nullptr;
  BLECharacteristic m_charPush;

public:
  static constexpr const char* SERVICE_ID = "c180e15e-6fc4-cafe-babe-0d2f83b57200";
  static constexpr const char* CHAR_ID_PUSHMSG = "c180e15e-6fc4-cafe-babe-0d2f83b57202";

  explicit WatchHandler(EventQueue& events);
  bool setup(BLEServer* srv, BLEAdvertising* adv);
  void onWrite(BLECharacteristic* chr) override;

  // Prevent copy
  WatchHandler(const WatchHandler&) = delete;
  WatchHandler& operator=(const WatchHandler&) = delete;
  WatchHandler(WatchHandler&&) = delete;
  WatchHandler& operator=(WatchHandler&&) = delete;
};

}  // namespace ble
