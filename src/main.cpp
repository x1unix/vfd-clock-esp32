#include <Arduino.h>
#include <cstdint>
#include <ctime>
#include <sys/time.h>
#include <utility>
#include "config.h"
#include "esp32-hal-cpu.h"
#include "esp32-hal-gpio.h"
#include "esp32-hal.h"
#include "inputs.h"
#include "soc/soc.h"
#include "state.h"
#include "main.h"
#include "utils/string_value.h"
#include "vfd.h"
#include "screen.h"
#include "ble/service.h"


static_assert(sizeof(std::time_t) == 8, "64-bit time_t is required");

static State g_state = {};

// --- Peripherals ---
static ble::WatchService g_ble;
static InputsManager g_inputs(PIN_VOL_BRIGHTNESS, PIN_BTN_PAIR);
static ScreenManager g_screen(vfd::Pins{
  .din = VFD_DIN_PIN,
  .clk = VFD_CLK_PIN,
  .cs = VFD_CS_PIN,
  .reset = VFD_RESET_PIN,
  .enable = VFD_EN_PIN,
});

void setup() {
#ifdef USE_SERIAL
  Serial.begin(115200);
  delay(500);
  Serial.println("start");
#endif

  setCpuFrequencyMhz(CPU_FREQ_MODERATE);
  g_inputs.setup(g_state);
  g_screen.setup(g_state);
  g_ble.publishClimate(g_state.climate);

  if (!g_ble.setup()) {
    g_state.dispatchNotification(StringValue::fromStatic("BLE init error"), false);
  }

  g_state.repaintWatchScreen = true;
}

void bleEventUpdate() {
  while (auto event = g_ble.popEvent()) {
    if (auto* dateTime = std::get_if<ble::DateTimeEvent>(&*event)) {
      tm localTime = {};
      if (localtime_r(&dateTime->value.tv_sec, &localTime) != nullptr) {
        g_state.configureTime(localTime);
      }
      continue;
    }

    if (auto* notification = std::get_if<ble::NotificationEvent>(&*event)) {
      g_state.dispatchNotification(std::move(notification->text), notification->persist);
      continue;
    }

    if (auto* passkey = std::get_if<ble::PairingPasskeyEvent>(&*event)) {
      if (g_state.pairing.stage == PairingStage::WaitForDevice) {
        g_state.setPairingStage(PairingStage::PassKeyWait, passkey->value);
      }
      continue;
    }

    if (auto* authentication = std::get_if<ble::AuthenticationEvent>(&*event)) {
      g_ble.endPairingMode(authentication->success);
      g_state.resetPairingStage();
      continue;
    }

    if (std::holds_alternative<ble::PairingDisconnectedEvent>(*event)) {
      g_state.resetPairingStage();
    }
  }
}

void checkInputChanges() {
  const uint8_t changeset = g_inputs.update(g_state);

  if (changeset & InputFlag::BRIGHTNESS) {
    g_screen.setBrightness(g_state.brightness);
  }

  if (changeset & InputFlag::TEMPERATURE) {
    g_ble.publishClimate(g_state.climate);
  }

  if (changeset & InputFlag::PAIR_BUTTON) {
    if (g_state.pairing.stage == PairingStage::None) {
      g_ble.endPairingMode();
      return;
    }

    if (!g_ble.beginPairingMode()) {
      g_state.resetPairingStage();
    }
  }
}

void loop() {
  bleEventUpdate();

  checkInputChanges();
  if (g_state.pairing.stage != PairingStage::None
      && Timer::intervalCompare(BLE_PAIRING_TIMEOUT_INTERVAL, millis(), g_state.pairing.startedMillis)) {
    g_ble.endPairingMode();
    g_state.resetPairingStage();
  }
  g_screen.update(g_state);

  // yield to allow rtos to switch context
  // TODO: use xTaskStart instead of `millis` timers?
  delay(5);
}
