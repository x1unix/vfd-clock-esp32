#pragma once

#include <BLE2902.h>
#include <BLEAdvertising.h>
#include <BLECharacteristic.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <atomic>
#include <cstdint>

constexpr const char* BLE_DEVICE_NAME = "VfdTime Mark I";

constexpr uint32_t BLE_CHAR_WO = BLECharacteristic::PROPERTY_WRITE;
constexpr uint32_t BLE_CHAR_RWN = BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_NOTIFY;

/**
 * Manages pushes and other watch-specific stuff.
 */
class BLEWatchHandler : BLECharacteristicCallbacks {
private:
  BLEService* m_svc = nullptr;
  BLECharacteristic m_charPush;
public:
  static constexpr const char* SERVICE_ID = "c180e15e-6fc4-cafe-babe-0d2f83b57200";
  static constexpr const char* CHAR_ID_PUSHMSG = "c180e15e-6fc4-cafe-babe-0d2f83b57202";

  BLEWatchHandler();
  bool setup(BLEServer* srv, BLEAdvertising* adv);
  void onWrite(BLECharacteristic* chr) override;

  // Prevent copy
  BLEWatchHandler(const BLEWatchHandler&) = delete;
  BLEWatchHandler& operator=(const BLEWatchHandler&) = delete;
  BLEWatchHandler(BLEWatchHandler&&) = delete;
  BLEWatchHandler& operator=(BLEWatchHandler&&) = delete;
};


/**
 * Manages date and time characteristics.
 *
 * Exposes a standard current time service and uses current time characteristic to set time.
 * Standard requires to implement both read, write and notify.
 */
class BLEDateTimeHandler : BLECharacteristicCallbacks {
private:
  BLEService* m_svc = nullptr;
  BLECharacteristic m_charDateTime;
  BLE2902 m_clientConfig;
  std::atomic_bool m_clockUpdated = false;
  uint8_t m_adjustReason = 0;

  bool refreshCurrentTime(BLECharacteristic* chr);
public:
  static constexpr const uint16_t SERVICE_ID = 0x1805;               // Current time service
  static constexpr const uint16_t CHAR_ID_CT = 0x2A2B;               // Current time (date + time)
  static constexpr const uint16_t CHAR_ID_LOCAL_TIME_INFO = 0x2A0F;  // Local time info (tz + DST), unused.

  BLEDateTimeHandler();
  bool setup(BLEServer* srv, BLEAdvertising* adv);
  bool consumeClockUpdate();
  void onRead(BLECharacteristic* chr) override;
  void onWrite(BLECharacteristic* chr) override;
  void onNotify(BLECharacteristic* chr) override;

  // Prevent copy
  BLEDateTimeHandler(const BLEDateTimeHandler&) = delete;
  BLEDateTimeHandler& operator=(const BLEDateTimeHandler&) = delete;
  BLEDateTimeHandler(BLEDateTimeHandler&&) = delete;
  BLEDateTimeHandler& operator=(BLEDateTimeHandler&&) = delete;
};

/**
 * Service to control BLE 
 */
class BLEWatchService {
private:
  bool m_isInitialized = false;
  BLEServer* m_bleServer = nullptr;
  BLEDateTimeHandler m_dtCtrl;
  BLEWatchHandler m_watchCtrl;
public:
  BLEWatchService() = default;
  bool setup();
  bool consumeClockUpdate();

  // Prevent copy
  BLEWatchService(const BLEWatchService&) = delete;
  BLEWatchService& operator=(const BLEWatchService&) = delete;
  BLEWatchService(BLEWatchService&&) = delete;
  BLEWatchService& operator=(BLEWatchService&&) = delete;
};
