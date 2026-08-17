#pragma once

#include <BLEServer.h>
#include "datetime_handler.h"
#include "event_queue.h"
#include "watch_handler.h"

namespace ble {

/**
 * Service to control BLE.
 */
class WatchService {
private:
  bool m_isInitialized = false;
  BLEServer* m_bleServer = nullptr;
  EventQueue m_events;
  DateTimeHandler m_dtCtrl;
  WatchHandler m_watchCtrl;

public:
  WatchService();
  bool setup();
  std::optional<Event> popEvent();

  // Prevent copy
  WatchService(const WatchService&) = delete;
  WatchService& operator=(const WatchService&) = delete;
  WatchService(WatchService&&) = delete;
  WatchService& operator=(WatchService&&) = delete;
};

}  // namespace ble
