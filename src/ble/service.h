#pragma once

#include <BLEAdvertising.h>
#include <BLEServer.h>
#include <atomic>
#include "datetime_handler.h"
#include "environmental_handler.h"
#include "event_queue.h"
#include "security_coordinator.h"
#include "watch_handler.h"

namespace ble {

/**
 * Service to control BLE.
 */
class WatchService : private BLEServerCallbacks {
private:
  bool m_isInitialized = false;
  BLEServer* m_bleServer = nullptr;
  BLEAdvertising* m_advertising = nullptr;
  std::atomic_bool m_enrollmentAllowed = false;
  EventQueue m_events;
  DateTimeHandler m_dtCtrl;
  EnvironmentalHandler m_environmentalCtrl;
  WatchHandler m_watchCtrl;
  SecurityCoordinator m_securityCoordinator;

  bool refreshBondedAllowlist();
  bool resumeBondedAdvertising();
  void onConnect(BLEServer* server, esp_ble_gatts_cb_param_t* param) override;
  void onDisconnect(BLEServer* server, esp_ble_gatts_cb_param_t* param) override;

public:
  WatchService();
  bool setup();
  void publishClimate(const ClimateState& climate);
  std::optional<Event> popEvent();
  bool beginPairingMode();
  void endPairingMode(bool keepConnection = false);
  int bondCount() const;

  /**
   * Remove every Bluedroid bond without erasing unrelated NVS data.
   *
   * Intentionally not wired to the current pairing button. A dedicated
   * physical reset button will call it in a follow-up.
   */
  bool clearAllBonds();

  // Prevent copy
  WatchService(const WatchService&) = delete;
  WatchService& operator=(const WatchService&) = delete;
  WatchService(WatchService&&) = delete;
  WatchService& operator=(WatchService&&) = delete;
};

}  // namespace ble
