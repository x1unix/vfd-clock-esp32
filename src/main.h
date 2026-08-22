#pragma once
#include "timer.h"

void setup();
void loop();

void ledInit();
void ledUpdate(Timer*);

void checkInputChanges();
void bleEventUpdate();
