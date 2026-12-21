#pragma once

#include <cstdint>

namespace oomi {

enum class Trend : std::uint8_t {
  kFalling,
  kSteady,
  kRising,
};

enum class OutsideStatus : std::uint8_t {
  kUnavailable,
  kClear,
  kUnhealthy,
};

enum class Action : std::uint8_t {
  kGood,
  kOpenWindow,
  kKeepClosed,
  kIndoorOnly,
  kVentilateSafely,
};

struct Reading {
  std::uint16_t co2Ppm = 0;
  float temperatureC = 0.0F;
  float humidityRh = 0.0F;
  Trend trend = Trend::kSteady;
  OutsideStatus outside = OutsideStatus::kUnavailable;
  std::uint16_t outsideAqi = 0;
  bool outsideDataFresh = false;
};

struct Recommendation {
  Action action = Action::kIndoorOnly;
  const char* headline = "CO2 IS OKAY";
  const char* nextStep = "Outside status unavailable";
  const char* explanation = "Can't advise on windows";
  std::uint8_t revisitMinutes = 0;
};

// Product thresholds are deliberately centralized. These are prototype UX
// thresholds, not medical or regulatory exposure limits.
struct Thresholds {
  std::uint16_t openWindowPpm = 1000;
  std::uint16_t urgentCo2Ppm = 1500;
  std::uint16_t unhealthyOutsideAqi = 101;
};

enum class Co2Band : std::uint8_t { kLow, kElevated, kHigh };

constexpr Co2Band displayCo2Band(std::uint16_t ppm,
                                 const Thresholds& thresholds = Thresholds{}) {
  return ppm >= thresholds.urgentCo2Ppm ? Co2Band::kHigh
       : ppm >= thresholds.openWindowPpm ? Co2Band::kElevated : Co2Band::kLow;
}

Recommendation recommend(const Reading& reading,
                         const Thresholds& thresholds = Thresholds{});

}  // namespace oomi
