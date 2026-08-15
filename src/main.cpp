#include <Arduino.h>
#include <DHT.h>
#include <DHT_U.h>
#include "Adafruit_Sensor.h"
#include "config.h"
#include "main.h"
#include "vfd.h"
#include "sprites.h"
#include "utils.h"

static State g_state = {
  .isLedOn = true,
  .showSemicolon = true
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

void clockUpdate(Timer*) {
  g_vfd.write(2, g_state.showSemicolon ? ':' : ' ');
  g_state.showSemicolon = !g_state.showSemicolon;

  bool minute_updated = !g_state.isInitialized;
  bool hour_updated = !g_state.isInitialized;

  g_state.seconds++;
  if (g_state.seconds == 60) {
    g_state.seconds = 0;
    g_state.minutes++;
    minute_updated = true;
  }
  if (g_state.minutes == 60) {
    g_state.hours++;
    g_state.minutes = 0;
    minute_updated = true;
    hour_updated = true;
  }

  if (g_state.hours == 24) {
    g_state.hours = 0;
    g_state.minutes = 0;
    hour_updated = true;
    minute_updated = true;
  }

  char buff[3] = { 0, 0, 0 };
  if (hour_updated) {
    renderNumber(g_state.hours, '0', buff, 2);
    g_vfd.write(0, buff);
  }

  if (minute_updated) {
    renderNumber(g_state.minutes, '0', buff, 2);
    g_vfd.write(3, buff);
  }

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
      timer->tick(now);
    }
  }
}
