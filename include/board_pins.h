#pragma once

#include <Arduino.h>

namespace oomi::pins {

// ESP32-C3-DevKitM-1 prototype wiring. GPIO20/21 remain free for serial logging.
constexpr gpio_num_t kI2cSda = GPIO_NUM_0;
constexpr gpio_num_t kI2cScl = GPIO_NUM_1;

constexpr gpio_num_t kEpaperBusy = GPIO_NUM_3;
constexpr gpio_num_t kEpaperReset = GPIO_NUM_4;
constexpr gpio_num_t kEpaperDc = GPIO_NUM_5;
constexpr gpio_num_t kEpaperClock = GPIO_NUM_6;
constexpr gpio_num_t kEpaperData = GPIO_NUM_7;
constexpr gpio_num_t kEpaperCs = GPIO_NUM_10;

// GPIO18/19 are available when using the onboard USB-to-UART bridge.
// GPIO2 is a strapping pin: wire candle 3 active-low with a 3V3 pull-up.
constexpr gpio_num_t kCandleHappy = GPIO_NUM_18;
constexpr gpio_num_t kCandleBirthday = GPIO_NUM_19;
constexpr gpio_num_t kCandleBaby = GPIO_NUM_2;

}  // namespace oomi::pins
