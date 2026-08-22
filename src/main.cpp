#include <Arduino.h>
#include <cstdint>
#include <ctime>
#include <sys/time.h>
#include <utility>
#include "HardwareSerial.h"
#include "config.h"
#include "esp32-hal-gpio.h"
#include "esp32-hal.h"
#include "inputs.h"
#include "state.h"
#include "main.h"
#include "utils/string_value.h"
#include "vfd.h"
#include "screen.h"
#include "ble/service.h"


static_assert(sizeof(std::time_t) == 8, "64-bit time_t is required");

static State g_state = {
  .isLedOn = true,
};

// --- Timers ---
static Timer g_ledTimer(LED_BLINK_INTERVAL, ledUpdate, false);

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

// --- LED ---
void ledInit() {
  g_state.isLedOn = true;
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, HIGH);
}

void ledUpdate(Timer*) {
  g_state.isLedOn = !g_state.isLedOn;
  digitalWrite(PIN_LED, g_state.isLedOn ? HIGH : LOW);
}

static uint32_t g_dbgMillis = 0;
void setup() {
#ifdef USE_SERIAL
  Serial.begin(115200);
  delay(500);
  Serial.println("start");
#endif

  g_dbgMillis = millis();
  ledInit();
  g_inputs.setup(g_state);
  g_screen.setup(g_state);

  if (!g_ble.setup()) {
    g_state.dispatchNotification(StringValue::fromStatic("BLE init error"), false);
  }

  g_ledTimer.reset();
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
    }
  }
}

void checkInputChanges() {
  const uint8_t changeset = g_inputs.update(g_state);

  if (changeset & InputFlag::BRIGHTNESS) {
    g_screen.setBrightness(g_state.brightness);
  }

  if (changeset & InputFlag::PAIR_BUTTON) {
    if (g_state.pairing.stage == PairingStage::None) {
      // TODO: undo pair and discovery.
      return;
    }

    // TODO: call BLE service for discover start.
  }
}

void loop() {
  bleEventUpdate();

  g_ledTimer.tick();
  checkInputChanges();
  g_screen.update(g_state);
}
