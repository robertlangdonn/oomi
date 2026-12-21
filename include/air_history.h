#pragma once

#include <cstdint>

namespace oomi {

constexpr std::uint32_t kHistorySeconds = 7 * 86400;
constexpr std::uint32_t kValidEpoch = 1600000000;

struct AirMinute {
  std::uint32_t timestamp = 0;
  std::uint16_t co2 = 0, peak = 0;
  std::int16_t temperature10 = 0;
  std::uint16_t humidity10 = 0, count = 0;
  std::int16_t outdoorAqi = -1;
};

// Zero count is reserved for a window-opened event.
class AirAccumulator {
 public:
  void add(std::uint32_t now, std::uint16_t co2, float temperature, float humidity,
           std::int16_t outdoorAqi = -1);
  bool takeClosed(std::uint32_t now, AirMinute& out);

 private:
  std::uint32_t minute_ = 0;
  std::uint32_t co2Sum_ = 0;
  float temperatureSum_ = 0, humiditySum_ = 0;
  std::uint16_t peak_ = 0, count_ = 0;
  std::int16_t outdoorAqi_ = -1;
};

}  // namespace oomi
