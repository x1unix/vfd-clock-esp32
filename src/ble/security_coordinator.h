#pragma once

#include <BLEServer.h>
#include <BLESecurity.h>
#include <array>
#include <atomic>
#include <cstdint>
#include <mutex>
#include "event_queue.h"
#include "sdkconfig.h"

namespace ble {

/**
 * Bridges Bluedroid security/server callbacks to the main-loop event queue.
 */
class SecurityCoordinator : public BLESecurityCallbacks, public BLEServerCallbacks {
private:
  static constexpr uint16_t INVALID_CONN_ID = UINT16_MAX;

  EventQueue& m_events;
  std::atomic_bool& m_enrollmentAllowed;
  BLEServer* m_server = nullptr;
  mutable std::mutex m_peerMutex;
  mutable std::array<esp_ble_bond_dev_t, CONFIG_BT_SMP_MAX_BONDS> m_bondBuffer = {};
  esp_bd_addr_t m_peerAddress = {};
  uint16_t m_connId = INVALID_CONN_ID;
  bool m_hasPeer = false;

  bool isConnectedPeerBonded() const;
  void clearPeer();

public:
  SecurityCoordinator(EventQueue& events, std::atomic_bool& enrollmentAllowed);

  void setup(BLEServer* server);
  bool disconnectConnectedPeer();

  bool onSecurityRequest() override;
  void onPassKeyNotify(uint32_t passkey) override;
  void onAuthenticationComplete(esp_ble_auth_cmpl_t result) override;
  void onConnect(BLEServer* server, esp_ble_gatts_cb_param_t* param) override;
  void onDisconnect(BLEServer* server, esp_ble_gatts_cb_param_t* param) override;

  SecurityCoordinator(const SecurityCoordinator&) = delete;
  SecurityCoordinator& operator=(const SecurityCoordinator&) = delete;
  SecurityCoordinator(SecurityCoordinator&&) = delete;
  SecurityCoordinator& operator=(SecurityCoordinator&&) = delete;
};

}  // namespace ble
