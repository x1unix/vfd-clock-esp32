#include "state.h"
#include "config.h"
#include "esp32-hal.h"
#include <cstddef>


StringRef StringRef::fromStatic(char* data) {
  size_t i = 0;
  while (data[i] != 0) ++i;
  return StringRef{
    .ptr = data,
    .len = i,
  };
}

void State::configureTime(tm newTime) {
  clockState &= ~CLOCK_ERR;
  clockState |= CLOCK_SET;
  time = newTime;
}

bool State::updateTime(tm newTime) {
  const bool shouldRepaint = repaintWatchScreen || (clockState & CLOCK_ERR) != 0;
  const bool isChanged = newTime.tm_hour != time.tm_hour || newTime.tm_min != time.tm_min;
  time = newTime;
  clockState &= ~CLOCK_ERR;
  return shouldRepaint || isChanged;
}

void State::dispatchNotification(StringRef ref, bool persist) {
  if (notif.text.isOnHeap && notif.text.ptr != nullptr) {
    // TODO: should use "delete" instead?
    free(notif.text.ptr);
  }

  const bool isScroll = ref.len > DISPLAY_DIGITS;
  notif = {
    .text = ref,
    .anim = isScroll ? TextAnimationType::Scroll : TextAnimationType::Static,
    .persist = persist,

    // TODO: compute speed for scroll based on length
    .speed = isScroll ? 500 : 5 * SECOND,
    .prevMillis = millis(),
  };
}

void State::cleanNotification() {
  if (notif.text.isOnHeap && notif.text.ptr != nullptr) {
    // TODO: should use "delete" instead?
    free(notif.text.ptr);
  }

  notif = {};

  // Force redraw elements that usually updated only on change (clock).
  repaintWatchScreen = true;
}
