#include "outdoor_air.h"

namespace oomi {

bool outdoorAirIsFresh(const OutdoorAirSample& sample,
                       std::uint32_t nowEpoch) {
  if (!sample.valid || nowEpoch < 1'600'000'000U || sample.sourceEpoch == 0 ||
      sample.fetchedEpoch == 0) {
    return false;
  }

  // Permit a source timestamp up to one polling interval ahead because model
  // products can report the start/end of the current forecast interval.
  if (sample.sourceEpoch > nowEpoch + kOutdoorAirPollSeconds) {
    return false;
  }

  const std::uint32_t sourceAge =
      sample.sourceEpoch > nowEpoch ? 0U : nowEpoch - sample.sourceEpoch;
  const std::uint32_t fetchAge =
      sample.fetchedEpoch > nowEpoch ? 0U : nowEpoch - sample.fetchedEpoch;
  return sourceAge <= kOutdoorAirMaxAgeSeconds &&
         fetchAge <= kOutdoorAirMaxAgeSeconds;
}

void applyOutdoorAir(Reading& reading, const OutdoorAirSample& sample,
                     std::uint32_t nowEpoch, const Thresholds& thresholds) {
  if (!outdoorAirIsFresh(sample, nowEpoch)) {
    reading.outside = OutsideStatus::kUnavailable;
    reading.outsideAqi = 0;
    reading.outsideDataFresh = false;
    return;
  }

  reading.outsideAqi = sample.usAqi;
  reading.outside = sample.usAqi >= thresholds.unhealthyOutsideAqi
                        ? OutsideStatus::kUnhealthy
                        : OutsideStatus::kClear;
  reading.outsideDataFresh = true;
}

}  // namespace oomi
