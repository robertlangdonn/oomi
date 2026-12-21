#include "oomi_model.h"
#include "outdoor_air.h"

#include <cassert>
#include <iostream>

using oomi::Action;
using oomi::OutsideStatus;
using oomi::Reading;

int main() {
  Reading reading{};
  reading.co2Ppm = 824;
  reading.outside = OutsideStatus::kClear;
  reading.outsideAqi = 32;
  reading.outsideDataFresh = true;
  assert(oomi::recommend(reading).action == Action::kGood);

  reading.co2Ppm = 1326;
  reading.outsideAqi = 28;
  assert(oomi::recommend(reading).action == Action::kOpenWindow);

  reading.co2Ppm = 1184;
  reading.outside = OutsideStatus::kUnhealthy;
  reading.outsideAqi = 168;
  assert(oomi::recommend(reading).action == Action::kKeepClosed);

  reading.co2Ppm = 905;
  reading.outside = OutsideStatus::kUnavailable;
  reading.outsideDataFresh = false;
  assert(oomi::recommend(reading).action == Action::kIndoorOnly);

  reading.co2Ppm = 1600;
  assert(oomi::recommend(reading).action == Action::kVentilateSafely);

  reading.outside = OutsideStatus::kUnhealthy;
  reading.outsideAqi = 180;
  reading.outsideDataFresh = true;
  assert(oomi::recommend(reading).action == Action::kVentilateSafely);

  constexpr std::uint32_t now = 1'800'000'000U;
  oomi::OutdoorAirSample sample{true, 100, 34.0F, now - 60U, now - 30U};
  assert(oomi::outdoorAirIsFresh(sample, now));
  oomi::applyOutdoorAir(reading, sample, now);
  assert(reading.outside == OutsideStatus::kClear);
  assert(reading.outsideDataFresh);

  sample.usAqi = 101;
  oomi::applyOutdoorAir(reading, sample, now);
  assert(reading.outside == OutsideStatus::kUnhealthy);

  sample.sourceEpoch = now - oomi::kOutdoorAirMaxAgeSeconds - 1U;
  assert(!oomi::outdoorAirIsFresh(sample, now));
  oomi::applyOutdoorAir(reading, sample, now);
  assert(reading.outside == OutsideStatus::kUnavailable);
  assert(!reading.outsideDataFresh);

  sample = {true, 42, 8.0F, now + oomi::kOutdoorAirPollSeconds + 1U, now};
  assert(!oomi::outdoorAirIsFresh(sample, now));

  std::cout << "recommendation tests passed\n";
  return 0;
}
