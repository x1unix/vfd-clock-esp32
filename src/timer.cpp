#include "timer.h"
#include "esp32-hal.h"
#include <Arduino.h>
#include <cstdint>

Timer::Timer(uint32_t interval) : Timer(interval, nullptr, true) {}

Timer::Timer(uint32_t interval, Callback* handler, bool fireImmediately)
  : m_interval(interval), m_prevMillis(0), m_callback(handler), m_running(fireImmediately) {}

void Timer::setup(Timer* const* timers, std::size_t count) {
  for (std::size_t i = 0; i < count; ++i) {
    const uint32_t now = millis();
    Timer* t = timers[i];
    if (t == nullptr) {
      continue;
    }

    // fire immediately if enabled
    if (t->m_running) {
      if (t->m_callback != nullptr) {
        t->m_callback(t);
      }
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

void Timer::setup(Timer* t) {
  setup(&t, 1);
}

bool Timer::tick() {
  if (!m_running) {
    return false;
  }

  const uint32_t now = millis();
  uint32_t dt = now - m_prevMillis;
  if (dt < m_interval) {
    return false;
  }

  m_prevMillis = now;
  if (m_callback != nullptr) {
    m_callback(this);
  }
  return true;
}

bool Timer::intervalCompare(uint32_t interval, uint32_t now, uint32_t prevMillis) {
  uint32_t dt = now - prevMillis;
  return dt >= interval;
}
