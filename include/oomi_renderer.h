#pragma once

#include <GxEPD2_BW.h>

#include <cstddef>
#include <cstdint>

#include "oomi_model.h"

namespace oomi {

using OomiDisplay =
    GxEPD2_BW<GxEPD2_290_T94_V2, GxEPD2_290_T94_V2::HEIGHT>;

class Renderer {
 public:
  explicit Renderer(OomiDisplay& display) : display_(display) {}

  void begin();
  void setBusyCallback(void (*callback)(const void*), const void* context) {
    display_.epd2.setBusyCallback(callback, context);
  }
  void show(const Reading& reading, bool fullRefresh);
  void showStarting();
  void showUpdateCode(const char* code);
  void showWifiSetup(const char* ssid, const char* password);
  void showWifiConnected(const char* ip);
  void clearPostcard(bool fullRefresh);
  void showBirthdayWord(const char* word, bool fullRefresh,
                        std::size_t visibleCharacters = 0);
  void showPostcard(const std::uint8_t* bitmap, std::size_t bitmapSize,
                    bool fullRefresh = true);
  void showPostcardRegion(const std::uint8_t* bitmap, std::size_t bitmapSize,
                          std::int16_t x, std::int16_t y, std::int16_t width,
                          std::int16_t height);

 private:
  void drawScreen(const Reading& reading);
  void drawWordmark();
  void drawCentered(const char* text, std::int16_t centerX,
                    std::int16_t baselineY);
  static void formatCo2Value(std::uint16_t value, char* output,
                             std::size_t outputSize);

  OomiDisplay& display_;
};

}  // namespace oomi
