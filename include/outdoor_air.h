#pragma once

#include <cstdint>

#include "oomi_model.h"

namespace oomi {

constexpr std::uint32_t kOutdoorAirPollSeconds = 60U * 60U;
constexpr std::uint32_t kOutdoorAirMaxAgeSeconds = 3U * 60U * 60U;

struct OutdoorAirSample {
  bool valid = false;
  std::uint16_t usAqi = 0;
  float pm25UgM3 = 0.0F;
  std::uint32_t sourceEpoch = 0;
  std::uint32_t fetchedEpoch = 0;
};

bool outdoorAirIsFresh(const OutdoorAirSample& sample, std::uint32_t nowEpoch);
void applyOutdoorAir(Reading& reading, const OutdoorAirSample& sample,
                     std::uint32_t nowEpoch,
                     const Thresholds& thresholds = Thresholds{});

class OpenMeteoAirQualityProvider {
 public:
  OpenMeteoAirQualityProvider(double latitude, double longitude)
      : latitude_(latitude), longitude_(longitude) {}

  // Requires working Wi-Fi and a system clock already synchronized over NTP.
  // On failure, output is left unchanged so a still-fresh last sample may be
  // used. Call outdoorAirIsFresh before allowing it to affect advice.
  bool fetch(OutdoorAirSample& output, std::uint32_t nowEpoch) const;

 private:
  double latitude_;
  double longitude_;
};

}  // namespace oomi
