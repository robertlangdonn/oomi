# Oomi

Oomi is an e-paper room monitor that doubles as a handwritten postcard. It's a working breadboard prototype.

## Features

- **Handwritten postcards.** Draw on your phone and watch Oomi replay your strokes.
- **One-tap Wi-Fi updates.** Oomi downloads and verifies signed firmware from a [configured release feed](docs/ONE-TAP-OTA.md).
- **Room readings.** CO₂, temperature, and humidity, with up to seven days of local history, window markers, and CSV export.
- **QR Wi-Fi setup.** Scan the display and pick your network. No app or account.

## Handwriting replay

| Before: full refresh | After: handwriting replay |
| --- | --- |
| <img src="docs/screenshots/postcard-before-color.gif" alt="Oomi flashes, then displays Love You all at once" width="380"> | <img src="docs/screenshots/postcard-replay-color.gif" alt="Oomi traces hello, then adds a heart without redrawing hello" width="380"> |

*Hand courtesy: my cute wife.*

**Add to Oomi** keeps the original note on screen and replays only the new strokes.

## One-tap OTA demo

![Mobile Settings: Install update, download, reboot, then Updated to release 12](docs/screenshots/one-tap-ota.gif)

## Mobile screens

| Room | Postcard | Settings |
| --- | --- | --- |
| <img src="docs/screenshots/room-mobile.png" alt="Room dashboard and history charts on mobile" width="250"> | <img src="docs/screenshots/postcard-mobile.png" alt="Handwritten note and heart on the postcard canvas" width="250"> | <img src="docs/screenshots/settings-mobile.png" alt="Room name, Wi-Fi, and firmware settings" width="250"> |

[Stats for nerds](docs/screenshots/room-stats-mobile.png) · [Try it without hardware](#preview-without-hardware)

## Hardware and setup

ESP32-C3-DevKitM-1, SCD41 breakout, Waveshare 2.9-inch monochrome e-paper (V2), breadboard, jumpers, and a Micro-USB data cable.

1. Follow the [wiring guide](docs/WIRING.md) with USB unplugged.
2. Plug the board into your computer. With PlatformIO installed, run `pio run -t upload`, then `pio device monitor`.
3. Scan the setup QR and join your 2.4 GHz Wi-Fi. Switch your phone back to that network and open `http://oomi.local/air` or the IP shown on the display.

| Scan the e-paper | Choose Wi-Fi on your phone |
| --- | --- |
| <img src="docs/screenshots/wifi-setup-epaper.png" alt="E-paper setup screen mockup with a sample QR code" width="296"> | <img src="docs/screenshots/wifi-setup-mobile.png" alt="Mobile Wi-Fi setup portal with network and password fields" width="250"> |

Use Oomi on a trusted LAN. The dashboard has no login, and Oomi is not a safety alarm.

<img src="docs/photos/breadboard.jpg" alt="Oomi breadboard prototype showing a CO₂ reading on e-paper" width="420">

## Preview without hardware

Run `python3 tools/preview_dashboard.py` and open [localhost:8765/air](http://127.0.0.1:8765/air).

## Development

- `pio run` — build firmware
- `node --test test/*.mjs` — test the web UI logic

## Next

A USB starter image, a vented enclosure, and longer local history.
