# Oomi

**Working prototype · ESP32-C3 · e-paper · local Wi-Fi**

Oomi is a local-first room monitor. It shows CO₂, temperature, and relative
humidity on e-paper, keeps a short history you can explore from your phone,
and doubles as a handwritten postcard display.

<img src="docs/screenshots/room-mobile.png" alt="Oomi mobile dashboard with CO₂, temperature, and humidity charts filled with sample data" width="360">

*Dashboard preview with sample data.*

## What works

- **Room:** live readings on e-paper and in the browser, seven-day rolling
  history, CSV export, and manual window-open/closed markers.
- **Postcard:** draw on your phone and replay the strokes on the display.
  The postcard stays until you choose **Show room readings**; the sensor
  keeps logging in the background.
- **Settings:** room name, connected Wi-Fi, and firmware updates. The prototype
  has pulled a signed update directly from a local HTTPS feed while powered by
  a phone charger. A fresh source build does not include a configured feed or
  signing key.

The SCD41 measures CO₂, temperature, and relative humidity, not smoke, carbon
monoxide, or AQI. Oomi is a hobby instrument, not a safety alarm. The local
dashboard has no login; keep it on a trusted network.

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

## Build photos

| First live readings | Phone update test |
| --- | --- |
| ![Early Oomi build with sensor and e-paper on a workbench](docs/photos/first-readings.jpg) | ![Early Oomi update page on a phone after a local update](docs/photos/phone-update.jpg) |

## Next

- A clean USB starter image, tested on a blank board before it goes into Releases.
- A vented enclosure and a side-by-side check of sensor placement and heat bias.
- First-run Wi-Fi testing across phones and a verified failed-update recovery test.
- Longer-term history without requiring a cloud account.

