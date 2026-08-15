#pragma once
#include "timer.h"

void setup();
void loop();

void ledInit();
void ledUpdate(Timer*);

void dhtUpdate(Timer*);
void clockUpdate(Timer*);
void slideshowUpdate(Timer*);

enum class SlideState : uint8_t {
  Date = 0,
  Temperature = 1,
};

struct State {
  SlideState slide;
  bool isLedOn;
  bool isInitialized;

  uint32_t hours;
  uint32_t minutes;
  uint32_t seconds;
  bool showSemicolon;

  float humidity;
  float temperature;
};
