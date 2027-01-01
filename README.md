# FACET Panel / 折光

A local-first Home Assistant touchscreen for the **Guition JC3248W535 ESP32-S3** development board (3.5-inch, 320 × 480 native, 480 × 320 landscape). Built with ESPHome and LVGL; inspired by the clean, square Metro tile design.

[中文说明](README.zh-CN.md) · [Hardware and wiring](docs/hardware.md) · [FACET Manager (HACS)](https://github.com/HerbertHe/ha-facet-panel) · [Protocol v2](docs/manager-protocol.md) · [Third-party notices](THIRD_PARTY.md)

## Preview

The following are native-size **illustrative UI previews rendered with fictional data** and the project's actual assets. They are not photographs or live household screenshots.

| Home | Family |
| --- | --- |
| ![Home preview](docs/screenshots/home.png) | ![Family menu preview](docs/screenshots/family.png) |
| Room catalog | Weather details |
| ![Rooms preview](docs/screenshots/rooms.png) | ![Weather preview](docs/screenshots/weather.png) |

| Notifications | Notification detail |
| --- | --- |
| ![Notification list](docs/screenshots/notice-list.png) | ![Notification detail](docs/screenshots/notice.png) |

## Features

- Dark 480 × 320 interface with large, square-cornered navy tiles, swipe navigation and touch feedback.
- Local time, Gregorian year/month/day, Chinese lunar calendar (2020–2099), indoor temperature, humidity and CO₂.
- Home Assistant weather, daily and day/night forecasts, hourly temperature chart and warning details. Optional QWeather Pro integration; absent data remains unavailable.
- Dynamic area/device catalog, favorites, scenes and HAIR buttons. Light, fan, cover position/tilt, climate and media controls reflect reported capabilities. Sensitive actions require confirmation where supported; physical execution is not inferred from API acceptance.
- Native encrypted ESPHome API, OTA, AP captive portal, Improv serial, DPP provisioning and mDNS Home Assistant discovery.
- ESPHome Bluetooth proxy with three active connection slots; displays optional Home Assistant Xiaomi Mesh integration status, not a standalone Xiaomi or Espressif Mesh gateway.
- I²S speaker touch sound and Home Assistant announcement audio; brightness and screen timeout.
- Optional 3D home QR link (default `http://homeassistant.local:8099/`; edit to match your own published panel).
- Native A8 icons with antialiasing; 7,592-glyph losslessly compressed 4-bpp Chinese body font and a bounded PSRAM cache. Other fonts retain their original antialiasing.

## Supported board

| Component | Configuration |
| --- | --- |
| Board | Guition JC3248W535 / JC3248W535C display board, also sold by Spotpear (verify PCB revision before flashing) |
| MCU | ESP32-S3-WROOM-1, dual-core up to 240 MHz; 2.4 GHz Wi-Fi and BLE |
| Flash / PSRAM | 16 MB flash; octal PSRAM, 80 MHz (8 MB on tested board) |
| LCD | AXS15231B, vendor QSPI initialization, RGB565, 40 MHz |
| Touch | AXS15231 I²C, SDA GPIO4 / SCL GPIO8 |
| Backlight | GPIO1 PWM |
| Speaker | External I²S DAC/amplifier, LRCLK GPIO2, BCLK GPIO42, DOUT GPIO41 |

See the [manufacturer specification](https://www.guition.com/icms/upload/fb081940d6fc11f09850077a33e1404f/FTPData/UEditor/file/2026121/1768961095054/JC3248W535%20Specifications-EN.pdf) and [hardware.md](docs/hardware.md) for the complete LCD signal mapping. Other variants with a similar case may have different wiring; this firmware is not a universal ESP32-S3 display image. TF/SD storage and Ethernet are not implemented.

## Quick start

1. Install Python and ESPHome 2026.11.2 (ESP-IDF; the tested version), then clone this repository.
2. Generate private, per-install credentials in the repository root:

   ```sh
   python3 tools/init_secrets.py
   esphome config facet-panel.yaml
   esphome compile facet-panel.yaml
   ```

   For a virtual environment: `python3 -m venv .venv`, activate it, then `pip install -r requirements-dev.txt`. The generated YAML, compact font and image assets are already included; no generator is required for a normal build. See [secrets.example.yaml](secrets.example.yaml) for the expected keys.
3. Connect the board over USB, select the correct serial device and run `esphome run facet-panel.yaml`. Back up the original firmware first if needed. Do not flash an unrelated board. Configure Wi-Fi using Improv, DPP (compatible client) or the device's own setup AP; the AP QR uses your generated credentials.
4. In Home Assistant, add the discovered ESPHome device (or enter its mDNS hostname), supply the Native API encryption key from your local secrets and grant permission for the device to call Home Assistant actions. Use the ESPHome configuration wizard to bind weather/environment entities where available.
5. Install [FACET Manager](https://github.com/HerbertHe/ha-facet-panel) for configurable room/device selection, scenes, HAIR buttons, weather context and notifications, or use the legacy package below. Do not enable both catalog sources.
6. For subsequent OTA updates, retain the same private secrets and device identity, then run `esphome upload facet-panel.yaml --device <your-device>.local`. Never use the example credentials or share a compiled firmware containing real keys/passwords.

### Home Assistant companion

The paired [ha-facet-panel](https://github.com/HerbertHe/ha-facet-panel) project is a HACS integration and admin management panel. Firmware renders a curated HA catalog over encrypted Native API; Manager owns configuration and notification routing. Use firmware **0.2.0-beta.6** with a Manager version supporting catalog protocol v2. See the [shared protocol and migration notes](docs/manager-protocol.md). The beta is compatible with the previous YAML companion before the first successful v2 snapshot, but configure only one active source. No new Docker service, private credentials or SD card is needed.

The included [package](home-assistant/facet_rooms.yaml) discovers entities by HA areas and sends a read-only catalog snapshot to the panel. In HA Developer Tools → Actions, locate an action such as `esphome.facet_panel_abcdef_catalog_begin`. Edit the package's `panel_prefix` to `facet_panel_abcdef` (your own actual prefix; omit `esphome.` and `_catalog_begin`). Copy the file into your HA packages directory and enable packages if not already enabled:

```yaml
homeassistant:
  packages: !include_dir_named packages
```

Validate HA configuration before reloading automations/restarting HA. For multiple units, create one package per panel with a distinct automation ID/alias and prefix. The package syncs on HA startup, periodically and when the panel requests it; syncing does not issue appliance commands. It recognizes HAIR when installed and selects QWeather Pro weather/warning entities if present. Customize the weather selection in the package for installations with multiple locations. Remove or customize optional integrations as needed. Home Assistant remains the authority for entity states and permissions.

### Customization

Edit `substitutions` in `facet-panel.yaml` for device name, friendly name, 3D panel URL and timezone. The display is Chinese-first; other languages may require additional glyphs and translation. Change the default HA discovery fallback in `facet_discovery.h` / `facet_ui.h` if your installation uses another hostname. Automatic mDNS service discovery works independently of that fallback.

## Development

- `facet-panel.yaml`: generated ESPHome device configuration.
- `facet_ui.h`: LVGL pages, gestures, capability-based controls, forecast chart and warning layout.
- `components/facet_lcd/`: board-specific LCD component; ESP-IDF AXS15231B component 2.0.2.
- `facet_compact_font*.h`, `assets/font/body_font.json`: FCF1 font format, decoder, cached LVGL integration and glyph manifest.
- `generate.py`, `reference-v016.yaml`, `design/`: inputs for regenerating YAML and icons. From repository root run `python generate.py` with Cairo and the Python dev requirements installed; then `python tools/build_compact_font.py` to regenerate the packed font. Review generated changes and reapply local substitutions before compiling.

```sh
python tests/render_assets_check.py
python tests/alert_font_check.py
python tests/font_optimization_check.py
c++ -std=c++17 tests/lunar_test.cpp -o /tmp/facet-lunar-test && /tmp/facet-lunar-test
c++ -std=c++17 tests/catalog_test.cpp -o /tmp/facet-catalog-test && /tmp/facet-catalog-test
c++ -std=c++17 tests/notice_test.cpp -o /tmp/facet-notice-test && /tmp/facet-notice-test
```

### Performance

The 0.2.0 beta reduces redundant full catalog requests, suppresses no-change rebuilds, updates clock and scrolled content incrementally, and coalesces LVGL dirty rectangles before transmitting a full frame required by the LCD. The firmware records actual render and transfer measurements (`facet_perf`, `facet_lcd`) for hardware profiling; frame-rate/latency gains must be measured on a physical board. Catalog v2 transactions are validated before replacement, and feedback distinguishes sent, confirmed HA state, and unconfirmed results. Beta.2 allows curated scenes and buttons that HA reports as `unknown` before first use, without allowing unknown stateful or unavailable devices. Beta.5 places only a bell in the reserved upper-right area of the family header (not Home); the family menu keeps its full-width settings tile. The three independently selected indoor sensor readings from Manager take precedence over legacy wizard subscriptions, including explicit unavailable values. Beta.6 provides a newest-first, vertically scrolling notification list with separate detail and play targets. Playback controls appear only when TTS is available; each item has its own request feedback, correlated by request ID, without claiming physical playback. This beta is not yet a 1.0 release.

On the original board, the 0.1.22 implementation occupied about 4.01 MB of the 8.13 MB app partition (49.4%). The 7,592-glyph body font is stored in a 1.14 MB indexed block-DEFLATE stream; decoded glyphs are cached in PSRAM. The target boot test verified a representative 12-glyph sample with zero decoder errors. The sanitized public configuration was independently built successfully with ESPHome 2026.11.2 (4,012,935 bytes app Flash, 49.4%; 53.1% static RAM). Local builds may vary. Screen appearance, physical appliance response and all board variants are not claimed to be verified.

## License

Project source: GPL-3.0-only. Font files/derived font data and icons retain their respective upstream licenses; see [THIRD_PARTY.md](THIRD_PARTY.md). This is an independent community project, not affiliated with Home Assistant, ESPHome, the board manufacturer or Microsoft.
