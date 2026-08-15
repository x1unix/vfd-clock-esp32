#include "timer.h"
#include "esp32-hal.h"
#include <Arduino.h>
#include <cstdint>

Timer::Timer(uint32_t interval, Callback handler, bool fireImmediately) : m_interval(interval), m_prevMillis(0), m_running(fireImmediately), m_callback(handler) {};

void Timer::setup(Timer* const* timers, std::size_t count) {
  const uint32_t now = millis();
  for (std::size_t i = 0; i < count; ++i) {
    Timer* t = timers[i];
    if (t == nullptr) {
      continue;
    }

    // fire immediatelly if enabled
    if (t->m_running && t->m_callback != nullptr) {
      t->m_callback(t);
      t->m_prevMillis = now;
      continue;
    }

    t->m_prevMillis = now;
    t->m_running = true;
  }
}

void Timer::reset() {
  m_prevMillis = millis();
  m_running = true;
}

void Timer::stop() {
  m_running = false;
}

void Timer::setInterval(uint32_t interval) {
  m_interval = interval;
}

bool Timer::tick(uint32_t now) {
  if (!m_running) {
    return false;
  }

  uint32_t dt = now - m_prevMillis;
  if (dt < m_interval) {
    return false;
  }

  m_prevMillis = now;
  m_callback(this);
  return true;
}
