#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <optional>
#include <sys/time.h>
#include <variant>
#include "utils/string_value.h"

namespace ble {

struct DateTimeEvent {
  timeval value;
  uint8_t adjustReason;
};

struct NotificationEvent {
  StringValue text;
  bool persist;
};

struct PairingPasskeyEvent {
  uint32_t value;
};

struct AuthenticationEvent {
  bool success;
  uint8_t reason;
};

struct PeerDisconnectedEvent {
  bool duringPairing;
};

using Event =
  std::variant< DateTimeEvent, NotificationEvent, PairingPasskeyEvent, AuthenticationEvent, PeerDisconnectedEvent>;

/**
 * Bounded multiple-producer, single-consumer queue for BLE callback events.
 *
 * BLE callbacks may push from a different task than the Arduino main loop.
 * Events are moved into the queue so owned strings retain normal C++ lifetime
 * semantics across the task boundary.
 */
class EventQueue {
private:
  static constexpr std::size_t CAPACITY = 8;

  std::mutex m_mutex;
  std::array<std::optional<Event>, CAPACITY> m_events;
  std::size_t m_readOffset = 0;
  std::size_t m_writeOffset = 0;
  std::size_t m_size = 0;

public:
  bool tryPush(Event event);
  std::optional<Event> tryPop();

  EventQueue() = default;
  EventQueue(const EventQueue&) = delete;
  EventQueue& operator=(const EventQueue&) = delete;
  EventQueue(EventQueue&&) = delete;
  EventQueue& operator=(EventQueue&&) = delete;
};

}  // namespace ble
