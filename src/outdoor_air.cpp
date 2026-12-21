#include "outdoor_air.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

#include <cmath>
#include <cstdio>

#include "isrg_root_x1.h"

namespace oomi {

bool OpenMeteoAirQualityProvider::fetch(OutdoorAirSample& output,
                                        std::uint32_t nowEpoch) const {
  if (nowEpoch < 1'600'000'000U || latitude_ < -90.0 || latitude_ > 90.0 ||
      longitude_ < -180.0 || longitude_ > 180.0) {
    return false;
  }

  char url[256] = {};
  std::snprintf(
      url, sizeof(url),
      "https://air-quality-api.open-meteo.com/v1/air-quality?latitude=%.5f&longitude=%.5f&current=us_aqi,pm2_5&timeformat=unixtime&timezone=GMT",
      latitude_, longitude_);

  WiFiClientSecure client;
  client.setCACert(kIsrgRootX1);

  HTTPClient http;
  http.setConnectTimeout(10'000);
  http.setTimeout(10'000);
  if (!http.begin(client, url)) {
    return false;
  }

  const int status = http.GET();
  if (status != HTTP_CODE_OK) {
    http.end();
    return false;
  }

  JsonDocument document;
  const DeserializationError error = deserializeJson(document, http.getStream());
  if (error) {
    http.end();
    return false;
  }

  JsonVariant current = document["current"];
  if (current.isNull() || !current["time"].is<std::uint32_t>() ||
      !current["us_aqi"].is<float>() || !current["pm2_5"].is<float>()) {
    http.end();
    return false;
  }

  const float aqi = current["us_aqi"].as<float>();
  const float pm25 = current["pm2_5"].as<float>();
  const std::uint32_t sourceEpoch = current["time"].as<std::uint32_t>();
  if (!std::isfinite(aqi) || !std::isfinite(pm25) || aqi < 0.0F ||
      aqi > 500.0F || pm25 < 0.0F || pm25 > 2000.0F || sourceEpoch == 0) {
    http.end();
    return false;
  }

  OutdoorAirSample candidate;
  candidate.valid = true;
  candidate.usAqi = static_cast<std::uint16_t>(std::lround(aqi));
  candidate.pm25UgM3 = pm25;
  candidate.sourceEpoch = sourceEpoch;
  candidate.fetchedEpoch = nowEpoch;
  http.end();

  if (!outdoorAirIsFresh(candidate, nowEpoch)) {
    return false;
  }
  output = candidate;
  return true;
}

}  // namespace oomi
