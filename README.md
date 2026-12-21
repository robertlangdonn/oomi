# Oomi

Oomi is a breadboard prototype that measures CO₂, temperature, and humidity and displays them on e-paper. It doubles as a postcard you can write from your phone.

## Features

- **Signed Wi-Fi updates.** Tap **Install update** on your phone. Oomi downloads and verifies the firmware itself. [Release feed setup](docs/ONE-TAP-OTA.md).
- **Handwritten postcards.** Draw on your phone and watch the strokes replay on e-paper. Add to a sent note and only the new strokes replay.
- **Local readings and history.** Live readings, seven days of charts, window markers, and CSV export. No account or cloud backend.
- **QR Wi-Fi setup.** Scan the code on the display and choose your network.

## Handwriting replay

| Before: full refresh | After: handwriting replay |
| --- | --- |
| <img src="docs/screenshots/postcard-before-hardware.gif" alt="Oomi flashes, then displays Love You all at once" width="380"> | <img src="docs/screenshots/postcard-replay-hardware.gif" alt="Oomi traces hello, then adds a heart without redrawing hello" width="380"> |

*Both clips show the breadboard prototype in action.*

Postcard records the order you draw in and sends five monochrome frames for Oomi to replay. **Add to Oomi** leaves the existing note in place and replays only the new strokes.

## One-tap OTA

![Mobile Settings: Install update, download, reboot, then Updated to release 12](docs/screenshots/one-tap-ota.gif)

*Demo of the actual Settings UI with a simulated reboot. No hardware was connected.*

## Mobile screens

| Room | Postcard | Settings |
| --- | --- | --- |
| <img src="docs/screenshots/room-mobile.png" alt="Room dashboard and history charts on mobile" width="250"> | <img src="docs/screenshots/postcard-mobile.png" alt="Handwritten note and heart on the postcard canvas" width="250"> | <img src="docs/screenshots/settings-mobile.png" alt="Room name, Wi-Fi, and firmware settings" width="250"> |

*Screenshots use sample data.*

[See Stats for nerds expanded](docs/screenshots/room-stats-mobile.png) for sample age, uptime, memory, clock sync, and storage.

## Hardware and setup

ESP32-C3-DevKitM-1, SCD41 breakout, Waveshare 2.9-inch monochrome e-paper (V2), breadboard, jumpers, and a Micro-USB data cable.

1. Follow the [wiring guide](docs/WIRING.md) with USB unplugged.
2. Plug the board into your computer. With PlatformIO installed, run `pio run -t upload`, then `pio device monitor`.
3. Scan the setup QR and join your 2.4 GHz Wi-Fi. Switch your phone back to that network and open `http://oomi.local/air` or the IP shown on the display.

| Scan the e-paper | Choose Wi-Fi on your phone |
| --- | --- |
| <img src="docs/screenshots/wifi-setup-epaper.png" alt="E-paper setup screen mockup with a sample QR code" width="296"> | <img src="docs/screenshots/wifi-setup-mobile.png" alt="Mobile Wi-Fi setup portal with network and password fields" width="250"> |

*The QR is an example. Scan the one on your own Oomi.*

Use Oomi on a trusted LAN. The dashboard has no login, and Oomi is not a safety alarm.

<img src="docs/photos/breadboard.jpg" alt="Oomi breadboard prototype showing a CO₂ reading on e-paper" width="420">

## Preview without hardware

Run `python3 tools/preview_dashboard.py` and open [localhost:8765/air](http://127.0.0.1:8765/air). You can explore the UI and draw a postcard; nothing is sent to a device.

## Development

- `pio run` — build firmware
- `node --test test/*.mjs` — test the web UI logic

The source build ships without Wi-Fi credentials, a release feed, or signing keys.

## Next

- A USB starter image tested on a blank board.
- A vented enclosure that keeps the sensor away from board heat.
- More phone setup testing and a deliberate rollback test.
- Longer local history.
