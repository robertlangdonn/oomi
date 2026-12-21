#include <Arduino.h>
#include <GxEPD2_BW.h>
#include <SPI.h>
#include <Wire.h>
#include <WiFi.h>
#include <esp_system.h>

#include <ctime>

#include "board_pins.h"
#include "outdoor_air.h"
#include "oomi_model.h"
#include "oomi_renderer.h"
#include "postcard_server.h"
#include "release_updater.h"
#include "scd41.h"
#include "wifi_setup.h"

#if __has_include("oomi_release_config.h")
#include "oomi_release_config.h"
#endif

#if __has_include("oomi_config.h")
#include "oomi_config.h"
#define OOMI_HAS_WIFI_CONFIG 1
#else
#define OOMI_HAS_WIFI_CONFIG 0
#endif

#if OOMI_HAS_WIFI_CONFIG && defined(OOMI_LATITUDE) && defined(OOMI_LONGITUDE)
#define OOMI_HAS_OUTDOOR_CONFIG 1
#else
#define OOMI_HAS_OUTDOOR_CONFIG 0
#endif

namespace {

using namespace oomi;

OomiDisplay display(GxEPD2_290_T94_V2(
    pins::kEpaperCs, pins::kEpaperDc, pins::kEpaperReset, pins::kEpaperBusy));
Renderer renderer(display);
AirDashboard airDashboard;
PostcardServer postcardServer(renderer, airDashboard);
WifiSetup wifiSetup(renderer);
Scd41 scd41(Wire);
#if OOMI_HAS_OUTDOOR_CONFIG
OpenMeteoAirQualityProvider outdoorProvider(OOMI_LATITUDE, OOMI_LONGITUDE);
#endif

Reading reading;
OutdoorAirSample outdoorSample;
std::uint16_t previousCo2 = 0;
std::uint32_t lastMeasurementMs = 0;
std::uint32_t lastDisplayMs = 0;
std::uint32_t lastOutdoorAttemptMs = 0;
std::uint16_t refreshCount = 0;
Co2Band lastBand = Co2Band::kLow;
bool hasDisplayedReading = false;
bool hasAttemptedOutdoorFetch = false;
bool webStarted = false;

Trend calculateTrend(std::uint16_t current, std::uint16_t previous) {
  if (previous == 0 || (current >= previous - 30 && current <= previous + 30)) {
    return Trend::kSteady;
  }
  return current > previous ? Trend::kRising : Trend::kFalling;
}

#if OOMI_HAS_OUTDOOR_CONFIG
bool synchronizeClock() {
  const std::uint32_t startedMs = millis();
  while (std::time(nullptr) < 1'600'000'000 &&
         millis() - startedMs < 10'000U) {
    delay(200);
  }
  return std::time(nullptr) >= 1'600'000'000;
}

void updateOutdoorAir(bool force = false) {
  if (!force && hasAttemptedOutdoorFetch &&
      millis() - lastOutdoorAttemptMs < kOutdoorAirPollSeconds * 1000U) {
    return;
  }
  hasAttemptedOutdoorFetch = true;
  lastOutdoorAttemptMs = millis();

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Outdoor air: Wi-Fi unavailable");
    return;
  }
  if (std::time(nullptr) < 1'600'000'000 && !synchronizeClock()) {
    Serial.println("Outdoor air: clock sync failed");
    return;
  }

  const auto nowEpoch = static_cast<std::uint32_t>(std::time(nullptr));
  if (outdoorProvider.fetch(outdoorSample, nowEpoch)) {
    Serial.printf("Outdoor air: AQI %u, PM2.5 %.1f ug/m3\n",
                  outdoorSample.usAqi, outdoorSample.pm25UgM3);
  } else {
    Serial.println("Outdoor air: fetch failed; retaining only if still fresh");
  }
}
#else
void updateOutdoorAir(bool = false) {}
#endif

void showDemo(char selection) {
  switch (selection) {
    case '1':
      reading = {824, 22.4F, 48.0F, Trend::kSteady, OutsideStatus::kClear, 32,
                 true};
      break;
    case '2':
      reading = {1326, 22.8F, 51.0F, Trend::kRising, OutsideStatus::kClear, 28,
                 true};
      break;
    case '3':
      reading = {1184, 23.1F, 52.0F, Trend::kSteady,
                 OutsideStatus::kUnhealthy, 168, true};
      break;
    case '4':
      reading = {905, 22.5F, 49.0F, Trend::kSteady,
                 OutsideStatus::kUnavailable, 0, false};
      break;
    default:
      return;
  }
  renderer.show(reading, true);
}

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("OOMI prototype");
  const auto reset = esp_reset_reason();
  Serial.printf("Boot reset reason: %d%s\n", static_cast<int>(reset),
                reset == ESP_RST_BROWNOUT ? " (brownout)" : "");
  Serial.println("Send 1, 2, 3, or 4 to preview locked screen states.");

  Wire.begin(oomi::pins::kI2cSda, oomi::pins::kI2cScl);
  SPI.begin(oomi::pins::kEpaperClock, -1, oomi::pins::kEpaperData,
            oomi::pins::kEpaperCs);

  renderer.begin();
  renderer.showStarting();

  if (!scd41.begin()) {
    Serial.println("SCD41 not detected; check 3V3, GND, SDA, and SCL.");
  }
  airDashboard.begin();

#if !defined(OOMI_LOCAL_SIGNED_UPDATE) && defined(OOMI_WIFI_SSID) && defined(OOMI_WIFI_PASSWORD)
  wifiSetup.begin(OOMI_WIFI_SSID, OOMI_WIFI_PASSWORD);
#else
  wifiSetup.begin("", "");
#endif
}

void loop() {
  wifiSetup.tick();
  if (!wifiSetup.active() && WiFi.status() == WL_CONNECTED && !webStarted) {
    Serial.print("Wi-Fi connected: ");
    Serial.println(WiFi.localIP());
    configTime(0, 0, "pool.ntp.org", "time.cloudflare.com");
    webStarted = postcardServer.begin();
  }
  if (!wifiSetup.active()) {
    postcardServer.handleClient();
    if (postcardServer.takeWifiChange() || wifiSetup.needsSetup()) {
      postcardServer.stopForWifiSetup();
      if (!wifiSetup.start()) ESP.restart();
    }
  }
  airDashboard.tick();
  confirmOfficialStartup(webStarted && WiFi.status() == WL_CONNECTED);
  if (postcardServer.takeAirRedraw()) hasDisplayedReading = false;
  if (!wifiSetup.active() && !postcardServer.holdingDisplay() && Serial.available()) {
    showDemo(static_cast<char>(Serial.read()));
  }

  if (!wifiSetup.active() && WiFi.status() == WL_CONNECTED && !postcardServer.playingBirthday()) updateOutdoorAir();

  if (millis() - lastMeasurementMs < 5000 || !scd41.dataReady()) {
    delay(10);
    return;
  }
  lastMeasurementMs = millis();

  std::uint16_t co2 = 0;
  float temperature = 0.0F;
  float humidity = 0.0F;
  if (!scd41.read(co2, temperature, humidity)) {
    Serial.println("SCD41 read failed");
    return;
  }

  reading.co2Ppm = co2;
  reading.temperatureC = temperature;
  reading.humidityRh = humidity;
  reading.trend = calculateTrend(co2, previousCo2);
  const std::time_t currentTime = std::time(nullptr);
  applyOutdoorAir(reading, outdoorSample,
                  currentTime > 0 ? static_cast<std::uint32_t>(currentTime) : 0);
  airDashboard.outdoor(reading.outsideDataFresh, reading.outsideAqi);
  airDashboard.sample(co2, temperature, humidity);
  previousCo2 = co2;

  const auto band = displayCo2Band(reading.co2Ppm);
  const bool bandChanged = !hasDisplayedReading || band != lastBand;
  const bool periodicRefresh = millis() - lastDisplayMs >= 60000;
  if (!wifiSetup.active() && !postcardServer.holdingDisplay() &&
      (bandChanged || periodicRefresh)) {
    const bool fullRefresh = refreshCount == 0 || refreshCount % 20 == 0;
    renderer.show(reading, fullRefresh);
    ++refreshCount;
    lastBand = band;
    lastDisplayMs = millis();
    hasDisplayedReading = true;
  }

  if (reading.outsideDataFresh) {
    Serial.printf("CO2=%u ppm temp=%.1fC rh=%.1f%% outsideAQI=%u\n", co2,
                  temperature, humidity, reading.outsideAqi);
  } else {
    Serial.printf("CO2=%u ppm temp=%.1fC rh=%.1f%% outsideAQI=--\n", co2,
                  temperature, humidity);
  }
}
