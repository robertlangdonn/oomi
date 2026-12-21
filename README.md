# Oomi

**Working prototype · ESP32-C3 · e-paper · local Wi-Fi**

Oomi is a local-first room monitor. It shows CO₂, temperature, and relative
humidity on e-paper, keeps a short history you can explore from your phone,
and doubles as a handwritten postcard display.

## What makes it Oomi

- **One-tap, signed OTA over Wi-Fi.** Tap **Install update** on your phone;
  Oomi fetches and verifies the firmware itself. No USB, BOOT button, code,
  or file picker. Tested on the prototype with a local HTTPS feed while
  powered by a phone charger. [Set up a release feed](docs/ONE-TAP-OTA.md).
- **Handwriting that replays on e-paper.** Draw a note on your phone and
  watch it appear in stroke order. Add to a delivered note and only the
  new strokes replay. [See Postcard](#handwritten-postcards).
- **A room dashboard, without a cloud backend.** Live CO₂, temperature,
  and humidity, seven days of on-device history, synchronized chart
  inspection, manual window markers, and CSV export.
- **QR Wi-Fi setup.** Scan the e-paper, choose your network, and open
  Room in the browser. No app or account.

[Build one](#build-one) · [Try the UI without hardware](#try-the-ui-without-hardware) · [Roadmap](#roadmap)

<img src="docs/screenshots/room-mobile.png" alt="Oomi mobile dashboard with CO₂, temperature, and humidity charts filled with sample data" width="360">

*Room on mobile, with sample readings and **Stats for nerds** open.*

The SCD41 measures CO₂, temperature, and relative humidity, not smoke, carbon
monoxide, or AQI. Oomi is a hobby instrument, not a safety alarm. The local
dashboard has no login; keep it on a trusted network.

## Handwritten postcards

Open **Postcard**, draw a note with your finger, and tap **Send to Oomi**.
The browser turns your strokes into five monochrome frames so the note
appears in the order you drew it. Add a doodle afterward and **Add to Oomi**
replays just the new strokes. Typed text works too. On **Room**, tap
**Show room readings** when you’re ready to take the postcard off the display.
The sensor keeps logging while the postcard is displayed.

## Over-the-air updates

**Check → install → reconnect.** Settings shows the installed release, offers
**Retry download** if the transfer is interrupted, and checks the installed
version after Oomi reboots before confirming success. A fresh source build
does not include a configured feed or signing key; the
[update guide](docs/ONE-TAP-OTA.md) explains how to set them up locally.

## Mobile previews

| Postcard | Settings |
| --- | --- |
| <img src="docs/screenshots/postcard-mobile.png" alt="Oomi Postcard canvas with a handwritten Stay Cozy note and a heart" width="320"> | <img src="docs/screenshots/settings-mobile.png" alt="Oomi Settings with room name, connected Wi-Fi, and firmware controls" width="320"> |
| Sample drawing on the actual postcard canvas. | Sample room, Wi-Fi, and release status. |

## Build one

![Oomi on a breadboard, showing a CO₂ reading on its e-paper display](docs/photos/breadboard.jpg)

You’ll need an **ESP32-C3-DevKitM-1**, an **SCD41 breakout**, a **Waveshare
2.9-inch monochrome e-paper module (V2, 296×128)**, a breadboard, jumpers, and
a Micro-USB data cable. Follow the [pin-by-pin wiring guide](docs/WIRING.md)
with USB unplugged. LEDs are optional.

With PlatformIO installed, run from the repository root:

```sh
pio run
pio run -t upload
pio device monitor
```

On first boot, scan the setup QR on the e-paper, join Oomi’s temporary Wi-Fi,
and choose your 2.4 GHz network. Once connected, switch your phone back to
your home Wi-Fi and open `http://oomi.local/air`. If that name doesn’t resolve,
use the address shown on the display or in the serial monitor.

The firmware serves HTML, CSS, and JavaScript directly from the board. The
core monitor works without an account or cloud backend. The
[update guide](docs/ONE-TAP-OTA.md) describes the optional signed update setup.

## Try the UI without hardware

Run `python3 tools/preview_dashboard.py` and open
`http://127.0.0.1:8765/air`. Room, Postcard, and Settings use the same
pages embedded in the firmware, with sample API responses in place of the
board. You can draw on the canvas, but the preview does not send postcards,
save settings, or install firmware.

## Development checks

Run `node --test test/*.mjs` for the browser logic tests and `pio run`
for a firmware build. See [wiring](docs/WIRING.md) for the hardware and
[firmware updates](docs/ONE-TAP-OTA.md) for the optional local feed.

## Roadmap

- A clean USB starter image, tested on a blank board before it goes into Releases.
- A vented enclosure and a side-by-side check of sensor placement and heat bias.
- First-run Wi-Fi testing across phones and a verified failed-update recovery test.
- Longer-term history without requiring a cloud account.
