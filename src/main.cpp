#include <Arduino.h>
#include <DHT.h>
#include <DHT_U.h>
#include <array>
#include <cstdint>
#include <ctime>
#include <sys/time.h>
#include <Adafruit_Sensor.h>
#include "config.h"
#include "esp32-hal.h"
#include "state.h"
#include "main.h"
#include "vfd.h"
#include "sprites.h"
#include "text.h"
#include "ble.h"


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
static BLEWatchService g_ble;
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
  g_state.repaintWatchScreen = true;

  if (g_state.minutes > 0) {
    // Demo: reduce brightness
    g_vfd.setBrightness(0x80);
  }
}

void slideshowUpdate(Timer*) {
  switch (g_state.slide) {
    case SlideState::Date:
      {
        // g_vfd.write(5, " Wed 12 Aug");
        g_vfd.write(5, " -Set Date-");
        g_state.slide = SlideState::Temperature;
        break;
      }
    case SlideState::Temperature:
      {
        std::array<char, SIZE_SEGMENT_WIDTH> buf;
        buf.fill(' ');

        float f_humidity = g_state.humidity;
        if (!isnan(f_humidity) && f_humidity >= 0.0f && f_humidity <= 100.0f) {
          uint8_t u_humidity = (uint8_t)f_humidity;
          renderNumber(u_humidity, ' ', buf.data() + BUF_POS_HUMIDITY_TEXT, 2);
        }

        formatTemp(g_state.temperature, buf.data() + BUF_POS_TEMP_TEXT);

        // Icons
        buf[BUF_POS_TEMP_ICON] = 2;      // temperature
        buf[BUF_POS_HUMIDITY_ICON] = 3;  // humidity

        g_vfd.write(WATCH_SEGMENT_WIDTH, buf.data(), buf.size());
        g_state.slide = SlideState::Date;
        break;
      }
  }
}

// demo timer to simulate appearing notification.
static Timer g_demoTextTimer(3 * SECOND, demoTextEnter, false);
static Timer g_notificationTimer(5 * SECOND, onNotificationAnimationFrame, false);

// Timers for routines running during regular mode.
// Notification animation timer is managed separately.
static Timer* g_watchDisplayTimers[] = {
  &g_ledTimer,
  &g_dhtTimer,
  &g_clockTimer,
  &g_slideshowTimer,
};

// stubs to debug UI for incoming notifications.
void demoTextEnter(Timer* t) {
  // This is oneshot timer.
  t->stop();

  // Stop rendering UI
  g_ledTimer.stop();
  g_clockTimer.stop();
  g_slideshowTimer.stop();

  // set state
  g_state.notification = {
    .messagePtr = "Slack: Joe Doe - Message",
    .messageLen = 24,
    .isStatic = true,  // This is a static string, don't free after notification ends.
  };

  // schedule animation
  g_state.notification.painter = g_state.notification.messageLen > DISPLAY_DIGITS ? scrollNotificationRenderer : staticNotificationRenderer;
  g_notificationTimer.reset();
  Timer::setup(&g_notificationTimer);
}

void onNotificationAnimationFrame(Timer* t) {
  if (g_state.notification.painter == nullptr) {
    g_state.cleanNotification();
    g_slideshowTimer.reset();
    g_clockTimer.reset();

    // cleanup display
    char buff[DISPLAY_DIGITS] = {};
    for (uint8_t i = 0; i < DISPLAY_DIGITS; i++) {
      buff[i] = ' ';
    }
    g_vfd.write(0, buff, DISPLAY_DIGITS);

    Timer::setup(g_watchDisplayTimers);
    return;
  }

  const auto nextState = g_state.notification.painter(t, g_vfd, g_state.notification);
  g_state.notification = nextState;
}

NotificationState staticNotificationRenderer(Timer* t, vfd::Display& d, NotificationState state) {
  t->setInterval(5 * SECOND);

  if (state.messageLen >= DISPLAY_DIGITS) {
    d.write(0, state.messagePtr, DISPLAY_DIGITS);
  } else {
    const size_t leftPadding = (DISPLAY_DIGITS - state.messageLen) / 2;
    char buf[DISPLAY_DIGITS];
    for (size_t i = 0; i < DISPLAY_DIGITS; i++) {
      buf[i] = ' ';
    }
    for (size_t i = 0; i < state.messageLen; i++) {
      buf[leftPadding + i] = state.messagePtr[i];
    }

    d.write(0, buf, DISPLAY_DIGITS);
  }

  // afaik state is copied here.
  state.painter = nullptr;
  return state;
}

NotificationState scrollNotificationRenderer(Timer* t, vfd::Display& d, NotificationState state) {
  if (state.offset == 0) {
    t->setInterval(500);
  }

  if (state.messageLen - state.offset < DISPLAY_DIGITS) {
    // End animation on scroll end
    state.painter = nullptr;
    return state;
  }

  // Scroll one char per frame
  const char* chunk = state.messagePtr + state.offset;  // skip n bytes
  d.write(0, chunk, DISPLAY_DIGITS);
  state.offset++;
  return state;
}

void setup() {
  ledInit();
  g_dht.begin();
  g_vfd.setup();

  // Upload glyphs
  for (uint8_t slot = 0; slot < CGRAM_SPRITE_COUNT; ++slot) {
    g_vfd.loadGlyph(slot, cgram_sprites[slot]);
  }

  if (!g_ble.setup()) {
    g_vfd.write(0, "BLE init error");
    delay(5 * SECOND);
  }

  g_notificationTimer.stop();
  // g_demoTextTimer.reset();  // configured and scheduled separately
  Timer::setup(g_watchDisplayTimers);
  g_state.repaintWatchScreen = true;
}

void loop() {
  const uint32_t now = millis();
  g_demoTextTimer.tick();
  g_notificationTimer.tick();
  for (Timer* timer : g_watchDisplayTimers) {
    if (timer != nullptr) {
      timer->tick();
    }
  }
}
