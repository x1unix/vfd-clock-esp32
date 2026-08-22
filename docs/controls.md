# Physical controls

## BLE pairing button

The active-low pairing button uses ESP32 GPIO 35 (`PIN_BTN_PAIR`). GPIO 35 is
input-only and has no software-controlled internal pull-up on this board, so the
button circuit uses an external pull-up resistor to 3.3 V and a momentary switch
to GND.

`InputsManager` polls the button from the Arduino main loop and publishes a
state transition only after the input remains stable for the configured 100 ms
debounce interval.

A separate physical button for clearing all BLE bonds is a follow-up. The
current pairing button does not clear stored bonds.
