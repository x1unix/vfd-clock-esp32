# BLE date/time implementation plan

## Outcome and decisions

Implement `BLEDateTimeHandler` as a Current Time Service (CTS) server around the standard Current Time characteristic (`0x2A2B`). A client write will validate and set the ESP32 system clock; reads and notifications will serialize the current system clock back into the standard 10-byte value.

For this prototype, treat the value written by the client as the watch's local wall time and configure the process timezone once as `UTC0`. This deliberately avoids DST and timezone conversion: the POSIX clock is used as a monotonically advancing representation of the wall time supplied by the client. A periodic client correction remains the source of truth.

The Current Time characteristic is sufficient for the future date slide. It contains year, month, day of month, and day of week through its nested `Exact Time 256` / `Day Date Time` fields. Month names can be derived from the numeric month. UUID `0x2A0F` is **Local Time Information**, a characteristic within CTS rather than a separate service; it contains only the UTC offset and current DST offset, so it cannot replace Current Time for calendar display. Leave it uninstantiated for now and rename its constant to make that distinction clear. Even if it is added later, it supplies an offset, not timezone identity or future DST transition rules.

## Wire format

Represent Current Time explicitly as 10 octets rather than casting a packed C++ struct:

| Offset | Size | Field | Validation / encoding |
| --- | ---: | --- | --- |
| 0 | 2 | Year | Bluetooth little-endian; require `1582..9999` for a clock-setting write |
| 2 | 1 | Month | `1..12` |
| 3 | 1 | Day | Validate against the actual month and leap year |
| 4 | 1 | Hours | `0..23` |
| 5 | 1 | Minutes | `0..59` |
| 6 | 1 | Seconds | `0..59` |
| 7 | 1 | Day of Week | `0` (unknown) or `1..7` (Monday through Sunday) |
| 8 | 1 | Fractions256 | Convert between `0..255` and `timeval.tv_usec` |
| 9 | 1 | Adjust Reason | Accept only the defined low four bits; retain them for subsequent reads/notifications |

Require an exact payload length of 10. The GSS allows unknown zero values for some descriptive date fields, but a write with an unknown year/month/day cannot set a concrete system time and will therefore be ignored. Validate the complete calendar date by converting a zero-initialized `tm` and checking that normalization did not change its components. Do not trust the incoming day-of-week to compute the timestamp; accept `0..7`, then derive the canonical weekday from the resulting clock when serving it back.

Keep encoding and decoding in small private helpers so read, write, and notify cannot drift apart. Encoding should use `gettimeofday()` plus `localtime_r()`, map `tm_wday` (`0` is Sunday) to the Bluetooth numbering (`1` is Monday, `7` is Sunday), and calculate Fractions256 without floating point. Decoding should use `mktime()` after the one-time `UTC0` setup and convert Fractions256 to microseconds.

## Implementation steps

1. Update `src/ble.h`:
   - Add the fixed payload-size and adjust-reason constants needed by the codec.
   - Add a lifetime-owned `BLE2902` Client Characteristic Configuration descriptor for notifications.
   - Add an `std::atomic_bool` clock-updated flag and a non-blocking `consumeClockUpdate()` method. Forward that method through `BLEWatchService` so the Arduino loop never needs access to the handler itself.
   - Keep all mutable characteristic/adjust-reason state owned by the BLE callback context; only the update flag crosses cores.

2. Complete `BLEDateTimeHandler::setup()` in `src/ble.cpp`:
   - Attach the CCCD before starting the service, add the characteristic, initialize it with a valid current value, start the service, and advertise CTS UUID `0x1805`.
   - Preserve the existing object-owned characteristic lifetime and return failures through the current `bool setup(...)` contract.

3. Implement the callbacks in `src/ble.cpp`:
   - `onRead`: refresh the characteristic with a newly encoded Current Time value immediately before the BLE library forms its read response.
   - `onWrite`: confirm the callback is for `m_charDateTime`, copy the characteristic bytes, validate/decode them, and call `settimeofday()` only for a valid value. On success, store the Adjust Reason, publish the atomic clock-update flag, replace the characteristic value with the canonical encoded clock, and notify subscribed clients.
   - On a malformed or failed write, leave the system clock untouched and restore the characteristic to the actual current clock value. The Arduino BLE wrapper acknowledges writes with `ESP_GATT_OK` after the void callback, so this API cannot return a precise ATT validation error; document/log the rejection instead of pretending the client received one.
   - `onNotify`: refresh the value using the same encoder immediately before `BLECharacteristic::notify()` transmits it. Keep the callback short and non-blocking.
   - Check all system-call conversion results and avoid heap allocation and display/state access in these callbacks.

4. Integrate the clock handoff in `src/main.cpp`:
   - Call `setenv("TZ", "UTC0", 1)` and `tzset()` once during startup, before BLE can accept a write and before timers call `localtime_r()`.
   - In `loop()`, consume the atomic BLE update flag. When set, mark `CLOCK_SET` and force the normal clock screen to repaint; let the existing timer/render path read the new system time and own all VFD writes.
   - Do not call `g_vfd`, mutate `g_state`, or invoke display timers from a BLE callback. The next normal clock tick may reflect the correction up to one second later, which is acceptable for this clock and avoids cross-core display races.

5. Apply the repository `.clang-format` to the changed C++ files and build the `espwroom32` PlatformIO environment.

## Core and thread-safety rationale

This project currently resolves to Arduino-ESP32 3.3.11 / ESP-IDF 5.5.5 with Bluedroid enabled. Its packaged `sdkconfig` sets `CONFIG_BT_BLUEDROID_PINNED_TO_CORE=0`; Espressif describes the BTC task as the Bluetooth event/callback-to-application task. The Arduino `loopTask` is created on `CONFIG_ARDUINO_RUNNING_CORE=1`. Therefore, for this exact build, `BLECharacteristicCallbacks::onWrite()` runs from the Bluedroid callback path on core 0 while `loop()` and the display timers run on core 1. This is configuration-dependent rather than an ESP32 hardware guarantee and should be rechecked after framework or sdkconfig changes.

The plan intentionally shares no ordinary C++ display or `State` data between those contexts. `settimeofday()`/`gettimeofday()` are the system-clock boundary, and the only application handoff is an atomic boolean. Timezone configuration is performed once before concurrency starts. The main task remains the sole owner of `g_state`, timers, DHT state, and `g_vfd`, eliminating C++ data races and avoiding concurrent SPI/display operations.

## Verification

1. Codec-focused checks (unit-test the helpers if they are extracted to a testable translation unit, otherwise exercise them through a BLE client):
   - Round-trip a normal date/time and verify byte order, weekday mapping, and Adjust Reason.
   - Accept leap day `2028-02-29`; reject `2027-02-29`, April 31, month 0/13, hour 24, second 60, invalid weekday, reserved Adjust Reason bits, and payloads other than 10 bytes.
   - Verify Fractions256 endpoints convert to `0` and just under one second without overflowing `tv_usec`.

2. On-device BLE checks with a generic GATT client:
   - Discover service `0x1805`, characteristic `0x2A2B`, and CCCD `0x2902`; verify read/write/notify properties.
   - Write a known local date/time, wait for the next clock tick, and confirm the VFD and a characteristic read advance from that value.
   - Subscribe, perform a valid correction, and confirm a 10-byte notification is received.
   - Send invalid/truncated values and confirm the displayed/system time is not changed.

3. Concurrency checks:
   - Repeatedly correct time while the clock/date slide and notification animation are active; confirm there are no torn display writes, crashes, watchdog resets, or corrupt characteristic values.
   - Optionally log `xPortGetCoreID()` temporarily in `onWrite()` and `loop()` to verify core 0/core 1 on the target build, then remove the diagnostic.

## Scope boundaries and follow-ups

- Do not implement or alter `BLEWatchHandler`.
- Do not add Local Time Information or DST behavior in this change.
- Do not persist time or timezone across reset.
- BLE writes are currently unauthenticated, so any nearby client able to connect can change the clock. Pairing/encryption and write authorization should be a separate security task.
- If future requirements need actual UTC, travel between zones without a client correction, or autonomous DST transitions, replace the prototype `UTC0` wall-clock convention with UTC storage plus explicit timezone policy. Local Time Information alone is not a full timezone database.

## References

- Bluetooth SIG GSS: `docs/bluetooth-sig-public/gss/org.bluetooth.characteristic.current_time.yaml`
- Bluetooth SIG GSS: `docs/bluetooth-sig-public/gss/org.bluetooth.characteristic.exact_time_256.yaml`
- Bluetooth SIG GSS: `docs/bluetooth-sig-public/gss/org.bluetooth.characteristic.day_date_time.yaml`
- Bluetooth SIG GSS: `docs/bluetooth-sig-public/gss/org.bluetooth.characteristic.date_time.yaml`
- Bluetooth SIG GSS: `docs/bluetooth-sig-public/gss/org.bluetooth.characteristic.day_of_week.yaml`
- Bluetooth SIG GSS: `docs/bluetooth-sig-public/gss/org.bluetooth.characteristic.local_time_information.yaml`
- Espressif Bluetooth architecture overview: <https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-guides/bt-architecture/overview.html>
- Espressif Bluedroid task/core configuration: <https://github.com/espressif/esp-idf/blob/master/components/bt/host/bluedroid/Kconfig.in>
