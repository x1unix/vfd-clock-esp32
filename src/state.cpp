#include "state.h"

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
