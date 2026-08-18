#include <Arduino.h>
#include <DHT.h>
#include <DHT_U.h>
#include <cstdint>
#include <ctime>
#include <sys/time.h>
#include <utility>
#include <Adafruit_Sensor.h>
#include "config.h"
#include "esp32-hal.h"
#include "state.h"
#include "main.h"
#include "utils/analog_reader.h"
#include "vfd.h"
#include "screen.h"
#include "ble/service.h"


static_assert(sizeof(std::time_t) == 8, "64-bit time_t is required");

static State g_state = {
  .isLedOn = true,
};

// --- Timers ---
static Timer g_ledTimer(LED_BLINK_INTERVAL, ledUpdate, false);
static Timer g_dhtTimer(2 * SECOND, dhtUpdate, true);

// --- Peripherals ---
static ble::WatchService g_ble;
static ScreenManager g_screen(vfd::Pins{
  .din = VFD_DIN_PIN,
  .clk = VFD_CLK_PIN,
  .cs = VFD_CS_PIN,
  .reset = VFD_RESET_PIN,
  .enable = VFD_EN_PIN,
});

static DHT_Unified g_dht(PIN_DHT22, DHT22);
static AnalogReader8 g_vol(PIN_VOL_BRIGHTNESS, 3, 100);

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

void dhtUpdate(Timer*) {
  sensors_event_t event = {};
  g_dht.temperature().getEvent(&event);
  g_state.temperature = event.temperature;
  g_dht.humidity().getEvent(&event);
  g_state.humidity = event.relative_humidity;
}

// Timers for routines running during regular mode.
// Notification animation timer is managed separately.
static Timer* g_watchDisplayTimers[] = {
  &g_ledTimer,
  &g_dhtTimer,
};


void setup() {
#ifdef USE_SERIAL
  Serial.begin(115200);
  delay(500);
#endif

  ledInit();
  g_dht.begin();
  g_screen.setup(g_state);

  const uint8_t vol = g_vol.setup();
  g_screen.setBrightness(vol);

  if (!g_ble.setup()) {
    g_state.dispatchNotification(StringValue::fromStatic("BLE init error"), false);
  }

  g_vol.setup();
  Timer::setup(g_watchDisplayTimers);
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

void loop() {
  bleEventUpdate();

  const uint32_t now = millis();
  for (Timer* timer : g_watchDisplayTimers) {
    if (timer != nullptr) {
      timer->tick();
    }
  }

  g_screen.update(g_state);
  if (g_vol.changed()) {
    const auto val = g_vol.read();
    g_screen.setBrightness(val);
  }
}
