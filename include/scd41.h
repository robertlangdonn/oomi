#pragma once

#include <Arduino.h>
#include <Wire.h>

#include <cstddef>
#include <cstdint>

namespace oomi {

class Scd41 {
 public:
  explicit Scd41(TwoWire& wire) : wire_(wire) {}

  bool begin();
  bool dataReady();
  bool read(std::uint16_t& co2Ppm, float& temperatureC, float& humidityRh);

 private:
  static constexpr std::uint8_t kAddress = 0x62;

  bool command(std::uint16_t value);
  bool readWords(std::uint16_t commandValue, std::uint16_t* words,
                 std::size_t wordCount, std::uint16_t waitMs);
  static std::uint8_t crc(const std::uint8_t* bytes, std::size_t length);

  TwoWire& wire_;
};

}  // namespace oomi
