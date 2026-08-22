# BLE temperature and humidity exposure plan

## Outcome and decisions

Expose the latest climate reading through the standard Bluetooth SIG
Environmental Sensing Service (ESS), UUID `0x181A`. The service will contain
two read-only characteristics:

| Characteristic | UUID | Wire value |
| --- | --- | --- |
| Temperature | `0x2A6E` | 2-byte little-endian `sint16`, degrees Celsius multiplied by 100 |
| Humidity | `0x2A6F` | 2-byte little-endian `uint16`, percent relative humidity multiplied by 100 |

Set only `BLECharacteristic::PROPERTY_READ`; do not expose write, notify, or
indicate properties, and do not add CCCDs. Match the existing security policy
by applying `ESP_GATT_PERM_READ_ENC_MITM` to both characteristics, so only an
authenticated, encrypted peer can read the measurements.

`g_state.climate` remains the application source of truth. BLE must not hold a
reference or pointer to `g_state`: sensor polling and state mutation occur on
the Arduino loop task, while GATT callbacks can run on the Bluedroid task on
the other core. Instead, the main loop publishes a small encoded snapshot to
the BLE handler whenever `InputFlag::TEMPERATURE` reports that the sensor timer
ran. This snapshot is a transport cache only; it does not become a second
application model.

## Value encoding and invalid readings

Encode values explicitly into two little-endian octets rather than casting a
C++ integer or packed structure:

- For a finite temperature in the GSS range `-273.15..327.67`, round
  `temperature * 100` to the nearest integer and encode it as `sint16`.
  Encode the reserved value `0x8000` when temperature is unavailable or out of
  range.
- For finite humidity in `0.00..100.00`, round `humidity * 100` to the nearest
  integer and encode it as `uint16`. Encode the reserved value `0xFFFF` when
  humidity is unavailable or out of range.
- If `g_state.climate.error != 0`, publish both characteristics as unknown even
  though `ClimateState` retains its previous successful floating-point values.
  This prevents a failed current measurement from being presented as fresh.
- If the sensor reports success but only one floating-point value is invalid,
  mark that characteristic unknown while preserving the valid counterpart.

Store the two encoded 16-bit values together in one `std::atomic<uint32_t>`.
The Arduino loop packs and publishes a complete pair with a release store;
`onRead()` takes one acquire load and selects the requested half. This prevents
data races and prevents a callback from observing a partially published pair.
Initialize the atomic snapshot with both Bluetooth “unknown” sentinels.

The handler must be the only code that calls `BLECharacteristic::setValue()`.
Publishing from the main loop updates only the atomic snapshot; the GATT value
is refreshed in `onRead()` immediately before the stack builds its response.
This keeps the Arduino BLE objects confined to BLE setup/callback paths.

## Implementation steps

1. Add `src/ble/environmental_handler.h` and
   `src/ble/environmental_handler.cpp`, following the ownership and setup style
   of `DateTimeHandler` and `WatchHandler`:
   - Define constants for ESS `0x181A`, Temperature `0x2A6E`, and Humidity
     `0x2A6F`.
   - Own the `BLEService*`, both `BLECharacteristic` objects, and the packed
     atomic snapshot for the lifetime of the application.
   - Construct both characteristics with the read-only property.
   - Provide `bool setup(BLEServer*, BLEAdvertising*)`, validate its arguments,
     create the service, register the handler as the callback for both
     characteristics, set authenticated read permissions, add the
     characteristics, start the service, and add ESS to advertising.
   - Provide a non-blocking `publish(const ClimateState&)` method that validates,
     scales, rounds, packs, and atomically stores the latest state snapshot.
   - Implement `onRead(BLECharacteristic*)` to load one snapshot, serialize the
     requested characteristic as little-endian bytes, and ignore/log an
     unexpected characteristic pointer. Do not implement write or notification
     behavior.

2. Integrate the handler into `src/ble/service.h` and `src/ble/service.cpp`:
   - Add a lifetime-owned `EnvironmentalHandler` member to `WatchService`.
   - Add `WatchService::publishClimate(const ClimateState&)` as the application
     boundary and forward it to the handler.
   - Set up the environmental handler alongside the date/time and watch
     handlers. Propagate setup failure through the existing `bool setup()`
     result, before advertising begins.
   - Preserve the existing pairing, allowlist, and advertising lifecycle. ESS
     should be included in the same advertisement/scan-response configuration
     as the existing services.

3. Publish `g_state` from `src/main.cpp`:
   - After `g_inputs.setup(g_state)` obtains the initial sensor reading, call
     `g_ble.publishClimate(g_state.climate)` before `g_ble.setup()`. The handler
     can accept this because publishing touches only its already-constructed
     atomic snapshot.
   - In `checkInputChanges()`, when the returned change set contains
     `InputFlag::TEMPERATURE`, publish `g_state.climate` after
     `g_inputs.update(g_state)` has completed the timer-driven measurement.
   - Do not access `g_state`, the sensor, timers, or the VFD from `onRead()`.
     Reads return the most recently completed timer sample and never trigger a
     sensor transaction.

4. If useful for consistency, add a `CHAR_RO` constant to `src/ble/ble.h` and
   use it when constructing both characteristics. Keep properties separate
   from `setAccessPermissions()`: the former advertises read-only protocol
   behavior, while the latter enforces the existing authenticated-encryption
   policy.

5. Format all changed C++ files with the repository `.clang-format`, then build
   the `espwroom32` PlatformIO environment.

## Concurrency and lifetime rationale

`InputsManager::update()` performs the climate measurement on its two-second
timer and writes `g_state.climate` on the Arduino loop task. A BLE read callback
must not read those floats or the error field concurrently: ordinary accesses
would be a C++ data race, and separately copied fields could represent
different samples.

The packed atomic handoff gives each callback a complete immutable wire
snapshot without locks, waiting, event queues, heap allocation, or a sensor
read. It also avoids calling Arduino BLE APIs from the main task. The handler,
characteristics, and service are owned by the static `WatchService`, so all
objects registered with Bluedroid outlive every callback.

## Verification

1. Build and static checks:
   - Run `pio run -e espwroom32`.
   - Confirm the new characteristics have only the read property, have
     `ESP_GATT_PERM_READ_ENC_MITM`, and have no write callback or CCCD.
   - Confirm no BLE callback captures or dereferences `g_state`.

2. On-device GATT checks with a generic client:
   - Discover ESS `0x181A` with Temperature `0x2A6E` and Humidity `0x2A6F`.
   - Confirm unbonded/unauthenticated reads are rejected and an authenticated
     bonded client can read both values.
   - Confirm write and subscription operations are unavailable.
   - Compare decoded values against `g_state.climate`/serial diagnostics,
     including positive and negative temperatures, and allow for the specified
     `0.01` resolution and rounding.
   - Let multiple two-second sensor polls complete and verify later reads return
     the latest completed sample without reconnecting.

3. Error and boundary checks:
   - Disconnect or fault the sensor and verify reads return Temperature
     `0x8000` and Humidity `0xFFFF`.
   - Restore the sensor and verify the next successful timer poll replaces both
     unknown values.
   - Exercise NaN and out-of-range inputs in the encoder and confirm they map to
     the correct unknown sentinel without integer overflow.

4. Concurrency checks:
   - Repeatedly read both characteristics while sensor polls, display updates,
     pairing, and reconnects occur.
   - Confirm there are no crashes, watchdog resets, torn values, sensor reads
     from BLE callbacks, or changes to display timing.

## Acceptance criteria

- A standards-aware client discovers ESS and the standard temperature and
  humidity characteristics under their assigned 16-bit UUIDs.
- Both characteristics are read-only and protected by authenticated encryption.
- Values use the Bluetooth GSS two-byte, little-endian, hundredths-unit formats.
- Reads reflect the most recently completed timer update in `g_state.climate`.
- A current sensor error or invalid value is represented by the standard
  unknown sentinel rather than stale or malformed data.
- BLE callbacks never access `g_state` or perform I2C, timer, display, or heap
  work.
- Existing Current Time, watch notification, pairing, bonding, and advertising
  behavior continues to work.

## Scope boundaries

- Do not add notifications, indications, CCCDs, writable thresholds, trigger
  settings, or Environmental Sensing descriptors in this change.
- Do not change the sensor polling interval or make GATT reads poll the sensor.
- Do not persist climate readings across restart.
- Do not change `ClimateState` into atomics; synchronization belongs at the BLE
  boundary, while `g_state` remains owned by the main loop.

## Local references

- `src/inputs.cpp` and `src/inputs.h` — timer-driven climate updates and the
  `InputFlag::TEMPERATURE` handoff point.
- `src/state.h` — authoritative `ClimateState` representation.
- `src/ble/datetime_handler.cpp` and `src/ble/watch_handler.cpp` — handler
  ownership, setup, callback, and permission conventions.
- `src/ble/service.cpp` and `src/ble/service.h` — aggregate service lifetime,
  advertising, and security integration.
- `docs/bluetooth-sig-public/assigned_numbers/uuids/service_uuids.yaml` — ESS
  UUID `0x181A`.
- `docs/bluetooth-sig-public/assigned_numbers/uuids/characteristic_uuids.yaml` —
  Temperature `0x2A6E` and Humidity `0x2A6F` UUIDs.
- `docs/bluetooth-sig-public/assigned_numbers/profiles_and_services/ess/ess_permitted_characteristics.yaml`
  — both characteristics are permitted in ESS.
- `docs/bluetooth-sig-public/gss/org.bluetooth.characteristic.temperature.yaml`
  and `org.bluetooth.characteristic.humidity.yaml` — value formats, ranges,
  resolutions, and unknown sentinels.
