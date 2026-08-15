#include "state.h"

bool State::updateHours(uint32_t newVal) {
  const bool changed = !repaintWatchScreen || (clockState & CLOCK_ERR) != 0 || newVal != hours;
  hours = newVal;
  return changed;
}

bool State::updateMinutes(uint32_t newVal) {
  const bool changed = !repaintWatchScreen || (clockState & CLOCK_ERR) != 0 || newVal != minutes;
  minutes = newVal;
  return changed;
}

bool State::isDisplayingNotification() {
  return notification.messageLen != 0;
}

void State::cleanNotification() {
  if (!notification.isStatic) {
    free(notification.messagePtr);
  }

  notification = {};

  // Force redraw elements that usually updated only on change (clock).
  repaintWatchScreen = true;
}
