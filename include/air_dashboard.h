#pragma once

#include <WebServer.h>
#include "air_history.h"

namespace oomi {

class AirDashboard {
 public:
  void begin();
  void route(WebServer& server);
  void tick();
  void sample(std::uint16_t co2, float temperature, float humidity);
  void outdoor(bool fresh, std::uint16_t aqi);

 private:
  static std::uint32_t wallTime();
  bool save(const AirMinute& entry);
  void status(WebServer& server);
  void history(WebServer& server, bool download);
  void mark(WebServer& server);
  void renameRoom(WebServer& server);
  void restoreWindow(std::uint32_t now);

  AirAccumulator accumulator_;
  String roomName_ = "Room";
  std::uint32_t lastSample_ = 0, lastMarker_ = 0, samples_ = 0;
  std::uint16_t co2_ = 0, aqi_ = 0;
  float temperature_ = 0, humidity_ = 0;
  bool received_ = false, mounted_ = false, storageError_ = false;
  bool outdoorFresh_ = false;
  bool windowRestored_ = false, windowOpen_ = false;
};

}  // namespace oomi
