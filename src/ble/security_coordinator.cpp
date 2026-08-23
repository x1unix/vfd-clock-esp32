#include <BLEDevice.h>
#include <cstring>
#include <esp32-hal-log.h>
#include <esp_gap_ble_api.h>
#include <soc/soc_caps.h>
#include "security_coordinator.h"

namespace ble {

SecurityCoordinator::SecurityCoordinator(EventQueue& events, std::atomic_bool& enrollmentAllowed)
  : m_events(events), m_enrollmentAllowed(enrollmentAllowed) {}

void SecurityCoordinator::setup(BLEServer* server) {
  m_server = server;
  BLEDevice::setSecurityCallbacks(this);
}

bool SecurityCoordinator::isConnectedPeerBonded() const {
  const std::lock_guard<std::mutex> lock(m_peerMutex);
  if (!m_hasPeer) {
    return false;
  }

  int count = esp_ble_get_bond_device_num();
  if (count <= 0 || count > CONFIG_BT_SMP_MAX_BONDS) {
    return false;
  }

  if (esp_ble_get_bond_device_list(&count, m_bondBuffer.data()) != ESP_OK) {
    return false;
  }

  for (int i = 0; i < count; ++i) {
    const auto& bond = m_bondBuffer[i];
    if (std::memcmp(m_peerAddress, bond.bd_addr, sizeof(m_peerAddress)) == 0) {
      return true;
    }

    if ((bond.bond_key.key_mask & ESP_LE_KEY_PID) != 0
        && std::memcmp(m_peerAddress, bond.bond_key.pid_key.static_addr, sizeof(m_peerAddress)) == 0) {
      return true;
    }
  }

  return false;
}

void SecurityCoordinator::clearPeer() {
  const std::lock_guard<std::mutex> lock(m_peerMutex);
  m_peerAddress[0] = 0;
  m_peerAddress[1] = 0;
  m_peerAddress[2] = 0;
  m_peerAddress[3] = 0;
  m_peerAddress[4] = 0;
  m_peerAddress[5] = 0;
  m_connId = INVALID_CONN_ID;
  m_hasPeer = false;
}

bool SecurityCoordinator::disconnectConnectedPeer() {
  uint16_t connId = INVALID_CONN_ID;
  {
    const std::lock_guard<std::mutex> lock(m_peerMutex);
    if (!m_hasPeer) {
      return false;
    }
    connId = m_connId;
  }

  if (m_server != nullptr && connId != INVALID_CONN_ID) {
    m_server->disconnect(connId);
    return true;
  }
  return false;
}

bool SecurityCoordinator::onSecurityRequest() {
  if (isConnectedPeerBonded()) {
    return true;
  }

  return m_enrollmentAllowed.load();
}

void SecurityCoordinator::onPassKeyNotify(uint32_t passkey) {
  if (!m_enrollmentAllowed.load()) {
    log_w("Ignoring passkey notification outside enrollment mode");
    return;
  }

  if (!m_events.tryPush(PairingPasskeyEvent{ .value = passkey })) {
    log_w("Dropping passkey because BLE event queue is full");
  }
}

void SecurityCoordinator::onAuthenticationComplete(esp_ble_auth_cmpl_t result) {
  const bool wasEnrollmentAllowed = m_enrollmentAllowed.exchange(false);
  uint8_t failureReason = 0;
  if (!result.success) {
    failureReason = static_cast<uint8_t>(result.fail_reason);
  }

  if (wasEnrollmentAllowed
      && !m_events.tryPush(AuthenticationEvent{
        .success = result.success,
        .reason = failureReason,
      })) {
    log_w("Dropping authentication result because BLE event queue is full");
  }

  if (!result.success) {
    disconnectConnectedPeer();
  }
}

void SecurityCoordinator::onConnect(esp_ble_gatts_cb_param_t* param) {
  if (param == nullptr) {
    return;
  }

  {
    const std::lock_guard<std::mutex> lock(m_peerMutex);
    std::memcpy(m_peerAddress, param->connect.remote_bda, sizeof(m_peerAddress));
    m_connId = param->connect.conn_id;
    m_hasPeer = true;
  }

  // Legacy ESP32 cannot reject bonded RPAs in the controller, so enforce admission after host resolution.
#if !defined(SOC_BLE_DEVICE_PRIVACY_SUPPORTED) || SOC_BLE_DEVICE_PRIVACY_SUPPORTED != 1
  const bool bonded = isConnectedPeerBonded();
  const bool enrollmentAllowed = m_enrollmentAllowed.load();
  const bool accepted = bonded || enrollmentAllowed;
  log_i("BLE host admission: bonded=%d enrollment_allowed=%d accepted=%d", bonded, enrollmentAllowed, accepted);
  if (!accepted) {
    log_w("Disconnecting unbonded BLE peer outside enrollment mode");
    disconnectConnectedPeer();
  }
#endif
}

bool SecurityCoordinator::onDisconnect() {
  clearPeer();
  return m_enrollmentAllowed.exchange(false);
}

}  // namespace ble
