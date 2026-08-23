#include <cstddef>
#include <vfd.h>
#include "screen.h"
#include "config.h"
#include "esp32-hal.h"
#include "state.h"
#include "timer.h"
#include "config.h"
#include "sprites.h"
#include "utils/text.h"

ScreenManager::ScreenManager(vfd::Pins vfdPins)
  : m_vfd(DISPLAY_DIGITS, vfdPins), m_clockTimer(SECOND), m_sidebarTimer(5 * SECOND) {}

void ScreenManager::setup(State &state) {
  m_vfd.setup();

  // Upload glyphs
  for (uint8_t slot = 0; slot < CGRAM_SPRITE_COUNT; ++slot) {
    m_vfd.loadGlyph(slot, cgram_sprites[slot]);
  }

  m_vfd.setBrightness(state.brightness);

  m_vfd.write(0, " VFDTime Mark I ");
  delay(1000);

  m_clockTimer.reset();
  m_sidebarTimer.reset();
  clockUpdate(state);
  slideshowUpdate(state);
  state.repaintWatchScreen = false;
}

void ScreenManager::update(State &state) {
  if (state.pairing.stage != PairingStage::None) {
    handlePairingMode(state);
    return;
  }

  const bool wasAnimScheduled = state.notif.anim != TextAnimationType::None;
  if (handleAnimation(state.notif)) {
    return;
  }

  if (wasAnimScheduled || state.repaintWatchScreen) {
    // Animation ended, cleanup.
    state.cleanNotification();
    m_clockTimer.reset();
    m_sidebarTimer.reset();
    clockUpdate(state);
    slideshowUpdate(state);
    state.repaintWatchScreen = false;
  }

  if (m_clockTimer.tick()) {
    clockUpdate(state);
  }

  if (m_sidebarTimer.tick()) {
    slideshowUpdate(state);
  }
}

void ScreenManager::handlePairingMode(State &state) {
  if (!state.repaintWatchScreen) {
    // Still on the same stage as before, skip update.
    return;
  }

  // Mark change as consumed.
  state.repaintWatchScreen = false;

  switch (state.pairing.stage) {
    case PairingStage::WaitForDevice:
      {
        m_vfd.write(0, "BLE Pairing Mode");
        break;
      }
    case PairingStage::PassKeyWait:
      {
        constexpr uint8_t codeWidth = 6;
        constexpr char label[] = "Pair PIN: ";

        renderNumber(state.pairing.code, '0', m_notifBuf, codeWidth);
        m_vfd.write(0, label);
        m_vfd.write(sizeof(label) - 1, m_notifBuf, codeWidth);
        break;
      }
    default: break;
  }
}

void ScreenManager::setBrightness(uint8_t val) {
  m_vfd.setBrightness(val);
}

bool ScreenManager::handleAnimation(NotificationState &state) {
  const std::string_view text = state.text.view();
  if (state.anim == TextAnimationType::None || text.empty()) {
    return false;
  }


  const uint32_t now = millis();
  const bool intervalElapsed = Timer::intervalCompare(state.speed, now, state.prevMillis);
  if (state.frameCount > 0 && !intervalElapsed) {
    // First frame renders immediatelly.
    // For next frames - wait for animation frame arrival.
    return true;
  }

  state.frameCount++;
  state.prevMillis = now;
  switch (state.anim) {
    case TextAnimationType::Static:
      {
        // Static text has a single animation frame.
        // Stop displaying text on interval end.
        if (state.frameCount != 1) {
          return state.persist;
        }

        staticTextFrame(text);
        return true;
      }
    case TextAnimationType::Scroll:
      {
        const bool ok = scrollTextFrame(text, state.scrollOffset);
        if (state.persist && !ok) {
          // Scroll back and repeat on next frame.
          state.scrollOffset = 0;
          return true;
        }

        if (ok) {
          state.scrollOffset++;
        }

        return ok;
      }
    default: return false;
  }
}

void ScreenManager::staticTextFrame(std::string_view text) {
  if (text.size() == DISPLAY_DIGITS) {
    m_vfd.write(0, text.data(), text.size());
    return;
  }

  // Align text on center
  const size_t leftPadding = (DISPLAY_DIGITS - text.size()) / 2;
  for (size_t i = 0; i < DISPLAY_DIGITS; i++) { m_notifBuf[i] = ' '; }

  for (size_t i = 0; i < text.size(); i++) { m_notifBuf[leftPadding + i] = text[i]; }

  m_vfd.write(0, m_notifBuf, DISPLAY_DIGITS);
}

bool ScreenManager::scrollTextFrame(std::string_view text, size_t offset) {
  if (offset > text.size() || text.size() - offset < DISPLAY_DIGITS) {
    // Reached end
    return false;
  }

  // Scroll one char per frame
  const char *chunk = text.data() + offset;  // skip n bytes
  m_vfd.write(0, chunk, DISPLAY_DIGITS);
  return true;
}

void ScreenManager::reset() {
  // todo
}

void ScreenManager::slideshowUpdate(State &state) {
  switch (state.slide) {
    case SlideState::Date:
      {
        state.slide = SlideState::Temperature;
        if ((state.clockState & CLOCK_ERR) != 0) {
          m_vfd.write(5, " Clock Err!");
          return;
        }

        if ((state.clockState & CLOCK_SET) == 0) {
          m_vfd.write(5, " -Set Date-");
          return;
        }

        formatDate(state.time, m_statusBuf.data());
        m_vfd.write(WATCH_SEGMENT_WIDTH, m_statusBuf.data(), m_statusBuf.size());
        break;
      }
    case SlideState::Temperature:
      {
        state.slide = SlideState::Date;
        if (state.climate.error != 0) {
          // Print sensor error
          const size_t n = i16ToHex(state.climate.error, m_statusBuf.data());
          m_vfd.write(WATCH_SEGMENT_WIDTH, "   ERR ");
          m_vfd.write(DISPLAY_DIGITS - n, m_statusBuf.data(), n);
          return;
        }

        m_statusBuf.fill(' ');
        float f_humidity = state.climate.humidity;
        if (!isnan(f_humidity) && f_humidity >= 0.0f && f_humidity <= 100.0f) {
          uint8_t u_humidity = (uint8_t)f_humidity;
          renderNumber(u_humidity, ' ', m_statusBuf.data() + BUF_POS_HUMIDITY_TEXT, 2);
        }

        formatTemp(state.climate.temperature, m_statusBuf.data() + BUF_POS_TEMP_TEXT);

        // Icons
        m_statusBuf[BUF_POS_TEMP_ICON] = 2;      // temperature
        m_statusBuf[BUF_POS_HUMIDITY_ICON] = 3;  // humidity

        m_vfd.write(WATCH_SEGMENT_WIDTH, m_statusBuf.data(), m_statusBuf.size());
        break;
      }
  }
}

void ScreenManager::clockUpdate(State &state) {
  // TODO: use setenv() and tzset() when BLE is implemented.

  timeval tv{};
  if (gettimeofday(&tv, nullptr)) {
    clockReportError(state, 0x1);
    return;
  }

  time_t timestamp = tv.tv_sec;
  tm localTime{};
  if (localtime_r(&timestamp, &localTime) == nullptr) {
    clockReportError(state, 0x2);
    return;
  }

  // Timer fires no sooner than every second, therefore always repaint colon.
  const char colonChar = (tv.tv_sec % 2) == 0 ? ':' : ' ';
  const bool isChanged = state.updateTime(localTime);
  if (!isChanged) {
    // Just redraw colon
    m_vfd.write(2, colonChar);
    return;
  }

  // Repaint on change.
  char buf[WATCH_SEGMENT_WIDTH + 1] = {};
  buf[2] = colonChar;

  // uint32_t is needed as renderNumber only supports unsigned.
  const uint32_t hour = localTime.tm_hour;
  const uint32_t mins = localTime.tm_min;

  renderNumber(hour, '0', buf, 2);
  renderNumber(mins, '0', buf + 3, 2);
  m_vfd.write(0, buf);
}

void ScreenManager::clockReportError(State &state, uint8_t code) {
  state.clockState |= CLOCK_ERR;
  char buf[] = { 0, 0, 0 };
  renderNumber(code, '0', buf, 2);
  m_vfd.write(0, "ERR");
  m_vfd.write(3, buf);
}
