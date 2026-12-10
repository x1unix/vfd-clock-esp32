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

For local development, run `make webui` and open <http://127.0.0.1:8000>.

GitHub Actions deploys the Web UI when a push to `main` changes `tools/webui/**`
or `.github/workflows/deploy-webui.yml`. Only `tools/webui/` is published.

To enable deployment for the repository:

1. In **Settings → Pages → Build and deployment**, set **Source** to
   **GitHub Actions**.
2. Confirm the `github-pages` environment allows deployments from `main`.
3. After merging the workflow into `main`, go to **Actions → Deploy Web UI to
   GitHub Pages → Run workflow**, select `main`, and run the initial deployment.
   The same action can manually redeploy the site later.

The deployment's environment link reports the published URL. Pull requests,
feature-branch pushes, and manual runs on other branches do not deploy.
