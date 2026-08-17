#pragma once
#include <sys/_intsup.h>
#include "timer.h"

void setup();
void loop();

void ledInit();
void ledUpdate(Timer*);

void dhtUpdate(Timer*);
void bleEventUpdate();

void demoTextEnter(Timer* t);
