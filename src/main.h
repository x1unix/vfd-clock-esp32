#pragma once
#include <cstdint>
#include <sys/_intsup.h>
#include "timer.h"
#include "state.h"

void setup();
void loop();

void ledInit();
void ledUpdate(Timer*);

void dhtUpdate(Timer*);
void clockUpdate(Timer*);
void clockReportError(uint8_t code);
void slideshowUpdate(Timer*);

void demoTextEnter(Timer* t);

// renderer implementation for messages that fit into display.
NotificationState staticNotificationRenderer(Timer* t, vfd::Display& d, NotificationState state);

// renderer implementation for messages that don't fit.
NotificationState scrollNotificationRenderer(Timer* t, vfd::Display& d, NotificationState state);

// notification frame handler
void onNotificationAnimationFrame(Timer* t);
