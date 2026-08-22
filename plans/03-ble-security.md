# BLE security plan

## Outcome and security policy

Protect both BLE services with authenticated encryption and bonding. Initial
pairing will use an LE Secure Connections six-digit passkey displayed on the
VFD and entered on the client. The ESP32 Bluedroid stack will persist bond keys
in NVS, so a bonded client can reconnect after an ordinary reboot without
entering another passkey.

Separate the ability to connect from the ability to use the clock. Advertising
is not an authorization boundary: even when advertising must remain available
for a trusted phone to reconnect, an unbonded peer must not be able to read the
clock, set its time, subscribe to notifications, or push display messages.

Use these defaults:

- Require bonding, MITM protection, and LE Secure Connections.
- Generate a fresh six-digit decimal passkey when a new pairing window opens
  and preserve leading zeroes when rendering it on the VFD.
- Protect all application characteristics and their writable descriptors with
  authenticated encryption.
- Allow up to 15 trusted bonds, matching the packaged Bluedroid configuration.
- Rely on Bluedroid's built-in inactive-bond eviction when a new bond is added
  to a full store. Application code must not duplicate that policy.
- Permit enrollment only during an explicit, time-limited pairing window.

## Prerequisites and execution order

The security logic depends on two pieces that must be prepared first:

1. **Physical input:** attach a pairing button, select and document its GPIO,
   and integrate debounced reads. Do not assign an unused-looking pin without
   checking the board and wiring. The main loop, not a BLE callback, owns
   button polling. A separate bond-clear button is deferred as a follow-up.
2. **Pairing UI state:** extend `state.h` and the screen code with an explicit
   pairing presentation state before implementing the BLE control flow. It must
   be able to show pairing mode, show a six-digit code with leading zeroes, show
   success/failure briefly if desired, and return deterministically to the
   normal clock screen.

Once both dependencies are working independently, implement the BLE security
and pairing state machine. This order keeps button debouncing and display-state
design out of the BLE callback code and makes the end-to-end flow testable one
boundary at a time.

## Pairing and bonding behavior

Configure `BLESecurity` after `BLEDevice::init()` and before clients can access
the GATT database:

1. Set the server I/O capability to `ESP_IO_CAP_OUT`. The clock can display a
   passkey but has no keyboard, so the client enters the number shown by the
   clock.
2. Enable bonding, MITM authentication, and Secure Connections with
   `setAuthenticationMode(true, true, true)`.
3. Use a generated rather than universal static passkey. When the main loop
   opens a pairing window, call `BLESecurity::setPassKey(false)` once to
   generate and install the code before any client pairing attempt. A BLE
   passkey is exactly six decimal digits in the range `000000..999999`; format
   it with zero-padding on the VFD.
4. Register an object-lifetime-owned `BLESecurityCallbacks` implementation.
   When a client actually starts pairing, Bluedroid supplies the installed code
   to `onPassKeyNotify(uint32_t)`. Forward that value and later authentication
   results to the Arduino main loop; do not access the display or `State`
   directly from a BLE callback.
5. On authentication failure, clear any pending passkey UI state and terminate
   the failed connection where the connection identity is available.

Do not display the return value from `setPassKey(false)` immediately. At that
point the clock only knows that pairing mode is open; no client may ever attempt
to pair. Display the code received by `onPassKeyNotify()` only after the BLE
pairing procedure requests it. A reconnecting bonded client authenticates from
stored keys and does not need a code or generate a passkey-display event.

Generate explicitly once per pairing window instead of depending on
`regenPassKeyOnConnect(true)`. In this framework's Bluedroid `DisplayOnly`
path, `setPassKey(false)` generates the value immediately, while the later GAP
passkey-notification event identifies when it must be shown. Explicit timing
makes the code lifetime and UI behavior deterministic.

Bond keys are exchanged after successful authentication and stored by
Bluedroid in the ESP32 NVS partition. No application EEPROM or `Preferences`
serialization is needed. Preserve the NVS partition during normal firmware
updates. A full flash erase, NVS erase, partition-table replacement, or explicit
bond removal invalidates the ESP32 side of the relationship. If only one peer
loses its keys, the stale bond must be forgotten on the other peer before
pairing again.

## GATT access control

Apply Bluedroid attribute permissions in the handlers before starting their
services:

- Current Time characteristic: require
  `ESP_GATT_PERM_READ_ENC_MITM | ESP_GATT_PERM_WRITE_ENC_MITM`.
- Current Time CCCD (`BLE2902`): require authenticated encrypted read/write so
  an unauthenticated client cannot subscribe to notifications.
- Push-message characteristic: make it write-only if there is no actual client
  read/notify use case, and require `ESP_GATT_PERM_WRITE_ENC_MITM`. If its
  current read/notify behavior is intentional, require the corresponding
  authenticated permissions and protect its CCCD as well.

Keep characteristic properties and access permissions conceptually separate.
Properties advertise supported GATT operations; `setAccessPermissions()` is
what enforces encrypted/MITM access in the Bluedroid implementation used by
this ESP32 build.

Do not rely solely on an authentication callback check inside `onWrite()`.
Attribute-level enforcement makes the stack reject access before application
state is mutated. Callback checks may be added as defense in depth, but they
must not replace GATT permissions.

## Pairing-mode lifecycle

Implement an explicit enrollment state owned by the main Arduino task. The
intended user-visible flow is:

1. During normal operation, the VFD shows the clock and the device does not
   accept enrollment from an arbitrary new peer.
2. The user presses/holds the physical pairing button. The debounced button
   event is handled by the main loop.
3. The main loop changes the UI to a message such as `BT Pair Mode` and calls a
   new method on `WatchService`, for example `beginPairingMode()`. The exact UI
   wording is a screen-design decision rather than part of the BLE protocol.
4. `WatchService::beginPairingMode()` verifies that enrollment is allowed,
   generates and installs one new random passkey, resets temporary security
   state, starts general connectable advertising, and arms a bounded pairing
   window. A 120-second timeout is a reasonable default.
5. The user selects the clock from a phone and initiates pairing. When
   Bluedroid invokes `onPassKeyNotify()`, the BLE callback pushes a typed
   passkey event containing the numeric value into `WatchService.m_events`.
6. `bleEventUpdate()` consumes the event on the main loop and changes the VFD
   from the pairing-mode message to a zero-padded prompt such as
   `CODE: 123456`.
7. The user enters the displayed code on the phone. Bluedroid completes Secure
   Connections authentication and stores the bond in NVS.
8. The authentication callback pushes a typed success or failure event into
   the same queue. The main loop consumes it, clears the code, optionally shows
   a brief result message, calls `WatchService::endPairingMode()`, and returns
   the VFD to normal clock operation.
9. `WatchService::endPairingMode()` closes enrollment and stops general pairing
   advertising. On success it may transition to bonded-peer reconnection
   advertising. On failure, cancellation, disconnect, or timeout, it clears
   temporary state and closes the window; reopening it requires another local
   button action.

This creates an intentional bidirectional boundary:

- **Main loop to BLE:** the debounced button handler calls
  `WatchService::beginPairingMode()` to open the enrollment window and make the
  device generally discoverable/connectable.
- **BLE to main loop:** security callbacks push passkey and authentication
  result events through the existing `WatchService.m_events` queue. The main
  loop is solely responsible for rendering them.

The pairing timeout is owned by the main task. `PairingState.startedMillis`
records when the window opens, the loop compares it with
`BLE_PAIRING_TIMEOUT_INTERVAL` from `config.h`, and expiration calls
`WatchService::endPairingMode()`. UI/state code does not manipulate
`BLEAdvertising` directly.

Existing bonds do not block enrollment of another device while the explicit
pairing window is open. At capacity, Bluedroid removes its inactive/oldest
device section while storing the new bond; connected devices are moved toward
the active end of that internal ordering. A separate physical bond-clear button
will be added in a follow-up and will invoke the existing all-bond removal API.
Close pairing mode immediately after each successful new bond.

General connectable advertising must stop when the pairing window closes.
Automatic reconnection for existing bonded peers requires a separate
bonded-only policy, using the ESP-IDF GAP allowlist or directed advertising.
That lets trusted devices reconnect after a reboot without reopening
enrollment. If bonded-only advertising is deferred from the first
implementation, reconnecting must temporarily require another local button
action and that usability limit must be documented. Do not restore the current
unrestricted `advertiseOnDisconnect(true)` behavior merely to make bonded-peer
reconnection convenient. Regardless of advertising policy, authenticated GATT
permissions remain mandatory.

## Bond management

Use the Bluedroid GAP bond APIs rather than maintaining a second application
copy of peer keys:

- `esp_ble_get_bond_device_num()` to inspect bond count and capacity.
- `esp_ble_get_bond_device_list()` to inspect stored peers for diagnostics and
  controlled removal.
- `esp_ble_remove_bond_device()` to implement explicit bond clearing.

The packaged ESP32 configuration enables NVS-backed BLE bonds and sets
`CONFIG_BT_SMP_MAX_BONDS=15`. Its storage layer already removes the last
inactive device section when adding a new device at capacity and updates the
section ordering when a bonded device becomes active. Do not add a second
application-level bond-limit or ordering mechanism.

Do not call `nvs_flash_erase()` as part of bond reset because it can destroy
unrelated application data and the device's BLE identity. Remove only the
BLE bond records, one by one. Clients must also forget the clock if they retain
stale keys after a reset.

## Cross-core integration

Security callbacks execute through the BLE callback path, while the display and
application state are owned by the Arduino main loop. Extend the existing
bounded BLE event queue with small value events such as:

- Pairing passkey available (`uint32_t`, rendered as exactly six digits).
- Authentication succeeded or failed, including only the small status/reason
  fields needed by the UI and logs.
- Pairing UI clear/timeout where needed.

Avoid heap allocation in security callbacks and never call VFD methods from
them. The main loop consumes these events and updates `State`/`ScreenManager`.
Do not reuse the normal remote notification event as the security prompt: the
pairing UI has different precedence, lifetime, and trust semantics.

Keep pairing-window timers and physical-input debouncing on the main task. Any
state read by both contexts must be atomic, protected by the existing queue, or
otherwise synchronized explicitly.

## Implementation steps

1. **Complete:** the active-low pairing button is assigned to GPIO 35 in
   `config.h`, its external pull-up wiring is recorded in `docs/controls.md`, it
   is debounced by `ButtonReader`, and it is polled from the main loop through
   `InputsManager`.
2. **Complete:** `PairingState` provides `WaitForDevice` and
   `PassKeyWait`, pairing mode takes display precedence, and resetting the state
   restores the normal screen. It also owns the pairing-window start time.
   `PairingState.code` is rendered as six zero-padded digits after a fixed
   `Pair PIN: ` label.
3. **Complete:** add a security callback/coordination class under `src/ble` with
   lifetime owned by `WatchService`.
4. **Complete:** configure Bluedroid security in `WatchService::setup()` before
   advertising.
5. **Complete:** add `WatchService::beginPairingMode()` and `endPairingMode()`.
   Generate one passkey at window-open time when enrollment capacity remains,
   start/stop general advertising there, and keep BLE implementation details
   out of `main.cpp`.
6. **Complete:** add encrypted-MITM permissions to both characteristics and all
   applicable CCCDs; reduce the push characteristic properties to the
   operations actually used by the protocol.
7. **Complete:** add typed passkey and authentication-result events to
   `EventQueue`; consume them in `bleEventUpdate()` and drive only the prepared
   UI state.
8. **Complete:** connect the debounced pair-button event to
   `WatchService::beginPairingMode()` and implement the pairing timeout and
   normal-screen restoration. The main loop evaluates the timeout from
   `PairingState.startedMillis` using the interval configured in `config.h`.
9. **Complete:** add bond inspection and targeted bond-removal helpers around
   the ESP-IDF GAP APIs. Leave capacity eviction to Bluedroid. Keep
   `WatchService::clearAllBonds()` unwired until a separate physical bond-clear
   button is added as a follow-up.
10. **Complete:** replace unrestricted `advertiseOnDisconnect(true)` with the
    explicit pairing-window policy. The initial version uses documented
    button-gated reconnect; allowlisted or directed bonded-peer reconnection is
    deferred.
11. **Complete:** apply the repository `.clang-format` and build the
    `espwroom32` PlatformIO environment.

## Verification

1. Fresh-device enrollment:
   - Erase bonds intentionally, boot the clock, and confirm it does not enter
     general pairing mode until the physical button action.
   - Press the button and confirm the pairing-mode message appears before any
     code is displayed, advertising begins, and the window expires after the
     configured interval.
   - Pair a phone and verify that the clock shows a six-digit passkey matching
     the client prompt, including a test with a leading zero if practical.
   - Confirm the code appears only after the phone initiates pairing.
   - Confirm the authentication result is reflected on the VFD, the passkey is
     cleared, general pairing advertising stops, and the normal clock returns.

2. Access control with a generic GATT client:
   - Confirm an unpaired client cannot read or write Current Time, write a push
     message, or modify either CCCD.
   - Confirm failed access does not invoke application-visible time or
     notification changes.
   - Confirm a successfully bonded client can perform every intended operation.

3. Persistence and ownership:
   - Power-cycle the ESP32 and verify the bonded phone reconnects without a new
     passkey and can access protected characteristics. If bonded-only
     advertising is still deferred, press the local button to open the
     documented reconnect window and verify that no new pairing occurs.
   - Upload ordinary firmware without erasing NVS and verify the bond remains.
   - Confirm a second phone cannot become trusted outside pairing mode, then
     open pairing mode and confirm it can be added without evicting the first.
   - Fill the 15-device store, open pairing mode, add a replacement device, and
     confirm Bluedroid evicts the inactive/oldest internal entry.
   - Follow-up: after adding the separate bond-clear button, clear the stored
     bonds, verify previously trusted phones lose access, and pair devices
     again.

4. Failure and concurrency:
   - Reject an incorrect/cancelled PIN and confirm no bond is created.
   - Disconnect during pairing and verify the prompt and temporary state are
     cleared.
   - Exercise pairing while screen timers and DHT updates run; check for crashes,
     watchdog resets, queue corruption, or cross-core display writes.
   - Exercise replacement at full capacity and confirm the application does not
     crash or retain stale application-level bond metadata.

## Acceptance criteria

- No unauthenticated peer can read or mutate application GATT data or subscribe
  to application notifications.
- Pairing uses Secure Connections with MITM protection and a VFD-displayed
  six-digit passkey, not Just Works or a shared factory PIN.
- A successful bond reconnects across ordinary reboot without application-level
  EEPROM/NVS code.
- Adding a new trusted device requires an explicit local, time-limited action.
- The initial pairing-mode message appears on the local button action; the code
  appears only after a client starts pairing; all completion paths restore the
  normal clock UI.
- `main.cpp` controls pairing through `WatchService` methods, and BLE callbacks
  communicate UI-relevant results only through `WatchService.m_events`.
- The stack retains no more than its configured 15-device bond limit.
- Capacity replacement follows Bluedroid's built-in inactive-device ordering
  and can occur only while the explicit local pairing window permits a new bond.
- Bond reset removes only BLE bond records and does not erase unrelated NVS.
- BLE callbacks never access the display or unsynchronized main-loop state.

## Scope boundaries and follow-ups

- Controller allowlisting, directed advertising, and BLE address privacy are
  useful follow-up hardening, but they do not replace encrypted characteristic
  permissions.
- Application-layer message signing or encryption is unnecessary for the
  current local GATT protocol once authenticated BLE encryption is enforced.
- BLE security does not prevent radio-level connection or advertising denial of
  service; timeout, connection limits, and allowlisting can reduce that risk.

## Local references

- `src/ble/service.cpp`
- `src/ble/service.h`
- `src/ble/datetime_handler.cpp`
- `src/ble/watch_handler.cpp`
- `src/ble/event_queue.h`
- Packaged Arduino BLE example:
  `libraries/BLE/examples/Server_secure_static_passkey/Server_secure_static_passkey.ino`
- Packaged ESP32 sdkconfig: `CONFIG_BT_BLE_SMP_BOND_NVS_FLASH=1` and
  `CONFIG_BT_SMP_MAX_BONDS=15`
