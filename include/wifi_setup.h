#pragma once
#include <Arduino.h>
#include <DNSServer.h>
#include <WebServer.h>
#include "oomi_renderer.h"

namespace oomi {
class WifiSetup {
 public:
  explicit WifiSetup(Renderer& renderer) : renderer_(renderer) {}
  void begin(const char* legacySsid, const char* legacyPassword);
  void tick();
  bool start();
  bool active() const { return active_; }
  bool needsSetup() const;
 private:
  struct Network { char ssid[33]{}; char password[65]{}; };
  void join();
  bool save();
  void scan();
  bool fromSetupNetwork();
  Renderer& renderer_;
  IPAddress portalIp_{192,168,4,1};
  WebServer portal_{portalIp_,80};
  DNSServer dns_;
  Network saved_{}, candidate_{};
  char ssid_[16]{}, key_[13]{};
  bool active_=false, joining_=false, joined_=false, routesReady_=false, pending_=false, failed_=false;
  unsigned long started_=0, attempt_=0, connectedAt_=0, offlineSince_=0;
};
}
