#include "air_history.h"

#include <cmath>

namespace oomi {

void AirAccumulator::add(std::uint32_t now, std::uint16_t co2,
                         float temperature, float humidity, std::int16_t outdoorAqi) {
  if (now < kValidEpoch) return;
  const auto minute = now - now % 60;
  if (count_ && minute != minute_) return;  // Caller drains closed buckets first.
  minute_ = minute;
  co2Sum_ += co2;
  if (co2 > peak_) peak_ = co2;
  temperatureSum_ += temperature;
  humiditySum_ += humidity;
  outdoorAqi_ = outdoorAqi;
  ++count_;
}

bool AirAccumulator::takeClosed(std::uint32_t now, AirMinute& out) {
  if (!count_ || now < kValidEpoch) return false;
  if (now < minute_) {  // Clock corrected backward; do not misdate a bucket.
    *this = {};
    return false;
  }
  if (now - minute_ < 60) return false;
  out = {minute_, static_cast<std::uint16_t>((co2Sum_ + count_ / 2) / count_),
         peak_, static_cast<std::int16_t>(std::lround(temperatureSum_ * 10 / count_)),
         static_cast<std::uint16_t>(std::lround(humiditySum_ * 10 / count_)), count_,
         outdoorAqi_};
  *this = {};
  return true;
}

}  // namespace oomi
