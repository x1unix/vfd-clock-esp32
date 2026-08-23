# Web UI environment and notifications plan

## Outcome

Extend `tools/webui/index.html` so one authenticated Web Bluetooth connection
supports all currently exposed user-facing capabilities: setting the clock,
reading temperature and humidity, and pushing notification text to the VFD.

## Implementation

1. Add the Environmental Sensing Service (`0x181A`) and the watch service
   (`c180e15e-6fc4-cafe-babe-0d2f83b57200`) to the device request's optional
   services, then discover their temperature, humidity, and push-message
   characteristics after connecting.
2. Show temperature and relative humidity in a dedicated climate panel. Read
   both characteristics immediately after connecting and every five seconds
   while connected. Decode their two-byte little-endian Bluetooth SIG formats,
   including the reserved unknown values, and stop polling on disconnect.
3. Add a notification form which UTF-8 encodes non-empty text and writes it to
   the watch's write-only push characteristic. Disable controls while they are
   unavailable or an operation is running, and report failures through the
   existing accessible status UI.
4. Treat the newer environmental and notification services as optional during
   discovery. If a bonded client has a stale GATT cache or connects to older
   firmware, keep time sync available and identify which feature is missing
   instead of tearing down the whole connection.
5. Keep the current time display and time-sync behavior intact while adjusting
   the layout and labels to cover all three features.

## Verification

- Check the inline JavaScript for syntax errors.
- Build the PlatformIO project with `make build` to ensure the firmware and its
  advertised UUIDs still compile together.
- On a Web Bluetooth-capable browser, connect and confirm climate values update
  immediately and every five seconds, notification text appears on the VFD,
  and reconnecting restores all controls and polling.
