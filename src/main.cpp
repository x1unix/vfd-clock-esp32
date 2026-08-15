#include <Arduino.h>
#include <DHT.h>
#include <DHT_U.h>
#include <ctime>
#include <sys/time.h>
#include "Adafruit_Sensor.h"
#include "config.h"
#include "state.h"
#include "main.h"
#include "vfd.h"
#include "sprites.h"
#include "utils.h"

static_assert(sizeof(std::time_t) == 8, "64-bit time_t is required");

static State g_state = {
  .isLedOn = true,
};

// --- Timers ---
static Timer g_ledTimer(LED_BLINK_INTERVAL, ledUpdate, false);
static Timer g_dhtTimer(2 * SECOND, dhtUpdate, true);
static Timer g_clockTimer(SECOND, clockUpdate, true);
static Timer g_slideshowTimer(5 * SECOND, slideshowUpdate, true);

// --- Peripherals ---
static DHT_Unified g_dht(PIN_DHT22, DHT22);
static vfd::Display g_vfd(DISPLAY_DIGITS, vfd::Pins{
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

void dhtUpdate(Timer*) {
  sensors_event_t event = {};
  g_dht.temperature().getEvent(&event);
  g_state.temperature = event.temperature;
  g_dht.humidity().getEvent(&event);
  g_state.humidity = event.relative_humidity;
}

void clockReportError(uint8_t code) {
  g_state.clockState |= CLOCK_ERR;
  char buf[] = { 0, 0, 0 };
  renderNumber(code, '0', buf, 2);
  g_vfd.write(0, "ERR");
  g_vfd.write(3, buf);
}

void clockUpdate(Timer*) {
  // TODO: use setenv() and tzset() when BLE is implemented.

  timeval tv{};
  if (gettimeofday(&tv, nullptr)) {
    clockReportError(0x1);
    return;
  }

  // Store absolute time in state, will be needed to report via BLE.
  g_state.time = tv;
  time_t timestamp = tv.tv_sec;
  tm localTime{};
  if (localtime_r(&timestamp, &localTime) == nullptr) {
    clockReportError(0x2);
    return;
  }

  // Timer fires no sooner than every second, therefore always repaint colon.
  const bool showSemicolon = (tv.tv_sec % 2) == 0;
  g_vfd.write(2, showSemicolon ? ':' : ' ');

  // uint32_t is needed as renderNumber only supports unsigned.
  const uint32_t hour = localTime.tm_hour;
  const uint32_t mins = localTime.tm_min;

  // Repaint what's changed.
  char buff[3] = { 0, 0, 0 };
  if (g_state.updateHours(hour)) {
    renderNumber(hour, '0', buff, 2);
    g_vfd.write(0, buff);
  }

  if (g_state.updateMinutes(mins)) {
    renderNumber(mins, '0', buff, 2);
    g_vfd.write(3, buff);
  }

  // Reset error state
  g_state.clockState &= ~CLOCK_ERR;

  if (g_state.minutes > 0) {
    // Demo: reduce brightness
    g_vfd.setBrightness(0x80);
  }
}

void slideshowUpdate(Timer*) {
  switch (g_state.slide) {
    case SlideState::Date:
      {
        g_vfd.write(5, " Wed 12 Aug");
        g_state.slide = SlideState::Temperature;
        break;
      }
    case SlideState::Temperature:
      {
        char buff[6] = { 0, 0, 0, 0, 0, 0 };  // shared for temp and humidity
        float f_humidity = g_state.humidity;
        if (!isnan(f_humidity) && f_humidity >= 0.0f && f_humidity <= 100.0f) {
          uint8_t u_humidity = (uint8_t)f_humidity;
          renderNumber(u_humidity, ' ', buff, 2);
        }
        g_vfd.write(13, buff);

        formatTemp(g_state.temperature, buff);
        g_vfd.write(6, buff);

        // Render icons
        g_vfd.write(11, 2);
        g_vfd.write(15, 3);

        g_state.slide = SlideState::Date;
        break;
      }
  }
}

static Timer* g_timers[] = {
  &g_ledTimer, &g_dhtTimer, &g_clockTimer, &g_slideshowTimer
};

void setup() {
  ledInit();
  g_dht.begin();
  g_vfd.setup();

  // Upload glyphs
  for (uint8_t slot = 0; slot < CGRAM_SPRITE_COUNT; ++slot) {
    g_vfd.loadGlyph(slot, cgram_sprites[slot]);
  }

  Timer::setup(g_timers);
  g_state.isInitialized = true;
}

void loop() {
  const uint32_t now = millis();
  for (Timer* timer : g_timers) {
    if (timer != nullptr) {
      timer->tick();
    }
  }
}
