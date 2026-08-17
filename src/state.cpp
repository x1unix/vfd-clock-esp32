#include "state.h"
#include "config.h"
#include "timer.h"
#include "esp32-hal.h"
#include <utility>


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

void State::dispatchNotification(StringValue text, bool persist) {
  const bool isScroll = text.view().size() > DISPLAY_DIGITS;
  notif = {
    .text = std::move(text),
    .anim = isScroll ? TextAnimationType::Scroll : TextAnimationType::Static,
    .persist = persist,

    // TODO: compute speed for scroll based on length
    .speed = isScroll ? 500 : 5 * SECOND,
    .prevMillis = millis(),
  };
}

void State::cleanNotification() {
  notif = {};

  // Force redraw elements that usually updated only on change (clock).
  repaintWatchScreen = true;
}
