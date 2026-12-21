# Oomi prototype wiring

This map is for the ESP32-C3-DevKitM-1, Probots SCD41 breakout, and Waveshare
2.9-inch black/white module (MPN 12956).

## SCD41 to ESP32-C3

| SCD41 | ESP32-C3 | Note |
|---|---|---|
| VCC | 3V3 | Do not use 5 V for this prototype |
| GND | GND | Common ground |
| SDA | GPIO0 | I2C data |
| SCL | GPIO1 | I2C clock |

## Waveshare e-paper to ESP32-C3

| E-paper | ESP32-C3 | Note |
|---|---|---|
| VCC | 3V3 | Matches the ESP32-C3 logic level; USB powers the dev board |
| GND | GND | Common ground |
| DIN | GPIO7 | SPI MOSI |
| CLK | GPIO6 | SPI clock |
| CS | GPIO10 | Chip select |
| DC | GPIO5 | Data/command |
| RST | GPIO4 | Display reset |
| BUSY | GPIO3 | Display busy output |

GPIO8 and GPIO9 are left unwired. GPIO9 is used by the board's BOOT button
for Wi-Fi updates. GPIO20 and GPIO21 remain available for the
onboard USB-to-UART bridge and serial logging. GPIO2 is used only for the
optional candle wiring below.

## Optional birthday candles

Unplug USB before wiring. The long LED leg is the anode (+); the short leg
is the cathode (−). Use a separate 470 Ω series resistor for each LED.

| Candle | Connections |
|---|---|
| HAPPY | GPIO18 → 470 Ω → long leg; short leg → GND |
| BIRTHDAY | GPIO19 → 470 Ω → long leg; short leg → GND |
| BABY! | 3V3 → 470 Ω → long leg; short leg → GPIO2 |

Also connect a separate **10 kΩ resistor from GPIO2 to 3V3** to keep the boot
strapping pin high at reset. Candle 3 is deliberately wired differently: it
lights when GPIO2 goes low. Never connect these candles to 5V. Keep using the
board's Micro-USB port; GPIO18/19 are otherwise the chip's native USB pins.
The SCD41 can stay disconnected for this demo.

## First power-on order

1. Inspect the display glass and flex cable before applying power.
2. Connect all grounds first.
3. Connect the SCD41 to 3V3.
4. Connect the Waveshare module to 3V3 and the six signal wires above.
5. Connect the Micro-USB data cable to the ESP32-C3.
6. Open the serial monitor at 115200 baud.
7. Flash once, then verify the display and sensor independently before
   enabling Wi-Fi.
