# Android RPA reconnect failure investigation

## Outcome

Investigation and classic ESP32 verification are complete.

The original ESP32 cannot resolve an initiator's Resolvable Private Address
(RPA) while applying its controller Filter Accept List. Consequently, bonded
Android reconnects fail whenever normal advertising filters connection
requests, even though the correct identity address and IRK were exchanged.

The implemented solution selects admission behavior from the SoC capability:

- SoCs with `SOC_BLE_DEVICE_PRIVACY_SUPPORTED == 1`, such as ESP32-C6, retain
  controller privacy and `setScanFilter(true, true)`.
- Classic ESP32 advertises with `setScanFilter(false, false)`, lets Bluedroid
  resolve the RPA in the host, and immediately disconnects peers that are
  neither bonded nor connecting during explicit enrollment.

The classic ESP32 build and on-device verification succeeded. The ESP32-C6
branch remains to be built and tested when that target is added.

## Original symptom

Fresh Android enrollment worked end-to-end: discovery, connection, passkey
pairing, bonding, GATT discovery, and characteristic reads. A subsequent
bonded reconnect stalled and nRF Connect eventually reported:

```text
Error 133 (0x85): GATT ERROR
Disconnected
```

The Android HCI trace showed that error 133 was only the final GATT API error.
Across 12 reconnect attempts:

1. Android initiated the connection using a rotating RPA.
2. Android reported a provisional successful LE connection.
3. It issued `LE Read Remote Features`.
4. No ACL, L2CAP, SMP, ATT, or GATT packet was exchanged.
5. The operation and link failed 115-138 ms later with status/reason `0x3E`,
   "Connection Failed to be Established."

Android's initial connection-complete event did not prove that the ESP32
accepted `CONNECT_IND`; the initiator can schedule the connection locally and
then report `0x3E` when the peripheral never responds.

## Investigation evidence

### Pairing, privacy, and identity keys

The custom GAP handler was confirmed additive: it received the privacy event
while the library's built-in handler continued to dispatch passkey,
authentication, and key events.

Selected sanitized serial evidence:

```text
BLE local privacy request: result=0
BLE local privacy completion: status=0
BLE bond diagnostic before bonded advertising: count=2
BLE bond diagnostic: peer_identity_key=1 key_mask=0x03 identity_addr_type=0
key type = ESP_LE_KEY_PID
BLE authentication completion: flow=enrollment success=1 failure_reason=0 bond_count=2
```

This proves that privacy setup completed and that the default key-distribution
mask included `ESP_BLE_ID_KEY_MASK`. Android supplied its peer identity key;
missing IRK/PID distribution was not the cause.

### Filtered cold-boot reconnect

After a power cycle, Bluedroid restored the bonds, privacy completed, the
allowlist operations succeeded, and filtered advertising started once:

```text
Boot diagnostic: count=1 reset_reason=1
BLE local privacy completion: status=0
BLE bond diagnostic before bonded advertising: count=2
BLE allowlist completion: operation=2 status=0
BLE allowlist completion: operation=1 status=0
BLE allowlist completion: operation=1 status=0
BLE advertising transition: target=bonded action=start filter=allowlist interval_ms=1000 bond_count=2
```

Reconnect attempts produced no GAP security event, GATTS connect event, or
disconnect event. The application continued its periodic sensor work. This
excluded an application reset, stale warm state, failed privacy setup, failed
allowlist updates, and the duplicate post-disconnect advertising-start race.

### Test A: unfiltered connections at 1000 ms

Normal advertising was changed only to `setScanFilter(false, false)`. The
1000 ms interval, privacy setup, bonds, security policy, CPU frequency, and
GATT permissions remained unchanged.

```text
BLE advertising transition: target=bonded action=start filter=all-test-a interval_ms=1000 bond_count=2
WatchService::onConnect: conn_id=0 conn_handle=0 remote_addr=<redacted> remote_addr_type=1
BLE authentication completion: flow=bonded-reconnect success=1 failure_reason=0 bond_count=2
GATT ServerEvent: ESP_GATTS_READ_EVT
WatchService::onDisconnect: conn_id=0 remote_addr=<redacted> reason=19
```

The initial connection and two subsequent reconnects succeeded. GATT discovery
and characteristic reads worked each time. This excluded the advertising
interval, CPU-frequency baseline, bonding/authentication, GATT, and the
post-disconnect restart sequence as independent causes.

### Test A2: scan-any, connection-filtered

Normal advertising was changed only to `setScanFilter(false, true)`, selecting
`ADV_FILTER_ALLOW_SCAN_ANY_CON_WLST`.

```text
BLE advertising transition: target=bonded action=start filter=scan-any-connect-allowlist-test-a2 interval_ms=1000 bond_count=2
BLE allowlist completion: operation=2 status=0
BLE allowlist completion: operation=1 status=0
BLE allowlist completion: operation=1 status=0
```

The peripheral appeared in the Scanner tab, but reconnect reproduced the
original failure and never reached an ESP32 host connection callback.

| Scan filtering | Connection filtering | Result |
| --- | --- | --- |
| Disabled | Disabled | Bonded RPA reconnect succeeds repeatedly |
| Disabled | Enabled | Reconnect fails before ESP32 host notification |
| Enabled | Enabled | Original reconnect failure |

`connectWhitelistOnly=true` was therefore sufficient to cause the failure.

## Source-backed root cause

The pinned ESP-IDF source establishes the target behavior:

- Classic ESP32 defines `SOC_BLE_DEVICE_PRIVACY_SUPPORTED` as `0`.
- ESP32-C6 defines it as `1`.
- On classic ESP32, `CONTROLLER_RPA_LIST_ENABLE` defaults to `FALSE` and the
  controller Resolving List add path is compiled out.
- ESP-IDF's `BT_BLE_RPA_SUPPORTED` help states that controller-white-list
  functions requiring address resolution cannot be used with host-side RPA
  resolution.
- On an incoming legacy connection, Bluedroid resolves the RPA against stored
  IRKs before dispatching the host-visible connection callback.

`esp_ble_gap_config_local_privacy(true)` returning success does not add missing
controller device-privacy capability. It remains useful for the supported
privacy behavior, but the classic controller cannot resolve Android's RPA
before Filter Accept List admission.

Failure sequence:

```text
Android sends CONNECT_IND using an RPA
  -> classic ESP32 controller applies its identity-address allowlist
  -> controller cannot resolve the RPA and does not enter the connection
  -> Android receives no response during the first connection events
  -> Android reports 0x3E
  -> nRF Connect reports GATT error 133
```

## Implemented fix

The code includes `soc/soc_caps.h` and uses this compile-time boundary:

```cpp
#if defined(SOC_BLE_DEVICE_PRIVACY_SUPPORTED) && SOC_BLE_DEVICE_PRIVACY_SUPPORTED == 1
// Controller privacy path.
#else
// Host resolution and admission path.
#endif
```

### Device-privacy-capable SoCs

- Keep local privacy and PID/IRK key distribution enabled.
- Populate the Filter Accept List from stored bond identity addresses.
- Use `setScanFilter(true, true)` during bonded advertising.
- Keep pairing-mode advertising unfiltered.

### Classic ESP32

- Keep local privacy and PID/IRK key distribution enabled.
- Do not populate or depend on the Filter Accept List for bonded advertising.
- Use `setScanFilter(false, false)` so the link reaches host RPA resolution.
- After `SecurityCoordinator::onConnect()` stores the resolved peer and
  connection ID, accept only a stored bond or an explicitly allowed enrollment
  connection.
- Immediately disconnect any other peer without holding `m_peerMutex` across
  the disconnect API call.

Authenticated/MITM characteristic permissions remain unchanged. An unknown
peer can briefly occupy the legacy ESP32 link before disconnection, so the
fallback has weaker denial-of-service resistance than controller admission;
it does not grant access to protected GATT data.

## Verification

`make build` succeeds for the current `espwroom32` target.

On-device verification of the classic ESP32 implementation succeeded:

- an existing bonded Android device reconnects after cold boot;
- GATT discovery and characteristic reads succeed;
- repeated disconnect/reconnect succeeds;
- an unbonded peer is rejected outside pairing mode;
- explicit pairing mode still permits enrollment and bond creation;
- the newly bonded peer reconnects successfully afterward.

Future ESP32-C6 verification must confirm that the capability macro selects
the controller path and repeat pairing, cold-boot RPA reconnect, GATT access,
and unbonded-peer rejection.

## Security and maintenance constraints

- Do not weaken `ESP_GATT_PERM_*_ENC_MITM` permissions.
- Do not clear bonds automatically.
- Do not log IRKs, link keys, passkeys, or peer addresses.
- Do not add `esp_ble_gap_set_privacy_mode()` to the classic ESP32 path; the
  pinned API does not support it there.
- Keep the 1000 ms bonded advertising interval; testing excluded it as a
  cause.
- Retain controller filtering on SoCs that support device privacy.

## References

- `plans/06-ble-support-rpa-credentials.md` - original RPA credential design
- `src/ble/service.cpp` - privacy setup and capability-gated advertising
- `src/ble/security_coordinator.cpp` - legacy host admission enforcement
- Installed ESP-IDF `soc_caps.h`, `bt_target.h`, `btm_ble_privacy.c`,
  `btm_ble.c`, and Bluedroid Kconfig sources
- Espressif issue #11804: <https://github.com/espressif/esp-idf/issues/11804>
