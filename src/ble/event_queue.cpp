#include <mutex>
#include <optional>
#include <utility>
#include "event_queue.h"

namespace ble {

bool EventQueue::tryPush(Event event) {
  const std::lock_guard<std::mutex> lock(m_mutex);
  if (m_size == CAPACITY) {
    return false;
  }

  m_events[m_writeOffset].emplace(std::move(event));
  m_writeOffset = (m_writeOffset + 1) % CAPACITY;
  ++m_size;
  return true;
}

std::optional<Event> EventQueue::tryPop() {
  const std::lock_guard<std::mutex> lock(m_mutex);
  if (m_size == 0) {
    return std::nullopt;
  }

  std::optional<Event> event(std::move(m_events[m_readOffset]));
  m_events[m_readOffset].reset();
  m_readOffset = (m_readOffset + 1) % CAPACITY;
  --m_size;
  return event;
}

}  // namespace ble
