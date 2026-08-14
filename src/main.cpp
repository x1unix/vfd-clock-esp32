#include <Arduino.h>

#ifndef PIN4
#define PIN4 4
#endif

void setup() {
  // Setup code
  pinMode(PIN4, OUTPUT);
}

void loop() {
  // Loop code
  digitalWrite(PIN4, HIGH);
  delay(300);
  digitalWrite(PIN4, LOW);
  delay(300);
}
