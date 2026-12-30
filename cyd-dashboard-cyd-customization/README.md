# CYD Dashboard

A multi-screen information dashboard for the ESP32 "Cheap Yellow Display" (CYD / ESP32-2432S028), built with PlatformIO and LovyanGFX. This fork is being adapted into a general-purpose home information display. Amateur-radio screens, fetchers and their data models have been removed; the ISS Tracker is retained.

See [History.txt](History.txt) for the upstream version history.

## Screens

The customized build currently exposes these eight dashboard screens:

| Screen | Description | Data source | Refresh |
|--------|-------------|-------------|---------|
| **Clock** | Digital clock, date, timezone, moon phase and sunrise/sunset | NTP / calculated | Continuous |
| **Weather** | Current conditions and 7-day forecast | Open-Meteo | 10 min |
| **ISS Tracker** | Day/night world map, ISS position and ground track, range and next pass | ISS orbital model / live position | Continuous / scheduled |
| **BBC News** | News headlines with thumbnail images | BBC RSS | 10 min |
| **Apple/Tech News** | Technology headlines with thumbnails | MacRumors RSS | 10 min |
| **Stocks Tracker** | Selectable stock or crypto chart | Yahoo Finance | 2 min |
| **Finance** | DAX performance index and Deutsche Telekom (DTE) with market quote, daily change and one-month mini chart | Yahoo Finance (`^GDAXI`, `DTE.DE`) | 2 min |
| **AdGuard** | DNS query count, blocked requests, allowed requests and block percentage | AdGuard Home `/control/stats` | 30 s |

The original amateur-radio screen IDs remain reserved internally for compatibility with existing settings files, but those screens are hidden from the on-device screen manager and disabled by default.

## Hardware

- **Board:** ESP32-2432S028 "Cheap Yellow Display" (ESP32 + 2.8" 320×240 ILI9341 + XPT2046 touch)
- **Flash:** 4 MB (custom partition: 1.875 MB app + 2 MB SPIFFS, no OTA)
- **Onboard RGB LED:** used for status indication (blue startup / green ISS-visible / red lightning)
- **microSD slot:** optional — used only for saving screenshots (FAT32, on the CYD's VSPI bus)
- **Power:** USB — the board draws up to ~400 mA during WiFi transmit

## Display Compatibility

The "Cheap Yellow Display" name covers several board variants with different display and touch controllers. The firmware is configured for the most common variant (ESP32-2432S028 with ILI9341 + XPT2046), but adapting it to other variants only requires editing `include/lgfx_config.h`.

### Step 1 — Identify your chips

There are two chips to identify:

**Display controller** — look at the small IC nearest the flat-flex ribbon cable connector on the back of the board. The most common markings are:
- `ILI9341` — 2.8" 320×240, the most common CYD display (used on this board)
- `ST7789` — found on some 2.4" and 2.8" variants
- `ILI9488` — 3.5" 320×480 variants

**Touch controller** — look at the small IC on the *front* of the PCB (the side with the USB connector). The part number is usually laser-engraved on the top of the chip:
- `XPT2046` or `ADS7846` — resistive touch, the most common CYD touch chip
- `GT911` — capacitive touch (glass surface, no pressure needed)
- `CST816S` — capacitive touch, found on some newer variants
- `FT5206` / `FT5x06` — capacitive touch, less common

### Step 2 — Match your chips to LovyanGFX driver classes

Open `include/lgfx_config.h` and change the four class declarations near the top of the `LGFX` class to match your hardware:

| Chip found on board | LovyanGFX class to use |
|---|---|
| ILI9341 (display) | `lgfx::Panel_ILI9341` |
| ST7789 (display) | `lgfx::Panel_ST7789` |
| ILI9488 (display) | `lgfx::Panel_ILI9488` |
| XPT2046 / ADS7846 (touch) | `lgfx::Touch_XPT2046` |
| GT911 (touch) | `lgfx::Touch_GT911` |
| CST816S (touch) | `lgfx::Touch_CST816S` |
| FT5206 / FT5x06 (touch) | `lgfx::Touch_FT5x06` |

The lines to change in `lgfx_config.h` are:

```cpp
lgfx::Panel_ILI9341  _panel_instance;   // ← change to match your display chip
lgfx::Touch_XPT2046  _touch_instance;   // ← change to match your touch chip
```

### Step 3 — Check the pin assignments

Most 2.8" CYD boards share the same wiring, but verify against the table below if your display is blank or your touch doesn't respond:

| Signal | Pin (standard CYD28) | Notes |
|--------|----------------------|-------|
| Display SCLK | 14 | HSPI |
| Display MOSI | 13 | HSPI |
| Display MISO | 12 | HSPI |
| Display DC | 2 | Data/Command select |
| Display CS | 15 | |
| Backlight | 21 | PWM via `Light_PWM` |
| Touch SCLK | 25 | VSPI |
| Touch MOSI | 32 | VSPI |
| Touch MISO | 39 | VSPI (input-only GPIO) |
| Touch CS | 33 | |
| Touch IRQ | 36 | Input-only GPIO |

If your board has different silkscreen labels, update the `cfg.pin_*` lines in the `_bus_instance` and `_touch_instance` config blocks accordingly.

> **Capacitive touch (GT911, CST816S, FT5x06):** these use I²C rather than SPI. Replace the `spi_host`, `pin_sclk`, `pin_mosi`, `pin_miso`, and `pin_cs` lines with:
> ```cpp
> cfg.i2c_port = 0;
> cfg.pin_sda  = 33;   // check your board's silkscreen
> cfg.pin_scl  = 32;
> cfg.i2c_addr = 0x5D; // GT911: 0x5D or 0x14; CST816S: 0x15; FT5x06: 0x38
> cfg.freq     = 400000;
> ```

### Step 4 — Fix display or touch orientation problems

If the image is **upside-down or mirrored**, change `offset_rotation` in the panel config block:

```cpp
cfg.offset_rotation = 0;  // try 0, 1, 2, or 3
```

If **touches are rotated or mirrored** relative to what's shown, change `offset_rotation` in the touch config block (values 0–7 cover all combinations of rotation and axis swap — see the comments in `lgfx_config.h` for what each value does).

If colours look **wrong (red and blue swapped)**, set:

```cpp
cfg.rgb_order = true;
```

### Step 5 — Run touch calibration

After any hardware change, go to **Settings > Touch Calibrate** on the device to recalibrate the touch screen for your specific unit. The calibration is saved to flash and survives reboots.

## Status Bar

The status bar sits at the top of every screen:

- **Left** — current screen number/total and name, e.g. `3/8 ISS Tracker`
- **Centre** — local time (`HH:MM`); tap to jump to the Clock screen
- **Right** — four tap targets, evenly spaced:
  - ⏯ **Play/Pause** — toggle auto-advance
  - ☰ **Jump to screen** — open a two-column menu of every enabled screen; tap one to jump straight to it (the current screen is highlighted)
  - **WiFi bars** — signal strength (0–4 bars); tap to show an overlay with SSID, IP address, MAC address, and RSSI
  - ⚙ **Settings cog** — open on-device Settings

## Features

- **Touch navigation** — swipe between screens or use the status bar screen picker
- **Auto-play** — configurable screen cycling with play/pause
- **ISS pass prediction** — next pass, rise/set times, azimuth and peak elevation
- **ISS pass alert** — optionally switch to the ISS Tracker while a pass is active
- **Weather alerts** — lightning warning banner and optional red LED indication
- **News popups** — tap a headline to read its expanded text
- **AdGuard Home statistics** — live DNS query and block counters
- **WiFi information** — signal strength, SSID, IP address and MAC address overlay
- **Touch calibration** — calibration stored persistently in SPIFFS
- **Automatic timezone detection** — based on the configured location
- **Brightness and unit preferences** — immediate display and measurement settings
- **Service tools** — optional screenshots to microSD and demo states for testing
- **Efficient memory management** — streamed HTTP parsing and TLS heap reserves

## Building

### Prerequisites

- [PlatformIO Core](https://platformio.org/) (CLI, or the VSCode/CLion plugin)
- A USB cable to the CYD board
- ~2 GB free disk — the first build downloads ESP-IDF 4.4.5 and its toolchain

### VS Code

Open `cyd-dashboard.code-workspace` (**File > Open Workspace from File...**). It
sets sensible defaults and recommends the PlatformIO extension.

Preconfigured tasks are available via **Terminal > Run Task** (Build is also
bound to the default build shortcut):

| Task | What it does |
|------|--------------|
| PlatformIO: Build | Compile |
| PlatformIO: Upload | Compile and flash |
| PlatformIO: Monitor | Serial log at 115200 |
| PlatformIO: Regenerate sdkconfig and build | Deletes `sdkconfig.esp32dev` first — use after editing `sdkconfig.defaults` |
| PlatformIO: Upload File System | Flash SPIFFS (see the warning below) |

These call PlatformIO's bundled interpreter explicitly rather than whatever
`pio` resolves to on your PATH — so it is that interpreter which needs the
`setuptools<81` fix below.

### One-time setup: restore `pkg_resources`

This project pins `platform = espressif32@5.4.0` (see *Toolchain notes* below).
That platform's build script imports Python's `pkg_resources`. Two independent
changes have since removed it — Python 3.12 dropped the implicit bundling, and
**setuptools removed the module outright in v81** — so on a current toolchain
every build fails immediately with:

```
ModuleNotFoundError: No module named 'pkg_resources'
```

Fix it once, for whichever Python runs `pio`:

```bash
# Which interpreter is it?  (look at the "Python" line)
pio system info

# PlatformIO's bundled environment — the usual case
~/.platformio/penv/bin/python -m pip install "setuptools<81"
```

The `<81` bound matters and is not cosmetic. Measured on Python 3.14.5:

| setuptools | `import pkg_resources` |
|-----------:|------------------------|
| 83.0.0     | ModuleNotFoundError |
| 80.10.2    | works |
| 75.9.1     | works |

Note the `pio` on your PATH and PlatformIO's bundled `~/.platformio/penv/bin/pio`
are often **different interpreters** — fixing one does not fix the other. The
VS Code tasks in this repo all call the bundled one, so that is the one worth
fixing first.

> A PlatformIO core update can replace the bundled interpreter and silently undo
> this. If the error reappears after updating PlatformIO, just run the install
> again.

### Build, flash, monitor

```bash
# Build only
~/.platformio/penv/bin/pio run

# Build and upload firmware
~/.platformio/penv/bin/pio run --target upload

# Watch the serial log (115200 baud)
~/.platformio/penv/bin/pio device monitor
```

If the board is not auto-detected, pass the port explicitly:

```bash
~/.platformio/penv/bin/pio run --target upload --upload-port /dev/cu.usbserial-XXXXXXX
```

(Plain `pio` works too, once that interpreter has `setuptools<81` installed.
Windows: `%USERPROFILE%\.platformio\penv\Scripts\pio.exe`.)

The first build compiles all of ESP-IDF and takes roughly 15–20 minutes.
Later builds are ~10 seconds.

### Prebuilt Windows flash bundle

Every successful GitHub Actions build publishes a ready-to-flash artifact. Open
[Actions](https://github.com/Neferax/cyd-dashboard/actions), select the latest
successful **CYD firmware build**, and download its
`cyd-dashboard-esp32dev-…` artifact. Extract the ZIP, then run
`flash_windows.bat COMx` (replace `COMx` with the board's actual port).
The script installs esptool if needed and flashes the bootloader, partition
table and firmware.

### Uploading WiFi credentials via SPIFFS (optional)

```bash
~/.platformio/penv/bin/pio run --target uploadfs
```

> **Warning:** this rewrites the whole SPIFFS partition, which also holds your
> saved **touch calibration**. You will need to re-run Touch Calibrate from
> Settings afterwards. Prefer the captive portal (see *First boot*) unless you
> specifically need to preload `data/wifi.txt`.

### Toolchain notes

Two things about this project's build are unusual and easy to break:

**1. The platform version is pinned deliberately.** `platformio.ini` sets
`platform = espressif32@5.4.0` with `framework = arduino, espidf`. A combined
Arduino + ESP-IDF build requires both frameworks to be built against the *same*
ESP-IDF, and 5.4.0 is the newest release where that holds (Arduino 2.0.6 and
framework-espidf 4.4.5 are both IDF 4.4.x). **Every 6.x release** pairs an
IDF-4.4-based Arduino core with framework-espidf 5.x, which cannot be combined.
Do not bump the pin without re-checking that pairing.

The combined build exists so `sdkconfig.defaults` actually takes effect — under
plain `framework = arduino`, mbedTLS ships **prebuilt** and no setting in
`platformio.ini` can reconfigure it.

**2. Editing `sdkconfig.defaults` alone does nothing.** It only *seeds* the
generated `sdkconfig.esp32dev` on first build. To change any `CONFIG_*` value:

```bash
rm sdkconfig.esp32dev
~/.platformio/penv/bin/pio run
```

`sdkconfig.esp32dev` is generated and gitignored; `sdkconfig.defaults` is the
source of truth.

### Troubleshooting

**`ModuleNotFoundError: No module named 'pkg_resources'`**
Install `setuptools<81` into the interpreter running `pio` — see *One-time
setup* above. If it worked before and suddenly broke, a PlatformIO core update
probably replaced the bundled interpreter; run the install again.

**`MissingPackageManifestError: Could not find one of 'package.json' manifest files in the package`**
A downloaded toolchain package is missing its `package.json` manifest — an
incomplete or interrupted install, not a firmware fault. It shows up on this
project's first build because the combined `arduino, espidf` build (see
*Toolchain notes*) pulls in ESP-IDF 4.4.5 and its full toolchain (~2 GB,
15–20 min); a dropped connection or a Ctrl-C mid-download leaves a package
folder half-written. A plain `framework = arduino` project doesn't need those
packages, which is why an older build may install cleanly on the same machine.

Find the broken package(s) — any folder without a manifest:
```bash
for d in ~/.platformio/packages/*/; do [ -f "$d/package.json" ] || echo "BROKEN: $d"; done
```
Delete the ones it prints, then rebuild (`pio run`) to re-download them. If that
doesn't clear it, remove the platform and its cache and let it fully reinstall
(needs a stable connection):
```bash
rm -rf ~/.platformio/platforms/espressif32* ~/.platformio/.cache
pio run
```

**A `CONFIG_*` change in `sdkconfig.defaults` had no effect**
Delete `sdkconfig.esp32dev` and rebuild.

**Board boots to `[wifi] trying ...` then the serial port disappears**
Not a firmware fault. WiFi radio init draws ~300 mA; if the USB port is
current-limited the rail collapses and takes the USB-serial chip off the bus
with it. The tell is the *serial device* vanishing rather than a panic or
backtrace. Unplug and replug, try a different port or cable, or use a powered
hub. This is most likely after several flashes in quick succession.

**`Error: The program size ... is greater than maximum allowed`**
`board_build.partitions = partitions.csv` is missing from `platformio.ini`. The
partition table is needed in *both* `platformio.ini` (what the size check reads)
and `sdkconfig.defaults` (what actually gets flashed).

**Compile fails on a warning**
`-Werror=all` is on deliberately and the project builds warning-clean. Fix the
warning rather than adding `build_unflags` to silence it.

### First boot

1. The board creates a WiFi access point called **CYD-Dashboard**
2. Connect to it with a phone or laptop
3. Open **192.168.4.1** in a browser
4. Select your WiFi network and enter the password
5. The board restarts and connects to your network

Alternatively, create `data/wifi.txt` with your SSID on line 1 and password on line 2, then upload SPIFFS before first boot.

### Configuration

Open the on-device settings with the gear icon in the status bar:

- **Brightness** — slider and quick presets
- **Distance Units** — miles or kilometres
- **ISS Pass Alert** — jump to the ISS Tracker during a pass
- **ISS Pass LED** — green LED indication during an ISS pass
- **Lightning LED** — red LED indication for a weather alert
- **Location** — Maidenhead locator used for weather, map and pass calculations; timezone is detected after saving
- **Screens** — enable or disable the eight supported dashboard screens
- **Service** — screenshot and diagnostic/demo controls
- **Startup LED** — blue LED while initial data is loading
- **Stocks Tracker** — select a symbol and chart range
- **Finance** — DAX and Deutsche Telekom daily market overview
- **Temperature** — Celsius or Fahrenheit
- **Timezone** — select manually or use location auto-detection
- **Touch Calibrate** — recalibrate the resistive touchscreen

AdGuard defaults to the local host `192.168.178.133` on HTTP port `80`. Optional HTTP Basic Auth fields are stored in the device settings file; credentials are not included in the public repository. The display integration reads AdGuard Home's `/control/stats` endpoint.

## Testing

The project has a Unity unit-test suite, run through PlatformIO:

```bash
# Build, flash, and run the tests on a connected board
~/.platformio/penv/bin/pio test -e test

# Compile the test binary only (no board needed) — useful as a quick check
~/.platformio/penv/bin/pio test -e test --without-uploading --without-testing
```

**The tests run on the ESP32, not on the host.** Almost every source file includes
hardware headers (LovyanGFX, WiFi, HTTPClient, SPIFFS, ArduinoJson) at file scope,
so the pure logic can't be compiled on a PC without an impractical fake layer.
Running on-device exercises the *real* firmware functions in their real
environment instead. The `[env:test]` environment (see `platformio.ini`) compiles
`src/` into the test binary and defines `RUN_UNIT_TESTS`, which makes `main.cpp`
hand its `setup()`/`loop()` over to the Unity runner in `test/`. The normal
`pio run` firmware build is unaffected.

Current coverage focuses on the pure, deterministic logic that's safe to assert:

| Suite (`test/test_logic`) | Function under test | Source |
|---|---|---|
| Maidenhead grid → lat/lon | `gridToLatLon` | `settings.cpp` |
| IANA zone → timezone index (incl. aliases) | `tzFindByIana` | `settings.cpp` |
| Price thousands-separators | `fmtPrice` | `ui.cpp` |

Hardware-bound behaviour (rendering, WiFi, HTTPS fetching, touch) is not
unit-tested — it needs the device and its live data sources — so those paths are
still verified by running the firmware.

## Project Structure

```
include/
  config.h              Screen IDs, API URLs, timing, LED/SD pins, colour palette
  data_store.h          Shared data structures for all screens
  settings.h            Persistent device settings
  service.h             Service-menu hooks (SD screenshot, fake lightning/ISS)
  moon_texture.h        41×41 RGB565 moon photograph (PROGMEM, ~3.4 KB flash)
  screen_*.h            Per-screen headers
  lgfx_config.h         LovyanGFX display/touch configuration (touch bit-banged)
  fonts/                DejaVu font headers (extended with Latin-1 / € / punctuation)
src/
  main.cpp              Setup, touch handling, screen cycling, RGB LED, ISS pass alert
  ui.cpp                Sprite management, status bar, overlays, draw dispatch
  fetch.cpp             Background fetch task (core 1), all API calls, ISS pass prediction
  settings.cpp          SPIFFS load/save, grid-to-lat/lon, timezone table
  screenshot.cpp        SD-card BMP screenshot capture (SdFat on VSPI)
  screen_*.cpp          Per-screen rendering
  fonts/dejavu_ext.cpp  Generated extended DejaVu glyph tables
data/
  wifi.txt              WiFi credentials (SSID + password, gitignored)
test/
  test_logic/           On-device Unity unit tests (pio test -e test)
tools/
  gen_dejavu_ext.py     Regenerates fonts/dejavu_ext.cpp from DejaVuSans.ttf

cyd-dashboard.code-workspace   VS Code workspace (settings + recommended extensions)
.vscode/tasks.json      Build / Upload / Monitor tasks
platformio.ini          Platform pin, framework, build flags — see Toolchain notes
sdkconfig.defaults      ESP-IDF config; source of truth for all CONFIG_* values
                        (delete the generated sdkconfig.esp32dev to re-apply)
partitions.csv          4 MB layout: 1.94 MB app0 + 2 MB SPIFFS, no OTA
```

Every function across the headers and sources carries a Doxygen header block
(`@brief` / `@param` / `@return`) documenting its purpose, parameters, and
success/failure return semantics.

## Data Sources

- **Weather and timezone lookup:** [Open-Meteo](https://open-meteo.com/)
- **ISS position:** live position source and local orbital/pass calculations
- **News:** BBC RSS and MacRumors RSS
- **Stocks and Finance:** Yahoo Finance chart API (`^GDAXI` and `DTE.DE` on the Finance page)
- **AdGuard Home:** local `/control/stats` endpoint
- **Thumbnails:** [wsrv.nl](https://wsrv.nl/) image proxy for resizing

## Licence

Released under the [MIT License](LICENSE).


### Familienkalender konfigurieren

Die Kalender-Zugangsdaten werden nicht im Repository gespeichert. Nach dem Flashen findest du unter **Settings → Service** die lokale IP-Adresse sowie einen zufällig erzeugten Zugangscode. Öffne im Heimnetz `http://<CYD-IP>/`, melde dich mit Benutzername `admin` und dem angezeigten Code an und trage dort die Google-Apps-Script-Web-App-URL sowie den API-Schlüssel ein. Die Werte werden ausschließlich in der lokalen SPIFFS-Konfiguration des Geräts gespeichert.

**Sicherheit:** Die Konfigurationsseite ist per HTTP Digest-Authentifizierung geschützt, aber HTTP selbst verschlüsselt die übertragenen Formulardaten nicht. Deshalb nur in einem vertrauenswürdigen privaten WLAN verwenden; nicht ins Internet weiterleiten oder per Portfreigabe veröffentlichen.


### Bambu Lab A1 mini / AMS Lite

Die Bambu-Seite liest den Drucker lokal und ausschließlich lesend über MQTT/TLS (Port 8883). Unter **Settings → Service** findest du die IP-Adresse und den zufälligen Portal-Zugangscode. Öffne `http://<CYD-IP>/`, melde dich mit `admin` und dem angezeigten Code an und hinterlege die Drucker-IP, Seriennummer und den achtstelligen LAN-Zugangscode. Für die Statusabfrage muss der Drucker im lokalen Netzwerk erreichbar sein und der LAN-Zugang aktiviert sein. Die Firmware sendet nur eine Statusabfrage (`pushall`); Drucksteuerung ist nicht implementiert.

Die lokalen Verbindungen zu Bambu MQTT und Google Apps Script nutzen derzeit TLS ohne Zertifikatsprüfung (Bambu stellt ein lokales selbstsigniertes Zertifikat bereit; die Google-Verbindung verwendet denselben bestehenden TLS-Transport wie die übrigen Datenquellen). Die Weiterleitung des Kalenderabrufs wird zusätzlich auf `script.googleusercontent.com` begrenzt. Das ist auf ein vertrauenswürdiges Heimnetz beschränkt; weder MQTT noch die Konfigurationsseite ins Internet freigeben.


### CYD display geometry

The ILI9341 panel is configured in its native landscape geometry (320 × 240). LovyanGFX rotation 6 is used for the upright landscape mounting with the USB connector on the right; do not switch this panel to the portrait-native 240 × 320 geometry with rotation 1.
