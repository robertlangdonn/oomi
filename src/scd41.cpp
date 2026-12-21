#include "scd41.h"

namespace oomi {

bool Scd41::begin() {
  // Stop any periodic mode left active across a soft reset, then restart it.
  command(0x3F86);
  delay(500);
  return command(0x21B1);
}

bool Scd41::dataReady() {
  std::uint16_t status = 0;
  return readWords(0xE4B8, &status, 1, 1) && (status & 0x07FFU) != 0;
}

bool Scd41::read(std::uint16_t& co2Ppm, float& temperatureC,
                 float& humidityRh) {
  std::uint16_t words[3] = {};
  if (!readWords(0xEC05, words, 3, 1)) {
    return false;
  }

  co2Ppm = words[0];
  temperatureC = -45.0F + 175.0F * static_cast<float>(words[1]) / 65535.0F;
  humidityRh = 100.0F * static_cast<float>(words[2]) / 65535.0F;
  return co2Ppm != 0;
}

bool Scd41::command(std::uint16_t value) {
  wire_.beginTransmission(kAddress);
  wire_.write(static_cast<std::uint8_t>(value >> 8));
  wire_.write(static_cast<std::uint8_t>(value & 0xFF));
  return wire_.endTransmission() == 0;
}

bool Scd41::readWords(std::uint16_t commandValue, std::uint16_t* words,
                      std::size_t wordCount, std::uint16_t waitMs) {
  if (!command(commandValue)) {
    return false;
  }
  delay(waitMs);

  const std::size_t byteCount = wordCount * 3;
  if (wire_.requestFrom(kAddress, static_cast<std::uint8_t>(byteCount)) !=
      byteCount) {
    return false;
  }

  for (std::size_t index = 0; index < wordCount; ++index) {
    std::uint8_t bytes[2] = {static_cast<std::uint8_t>(wire_.read()),
                             static_cast<std::uint8_t>(wire_.read())};
    const std::uint8_t receivedCrc = wire_.read();
    if (crc(bytes, 2) != receivedCrc) {
      return false;
    }
    words[index] = (static_cast<std::uint16_t>(bytes[0]) << 8) | bytes[1];
  }
  return true;
}

std::uint8_t Scd41::crc(const std::uint8_t* bytes, std::size_t length) {
  std::uint8_t value = 0xFF;
  for (std::size_t index = 0; index < length; ++index) {
    value ^= bytes[index];
    for (std::uint8_t bit = 0; bit < 8; ++bit) {
      value = (value & 0x80U) ? static_cast<std::uint8_t>((value << 1) ^ 0x31U)
                              : static_cast<std::uint8_t>(value << 1);
    }
  }
  return value;
}

}  // namespace oomi
