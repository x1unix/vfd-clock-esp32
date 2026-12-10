# BLE VFD Clock

ESP32-based clock with VFD screen.

See [docs](./docs/RESOURCES.md) for parts documentation and datasheets.

## Prerequesities

1. Install [PlatformIO Core CLI](https://docs.platformio.org/en/latest/core/index.html).
2. Install GNU Make.

## Setup

1. Create a repo out of this template.
2. Run `make compiledb`

> [!NOTE]
> `make compiledb` should be executed every time a new Arduino library is installed.

## Building project

Use `make build`, `make upload` and `make monitor` commands.

## Tools

### Web UI

Use the [hosted Web UI](https://x1unix.github.io/vfd-clock-esp32/) to set the
clock's date and time, read temperature and humidity, and send notifications.
Connecting requires a browser with Web Bluetooth support and a nearby clock.
