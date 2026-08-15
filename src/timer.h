#pragma once
#include <cstddef>
#include <cstdint>

constexpr uint32_t SECOND = 1000;

class Timer {
private:
  using Callback = void(Timer *);

  uint32_t m_interval;
  uint32_t m_prevMillis;
  Callback *m_callback;
  bool m_running;

  static void setup(Timer *const *timers, std::size_t count);

public:
  Timer(uint32_t interval, Callback &handler, bool fireImmediately);

  /**
   * Resets timer state.
   */
  void reset();

  /**
   * Stops timer so `tick()` always returns false.
   *
   * Call `reset` to resume timer.
   */
  void stop();

  /**
   * Updates interval.
   */
  void setInterval(uint32_t interval);

  /**
   * Initialize and enable multiple timers.
   *
   * Should be called in `setup()`.
   */
  template<std::size_t N>
  static void setup(Timer *(&timers)[N]) {
    setup(timers, N);
  }

  /**
   * Start a single timer
   */
  static void setup(Timer *t);

  /**
   * Checks time elapsed and returns whether timer has ticked.
   */
  bool tick();
};
