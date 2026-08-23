#include <BLEAdvertising.h>
#include <BLEDevice.h>
#include <BLESecurity.h>
#include <atomic>
#include <esp32-hal-log.h>
#include <esp_gap_ble_api.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <soc/soc_caps.h>
#include <vector>
#include "ble.h"
#include "service.h"

namespace ble {

namespace {

constexpr uint16_t kAdvertisingIntervalUnitUs = 625;
constexpr uint16_t kBondedAdvertisingIntervalMs = 1000;
constexpr uint16_t kPairingAdvertisingMinIntervalMs = 30;
constexpr uint16_t kPairingAdvertisingMaxIntervalMs = 50;
constexpr uint32_t kLocalPrivacyConfigTimeoutMs = 5000;

StaticSemaphore_t g_localPrivacyCompletionStorage;
SemaphoreHandle_t g_localPrivacyCompletion = nullptr;
std::atomic<esp_bt_status_t> g_localPrivacyStatus = ESP_BT_STATUS_FAIL;

void gapEventHandler(esp_gap_ble_cb_event_t event, esp_ble_gap_cb_param_t* param) {
  if (event != ESP_GAP_BLE_SET_LOCAL_PRIVACY_COMPLETE_EVT || param == nullptr) {
    return;
  }

  g_localPrivacyStatus.store(param->local_privacy_cmpl.status);
  if (g_localPrivacyCompletion != nullptr) {
    xSemaphoreGive(g_localPrivacyCompletion);
  }
}

constexpr uint16_t advertisingIntervalFromMs(uint16_t intervalMs) {
  return static_cast<uint16_t>((intervalMs * 1000U) / kAdvertisingIntervalUnitUs);
}

// Classic ESP32 cannot resolve peer RPAs while applying the controller allowlist.
#if defined(SOC_BLE_DEVICE_PRIVACY_SUPPORTED) && SOC_BLE_DEVICE_PRIVACY_SUPPORTED == 1
esp_ble_wl_addr_type_t allowlistAddressType(esp_ble_addr_type_t addressType) {
  if (addressType == BLE_ADDR_TYPE_RANDOM || addressType == BLE_ADDR_TYPE_RPA_RANDOM) {
    return BLE_WL_ADDR_TYPE_RANDOM;
  }
  return BLE_WL_ADDR_TYPE_PUBLIC;
}
#endif

}  // namespace

WatchService::WatchService()
  : m_dtCtrl(m_events), m_watchCtrl(m_events), m_securityCoordinator(m_events, m_enrollmentAllowed) {}

bool WatchService::setup() {
  // Uses bluedroid stack. I couldn't get NimBLE to work w/o build hacks.
  if (!BLEDevice::init(DEVICE_NAME)) {
    return false;
  }

  g_localPrivacyCompletion = xSemaphoreCreateBinaryStatic(&g_localPrivacyCompletionStorage);
  BLEDevice::setCustomGapHandler(gapEventHandler);
  if (esp_ble_gap_config_local_privacy(true) != ESP_OK) {
    log_e("Failed to request BLE local privacy");
    return false;
  }

  m_bleServer = BLEDevice::createServer();
  if (m_bleServer == nullptr) {
    return false;
  }
  m_bleServer->advertiseOnDisconnect(false);
  m_advertising = BLEDevice::getAdvertising();
  if (m_advertising == nullptr) {
    return false;
  }

  BLESecurity::setKeySize();
  BLESecurity::setInitEncryptionKey();
  BLESecurity::setRespEncryptionKey();
  BLESecurity::setCapability(ESP_IO_CAP_OUT);
  BLESecurity::setAuthenticationMode(true, true, true);
  BLESecurity::regenPassKeyOnConnect(false);
  BLESecurity::setForceAuthentication(false);
  m_securityCoordinator.setup(m_bleServer);
  m_bleServer->setCallbacks(this);

  // NOTE: callbacks are running on separate core (0).
  // Main loop runs on core 1.
  if (!m_dtCtrl.setup(m_bleServer, m_advertising)) {
    return false;
  }

  if (!m_environmentalCtrl.setup(m_bleServer, m_advertising)) {
    return false;
  }

  if (!m_watchCtrl.setup(m_bleServer, m_advertising)) {
    return false;
  }

  m_advertising->setScanResponse(true);
  m_advertising->setMinPreferred(0x06);  // functions that help with iPhone connections issue
  m_advertising->setMaxPreferred(0x12);
  m_advertising->setScanFilter(false, false);

  if (xSemaphoreTake(g_localPrivacyCompletion, pdMS_TO_TICKS(kLocalPrivacyConfigTimeoutMs)) != pdTRUE) {
    log_e("Timed out configuring BLE local privacy");
    return false;
  }
  if (g_localPrivacyStatus.load() != ESP_BT_STATUS_SUCCESS) {
    log_e("Failed to configure BLE local privacy: status=%d", g_localPrivacyStatus.load());
    return false;
  }

  m_isInitialized = true;
  return resumeBondedAdvertising();
}

void WatchService::publishClimate(const ClimateState& climate) {
  m_environmentalCtrl.publish(climate);
}

std::optional<Event> WatchService::popEvent() {
  return m_events.tryPop();
}

bool WatchService::beginPairingMode() {
  if (!m_isInitialized || m_enrollmentAllowed.exchange(true)) {
    return false;
  }

  BLEDevice::stopAdvertising();
  m_advertising->setScanFilter(false, false);
  m_advertising->setMinInterval(advertisingIntervalFromMs(kPairingAdvertisingMinIntervalMs));
  m_advertising->setMaxInterval(advertisingIntervalFromMs(kPairingAdvertisingMaxIntervalMs));
  BLESecurity::setPassKey(false);
  BLEDevice::startAdvertising();
  return true;
}

void WatchService::endPairingMode(bool keepConnection) {
  if (!m_isInitialized) {
    return;
  }

  m_enrollmentAllowed.store(false);
  BLEDevice::stopAdvertising();
  if (keepConnection || m_securityCoordinator.disconnectConnectedPeer()) {
    return;
  }
  resumeBondedAdvertising();
}

bool WatchService::refreshBondedAllowlist() {
  // Classic ESP32 cannot use its controller allowlist to admit bonded peers using RPAs.
#if defined(SOC_BLE_DEVICE_PRIVACY_SUPPORTED) && SOC_BLE_DEVICE_PRIVACY_SUPPORTED == 1
  if (esp_ble_gap_clear_whitelist() != ESP_OK) {
    log_e("Failed to clear BLE allowlist");
    return false;
  }

  int count = esp_ble_get_bond_device_num();
  if (count < 0) {
    log_e("Failed to get BLE bond count");
    return false;
  }
  if (count == 0) {
    return true;
  }

  std::vector<esp_ble_bond_dev_t> bonds(static_cast<size_t>(count));
  if (esp_ble_get_bond_device_list(&count, bonds.data()) != ESP_OK) {
    log_e("Failed to get BLE bond list");
    return false;
  }

  for (auto& bond : bonds) {
    uint8_t* address = bond.bd_addr;
    esp_ble_addr_type_t addressType = bond.bd_addr_type;
    if ((bond.bond_key.key_mask & ESP_LE_KEY_PID) != 0) {
      address = bond.bond_key.pid_key.static_addr;
      addressType = bond.bond_key.pid_key.addr_type;
    }

    if (esp_ble_gap_update_whitelist(true, address, allowlistAddressType(addressType)) != ESP_OK) {
      log_e("Failed to add bonded peer to BLE allowlist");
      return false;
    }
  }
  return true;
#else
  return true;
#endif
}

bool WatchService::resumeBondedAdvertising() {
  if (!m_isInitialized) {
    return false;
  }

  BLEDevice::stopAdvertising();
  const int count = esp_ble_get_bond_device_num();
  if (count < 0) {
    log_e("Failed to get BLE bond count before advertising");
    return false;
  }
  // Controller filtering is valid only when the SoC can resolve the initiator RPA before admission.
#if defined(SOC_BLE_DEVICE_PRIVACY_SUPPORTED) && SOC_BLE_DEVICE_PRIVACY_SUPPORTED == 1
  if (!refreshBondedAllowlist()) {
    return false;
  }
#endif
  if (count == 0) {
    return true;
  }

  // Legacy ESP32 must admit the link so Bluedroid can resolve the RPA in the host.
#if defined(SOC_BLE_DEVICE_PRIVACY_SUPPORTED) && SOC_BLE_DEVICE_PRIVACY_SUPPORTED == 1
  m_advertising->setScanFilter(true, true);
  log_i("BLE bonded advertising: admission=controller-filter-accept-list filter=scan-and-connect-allowlist");
#else
  m_advertising->setScanFilter(false, false);
  log_i("BLE bonded advertising: admission=host-bond-check filter=all");
#endif
  const uint16_t interval = advertisingIntervalFromMs(kBondedAdvertisingIntervalMs);
  m_advertising->setMinInterval(interval);
  m_advertising->setMaxInterval(interval);
  BLEDevice::startAdvertising();
  return true;
}

void WatchService::onConnect(BLEServer*, esp_ble_gatts_cb_param_t* param) {
  m_securityCoordinator.onConnect(param);
}

void WatchService::onDisconnect(BLEServer*, esp_ble_gatts_cb_param_t*) {
  const bool duringPairing = m_securityCoordinator.onDisconnect();
  resumeBondedAdvertising();

  if (duringPairing && !m_events.tryPush(PairingDisconnectedEvent{})) {
    log_w("Dropping pairing disconnect because BLE event queue is full");
  }
}

int WatchService::bondCount() const {
  if (!m_isInitialized) {
    return -1;
  }
  return esp_ble_get_bond_device_num();
}

bool WatchService::clearAllBonds() {
  if (!m_isInitialized) {
    return false;
  }

  endPairingMode();
  int count = esp_ble_get_bond_device_num();
  if (count < 0) {
    return false;
  }
  if (count == 0) {
    return true;
  }

  std::vector<esp_ble_bond_dev_t> bonds(static_cast<size_t>(count));
  if (esp_ble_get_bond_device_list(&count, bonds.data()) != ESP_OK) {
    return false;
  }

  bool success = true;
  for (auto& bond : bonds) {
    if (esp_ble_remove_bond_device(bond.bd_addr) != ESP_OK) {
      success = false;
    }
  }
  BLEDevice::stopAdvertising();
  if (esp_ble_gap_clear_whitelist() != ESP_OK) {
    success = false;
  }
  return success;
}

}  // namespace ble
