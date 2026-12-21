#pragma once

#include <WebServer.h>

#include <array>
#include <memory>

#include "oomi_renderer.h"
#include "postcard_codec.h"
#include "air_dashboard.h"

namespace oomi {

class PostcardServer {
 public:
  PostcardServer(Renderer& renderer, AirDashboard& air);

  bool begin();
  void handleClient();
  void stopForWifiSetup();
  bool takeWifiChange() {
    const bool requested = wifiChange_;
    wifiChange_ = false;
    return requested;
  }
  bool active() const { return active_; }
  bool holdingDisplay() const { return active_ || updateArmed() || rebootAt_; }
  bool takeAirRedraw() {
    const bool pending = needsAirRedraw_;
    needsAirRedraw_ = false;
    return pending;
  }
  bool playingBirthday() const { return static_cast<bool>(birthdayFrames_); }

 private:
  void handleCard();
  void handleAnimatedCard(bool append);
  void handleBirthday();
  void advanceBirthday();
  void extinguishCandles();
  void updateCandles();
  static void duringDisplayRefresh(const void* context);
  bool rejectDuringBirthday();
  void handleClean();
  void handleOomiMode();
  void serviceUpdate();
  void receiveUpdate();
  void finishUpdate();
  void closeUpdate();
  bool updateArmed() const;

  Renderer& renderer_;
  AirDashboard& air_;
  WebServer server_;
  std::array<std::uint8_t, postcard::kBitmapBytes> bitmap_{};
  std::array<std::uint8_t, postcard::kBitmapBytes> previousBitmap_{};
  std::unique_ptr<std::uint8_t[]> birthdayFrames_;
  std::size_t birthdayStep_ = 0;
  std::uint32_t birthdayStepStarted_ = 0;
  std::uint32_t birthdayHoldMs_ = 0;
  std::uint32_t lastCandleUpdate_ = 0;
  std::size_t litCandles_ = 0;
  std::array<int, 3> candleLevel_{};
  std::uint8_t animatedDeliveriesSinceClean_ = 0;
  bool hasPostcard_ = false;
  bool active_ = false;
  bool started_ = false;
  bool bootButtonDown_ = false, bootButtonHandled_ = false;
  std::uint32_t bootPresses_ = 0;
  std::uint32_t bootButtonSince_ = 0, updateOpened_ = 0, rebootAt_ = 0;
  char updateCode_[9]{};
  bool updateWriting_ = false, updateComplete_ = false;
  bool signedWriting_ = false, signedComplete_ = false;
  bool needsAirRedraw_ = false;
  bool wifiChange_ = false, wifiRequested_ = false;
  std::uint32_t wifiRequestedAt_ = 0;
};

}  // namespace oomi
