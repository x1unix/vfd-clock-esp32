# Support privacy-enabled centrals (Android) in allowlist-only advertising

## Problem

Normal-mode advertising intentionally restricts scanning and connections to
bonded peers via `WatchService::resumeBondedAdvertising()`:

```cpp
m_advertising->setScanFilter(true, true);
```

`refreshBondedAllowlist()` populates the controller allowlist with each
bonded peer's identity address, preferring `bond_key.pid_key.static_addr`
when an IRK was exchanged (`ESP_LE_KEY_PID` present in `key_mask`) over the
raw `bd_addr`. This is correct in principle, but it only helps if the
**controller** can resolve an incoming Resolvable Private Address (RPA) back
to that identity address.

Android reconnects using a fresh RPA once bonded, rather than its identity
address. The project never calls `esp_ble_gap_config_local_privacy(true)`, so
the ESP32 controller has no resolving list and cannot match the phone's RPA
against the allowlist. The controller silently drops the scan/connect
request:

- nRF Connect's Scanner tab never sees the peripheral after the first pairing
  session ends.
- nRF Connect's Bonded tab issues a connect that never completes
  ("Connecting…" indefinitely).

A laptop (BlueZ/Chrome via the existing `tools/webui`) does not hit this gap
in practice and reconnects fine, which is why the issue was not caught
earlier.

Allowlist-restricted advertising outside pairing mode is intentional and
stays in place. This plan only adds controller-side RPA resolution so
privacy-enabled centrals can pass that existing filter.

## Root cause summary

1. Address resolution and the controller's Resolving List are both enabled
   by a single call, `esp_ble_gap_config_local_privacy(true)`, which
   `WatchService::setup()` never makes.
2. Without it, `setScanFilter(true, true)` has nothing to resolve incoming
   RPAs against, so it behaves as if the peer is simply not in the
   allowlist.
3. Whether the IRK needed for resolution is actually exchanged during
   bonding depends on `BLESecurity::setInitEncryptionKey()` /
   `setRespEncryptionKey()`, which are currently called with the Arduino-ESP32
   library's default key-distribution mask and are not verified to include
   `ESP_LE_KEY_PID`.

## Investigation steps (before writing code)

1. Read
   `~/.platformio/packages/framework-arduinoespressif32/libraries/BLE/src/BLEDevice.cpp`
   and confirm:
   - Whether `esp_ble_gap_register_callback()` is already claimed internally
     by the library (it is expected to be), and whether `gapEventHandler` is
     reachable/overridable for chaining an additional GAP event, or whether
     the project must poll instead of hooking the completion event.
   - The default arguments used by `BLESecurity::setInitEncryptionKey()` and
     `setRespEncryptionKey()` in
     `~/.platformio/packages/framework-arduinoespressif32/libraries/BLE/src/BLESecurity.cpp`
     and confirm `ESP_LE_KEY_PID` is included in the distributed key mask. If
     it is not, the key mask must be set explicitly and existing bonds must
     be re-paired, since a bond made without an exchanged IRK cannot be
     resolved regardless of controller privacy configuration.
2. Confirm `esp_ble_gap_config_local_privacy` and its completion event
   `ESP_GAP_BLE_SET_LOCAL_PRIVACY_COMPLETE_EVT` in the installed ESP-IDF
   `esp_gap_ble_api.h` for this project's pinned Arduino-ESP32/ESP-IDF
   version (see `plans/02-ble-datetime.md` for the currently resolved
   version numbers).

## Implementation

1. In `src/ble/service.cpp`, call `esp_ble_gap_config_local_privacy(true)`
   in `WatchService::setup()` immediately after `BLEDevice::init()` succeeds
   and before `BLEDevice::createServer()` or any advertising/security setup.
   This populates the controller's Resolving List from bonded IRKs and
   enables controller-based address resolution, so an incoming RPA can be
   matched against the identity addresses `refreshBondedAllowlist()` already
   installs.
2. Handle the asynchronous nature of this call:
   - If investigation confirms `gapEventHandler` can be chained cleanly,
     register for `ESP_GAP_BLE_SET_LOCAL_PRIVACY_COMPLETE_EVT` and gate
     `resumeBondedAdvertising()`'s first invocation on that completion rather
     than assuming it finishes before `setup()` reaches
     `BLEDevice::startAdvertising()`.
   - If chaining is impractical without patching the framework, document
     that reliance on the existing setup ordering (server creation, three
     service registrations, then advertising) as the de facto delay before
     the first advertising start, and note this as a known soft guarantee
     rather than a verified one. Do not add an arbitrary `delay()` as a
     substitute for verifying the event.
3. If step 1 of Investigation finds `ESP_LE_KEY_PID` is not part of the
   current default key-distribution mask, set it explicitly via
   `BLESecurity::setInitEncryptionKey()` / `setRespEncryptionKey()` in
   `WatchService::setup()`, keeping the call adjacent to the existing
   `BLESecurity::setKeySize()` / capability / authentication-mode calls.
4. No changes to `refreshBondedAllowlist()`, `resumeBondedAdvertising()`,
   `beginPairingMode()`, or GATT permission code are expected. The allowlist
   population logic and the security posture from `plans/03-ble-security.md`
   remain unchanged; this plan only makes the controller able to resolve
   what the allowlist already contains.
5. Apply `.clang-format` to changed files and build `env:espwroom32`.

## Scope boundaries

- Do not relax `setScanFilter(true, true)` in normal mode. Allowlist-only
  advertising outside pairing mode is intentional and stays as-is.
- Do not change pairing-mode advertising (`beginPairingMode()` already
  advertises unfiltered by design).
- Do not add a second, application-level peer-identity cache; the controller
  Resolving List and Bluedroid's existing bond storage remain the only
  sources of truth.
- Do not re-pair or clear existing bonds automatically. If step 3 turns out
  to be necessary, re-pairing existing bonded devices is a manual step for
  verification, not something the firmware performs on their behalf.

## Verification

1. Build:
   - Run `pio run -e espwroom32` (or `make build`) and confirm no warnings
     from the new GAP call.
2. Bonded reconnect after reboot (regression check):
   - Repeat the existing laptop/`tools/webui` bonded-reconnect flow and
     confirm it still works unchanged.
3. Android/nRF Connect reconnect (the actual bug):
   - Erase bonds, boot the clock, pair fresh from nRF Connect.
   - Disconnect, then confirm the peripheral reappears in the Scanner tab
     without re-entering pairing mode.
   - From the Bonded tab, connect and confirm it completes (no indefinite
     "Connecting…") and that Current Time, Environmental Sensing, and the
     watch service's characteristics are all visible and usable.
   - Power-cycle the ESP32 and repeat the Bonded-tab reconnect to confirm it
     survives peripheral reboot as well as central-side disconnect.
4. Multiple bonded peers:
   - With both a laptop and an Android device bonded, confirm each can
     independently reconnect through the allowlist without evicting or
     interfering with the other, consistent with
     `plans/03-ble-security.md`'s bond-capacity/eviction behavior.
5. Pairing-mode regression:
   - Confirm pairing mode still advertises unfiltered and a new, not-yet-
     bonded device can still enroll normally.

## Acceptance criteria

- A bonded Android device using a Resolvable Private Address can rediscover
  and reconnect to the peripheral in normal (non-pairing) mode without
  re-pairing.
- Allowlist-only advertising in normal mode is preserved; no unbonded
  peer becomes visible or connectable outside an open pairing window.
- Existing bonded-reconnect behavior for non-privacy-rotating centrals
  (laptop/BlueZ) is unaffected.
- No change to GATT-level authenticated-encryption permissions
  (`ESP_GATT_PERM_*_ENC_MITM`), which remain the primary access-control
  boundary regardless of advertising filtering.

## Local references

- `src/ble/service.cpp` — `WatchService::setup()`,
  `refreshBondedAllowlist()`, `resumeBondedAdvertising()`,
  `beginPairingMode()`.
- `plans/03-ble-security.md` — existing pairing/bonding/allowlist design
  this plan extends.
- `~/.platformio/packages/framework-arduinoespressif32/libraries/BLE/src/BLEDevice.cpp`
  and `BLESecurity.cpp` — GAP callback ownership and default key-distribution
  mask, per AGENTS.md's "check library sources" guidance.
