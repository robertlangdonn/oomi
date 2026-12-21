#pragma once

#include <WebServer.h>
#include "oomi_icon.h"

namespace oomi {
inline void serveOomiIcon(WebServer& server) {
  server.sendHeader("Cache-Control", "no-cache");
  server.send_P(200, "image/svg+xml", kOomiIcon);
}

inline void sendGzipPage(WebServer& server, const uint8_t* data, size_t length) {
  server.sendHeader("Cache-Control", "no-store");
  server.sendHeader("Vary", "Accept-Encoding");
  if (!server.header("Accept-Encoding").length() ||
      server.header("Accept-Encoding").indexOf("gzip") < 0) {
    server.send(406, "text/plain", "Open this page in a browser that accepts gzip.");
    return;
  }
  server.sendHeader("Content-Encoding", "gzip");
  server.send_P(200, "text/html; charset=utf-8",
                reinterpret_cast<const char*>(data), length);
}
}
