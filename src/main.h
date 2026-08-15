#pragma once
#include <cstdint>
#include "timer.h"

void setup();
void loop();

void ledInit();
void ledUpdate(Timer*);

void dhtUpdate(Timer*);
void clockUpdate(Timer*);
void clockReportError(uint8_t code);
void slideshowUpdate(Timer*);
