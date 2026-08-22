#include "state.h"
#include "config.h"
#include "timer.h"
#include "esp32-hal.h"
#include <utility>


void State::configureTime(tm newTime) {
  clockState &= ~CLOCK_ERR;
  clockState |= CLOCK_SET;
  time = newTime;
  repaintWatchScreen = true;
}

bool State::updateTime(tm newTime) {
  const bool shouldRepaint = repaintWatchScreen || (clockState & CLOCK_ERR) != 0;
  const bool isChanged = newTime.tm_hour != time.tm_hour || newTime.tm_min != time.tm_min;
  time = newTime;
  clockState &= ~CLOCK_ERR;
  return shouldRepaint || isChanged;
}

void State::dispatchNotification(StringValue text, bool persist) {
  if (pairing.stage != PairingStage::None) {
    // Nack any notifications during pairing mode.
    return;
  }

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

void State::setPairingStage(PairingStage stage, uint32_t code) {
  const uint32_t startedMillis = pairing.stage == PairingStage::None ? millis() : pairing.startedMillis;
  notif = {};                 // clear any notifications during pairing mode.
  repaintWatchScreen = true;  // flag to notify ScreenManager to refresh.
  pairing = { .stage = stage, .code = code, .startedMillis = startedMillis };
}

void State::resetPairingStage() {
  pairing = {};
  repaintWatchScreen = true;
}
