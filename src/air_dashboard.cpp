#include "air_dashboard.h"
#include "air_page_gzip.h"
#include "embedded_web_page.h"

#include <LittleFS.h>
#include <Preferences.h>
#include <esp_partition.h>
#include <cstdlib>
#include <ctime>

namespace oomi {
namespace {
constexpr std::uint32_t kDay = 86400;
constexpr char kCsvHeader[] =
    "unix_time,co2_mean_ppm,co2_peak_ppm,temperature_c,humidity_rh,samples,event,outdoor_us_aqi\n";

void pathFor(char (&path)[32], std::uint32_t day) {
  snprintf(path, sizeof(path), "/oomi-air-%lu.bin", static_cast<unsigned long>(day));
}

bool storageIsBlank() {
  const auto* partition = esp_partition_find_first(
      ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS, "spiffs");
  if (!partition) return false;
  std::uint8_t bytes[256];
  for (size_t offset = 0; offset < partition->size; offset += sizeof(bytes)) {
    if (esp_partition_read(partition, offset, bytes, sizeof(bytes)) != ESP_OK)
      return false;
    for (auto byte : bytes) if (byte != 0xff) return false;
  }
  return true;
}

void prune(std::uint32_t day) {
  auto root = LittleFS.open("/");
  if (!root) return;
  for (auto file = root.openNextFile(); file; file = root.openNextFile()) {
    unsigned long date;
    char extra, path[32];
    const auto* name = file.name();
    if (*name == '/') ++name;
    if (sscanf(name, "oomi-air-%lu.bin%c", &date, &extra) != 1) continue;
    pathFor(path, date);
    if (String(path + 1) != name || date + 7 >= day) continue;
    file.close();
    LittleFS.remove(path);
  }
}
}  // namespace

void AirDashboard::begin() {
  Preferences prefs;
  if (prefs.begin("oomi-room", true)) {
    roomName_ = prefs.getString("name", roomName_);
    prefs.end();
  }
  mounted_ = LittleFS.begin();
  // Never automatically format a nonempty or unreadable filesystem.
  if (!mounted_ && storageIsBlank() && LittleFS.format()) mounted_ = LittleFS.begin();
  Serial.println(mounted_ ? "Air history: storage ready" : "Air history: storage unavailable");
}

std::uint32_t AirDashboard::wallTime() {
  const auto now = std::time(nullptr);
  return now >= kValidEpoch ? static_cast<std::uint32_t>(now) : 0;
}

bool AirDashboard::save(const AirMinute& entry) {
  if (!mounted_) return false;
  const auto day = entry.timestamp / kDay;
  char path[32];
  pathFor(path, day);
  if (!LittleFS.exists(path)) prune(day);
  auto file = LittleFS.open(path, FILE_APPEND);
  if (!file) return false;
  // Refuse to append behind a partial record so later entries stay readable.
  if (file.size() % sizeof(entry)) return false;
  return file.write(reinterpret_cast<const std::uint8_t*>(&entry), sizeof(entry))
         == sizeof(entry);
}

void AirDashboard::tick() {
  const auto now = wallTime();
  if (now && mounted_ && !windowRestored_) restoreWindow(now);
  AirMinute entry;
  if (accumulator_.takeClosed(now, entry)) storageError_ = !save(entry);
}

void AirDashboard::restoreWindow(std::uint32_t now) {
  windowRestored_ = true;
  for (unsigned age = 0; age <= 7; ++age) {
    char path[32];
    pathFor(path, now / kDay - age);
    auto file = LittleFS.open(path, FILE_READ, false);
    if (!file) continue;
    for (auto count = file.size() / sizeof(AirMinute); count; --count) {
      AirMinute row;
      if (!file.seek((count - 1) * sizeof(row)) ||
          file.read(reinterpret_cast<std::uint8_t*>(&row), sizeof(row)) != sizeof(row)) break;
      if (!row.count && row.timestamp <= now && now - row.timestamp <= kHistorySeconds) {
        windowOpen_ = row.peak == 0;  // Original open markers also use zero.
        lastMarker_ = row.timestamp;
        return;
      }
    }
  }
}

void AirDashboard::sample(std::uint16_t co2, float temperature, float humidity) {
  received_ = true;
  ++samples_;
  lastSample_ = millis();
  co2_ = co2;
  temperature_ = temperature;
  humidity_ = humidity;
  tick();
  accumulator_.add(wallTime(), co2, temperature, humidity, outdoorFresh_ ? aqi_ : -1);
}

void AirDashboard::outdoor(bool fresh, std::uint16_t aqi) {
  outdoorFresh_ = fresh;
  aqi_ = aqi;
}

void AirDashboard::route(WebServer& server) {
  server.on("/air", HTTP_GET, [&]() {
    sendGzipPage(server, kPageGzip, sizeof(kPageGzip));
  });
  server.on("/api/air/now", HTTP_GET, [&]() { status(server); });
  server.on("/api/air/history", HTTP_GET, [&]() { history(server, false); });
  server.on("/api/air/export.csv", HTTP_GET, [&]() { history(server, true); });
  server.on("/api/air/window", HTTP_POST, [&]() { mark(server); });
  server.on("/api/air/room", HTTP_GET, [&]() {
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "text/plain; charset=utf-8", roomName_);
  });
  server.on("/api/air/room", HTTP_POST, [&]() { renameRoom(server); });
}

void AirDashboard::renameRoom(WebServer& server) {
  if (server.header("X-Oomi-Action") != "rename-room") {
    server.send(403, "text/plain", "Open the Oomi dashboard to rename this room.");
    return;
  }
  String name = server.arg("plain");
  name.trim();
  if (!name.length() || name.length() > 120) {
    server.send(400, "text/plain", "Enter a room name of up to 30 characters.");
    return;
  }
  size_t characters = 0;
  for (size_t i = 0; i < name.length(); ++i) {
    const auto c = static_cast<unsigned char>(name[i]);
    if (c < 32 || c == 127 || ((c & 0xc0) != 0x80 && ++characters > 30)) {
      server.send(400, "text/plain", "Use up to 30 characters on one line.");
      return;
    }
  }
  if (name != roomName_) {
    Preferences prefs;
    if (!prefs.begin("oomi-room", false) || prefs.putString("name", name) != name.length()) {
      server.send(503, "text/plain", "Could not save the name. Try again.");
      return;
    }
    prefs.end();
    roomName_ = name;
  }
  server.send(200, "text/plain; charset=utf-8", roomName_);
}

void AirDashboard::status(WebServer& server) {
  tick();
  char sample[120] = "null", aqi[16] = "null", body[460];
  if (received_) {
    snprintf(sample, sizeof(sample),
             "{\"co2\":%u,\"temperature\":%.1f,\"humidity\":%.1f,\"age\":%lu}",
             co2_, temperature_, humidity_, static_cast<unsigned long>((millis() - lastSample_) / 1000));
  }
  if (outdoorFresh_ && received_ && millis() - lastSample_ < 30000)
    snprintf(aqi, sizeof(aqi), "%u", aqi_);
  snprintf(body, sizeof(body),
           "{\"sample\":%s,\"outdoorAqi\":%s,\"time\":%lu,\"storage\":%s,"
           "\"windowOpen\":%s,\"windowAt\":%lu,\"uptime\":%lu,\"samples\":%lu,\"heap\":%lu}",
           sample, aqi, static_cast<unsigned long>(wallTime()),
           mounted_ && !storageError_ ? "true" : "false", windowOpen_ ? "true" : "false",
           static_cast<unsigned long>(lastMarker_), static_cast<unsigned long>(millis() / 1000),
           static_cast<unsigned long>(samples_), static_cast<unsigned long>(ESP.getFreeHeap()));
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", body);
}

void AirDashboard::mark(WebServer& server) {
  const String action = server.arg("plain");
  if (server.header("X-Oomi-Action") != "window" || (action != "opened" && action != "closed")) {
    server.send(400, "text/plain", "Expected an open or closed window marker.");
    return;
  }
  const auto now = wallTime();
  if (!now || !mounted_) {
    server.send(503, "text/plain", "Oomi needs a clock and working storage to save a marker.");
    return;
  }
  tick();
  const bool open = action == "opened";
  if (lastMarker_ && windowOpen_ == open) {
    server.send(200, "text/plain", open ? "Already marked open." : "Already marked closed.");
    return;
  }
  if (lastMarker_ && now >= lastMarker_ && now - lastMarker_ < 2) {
    server.send(429, "text/plain", "Give it a second, then try again.");
    return;
  }
  AirMinute marker{now};
  marker.peak = open ? 0 : 1;
  if (!save(marker)) {
    server.send(503, "text/plain", "Could not save the window marker.");
    return;
  }
  lastMarker_ = now;
  windowOpen_ = open;
  server.send(201, "text/plain", open ? "Window marked open." : "Window marked closed.");
}

void AirDashboard::history(WebServer& server, bool download) {
  const auto now = wallTime();
  if (!mounted_ || !now) {
    server.send(503, "text/plain", "Waiting for Oomi’s clock or local storage.");
    return;
  }
  const auto range = server.arg("range");
  const auto span = download || range == "7d" ? kHistorySeconds
                     : range == "24h" ? kDay : range == "8h" ? 8 * 3600 : 3600;
  const auto start = now - span;
  server.sendHeader("Cache-Control", "no-store");
  if (download) server.sendHeader("Content-Disposition", "attachment; filename=oomi-air.csv");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/csv; charset=utf-8", "");
  server.sendContent(kCsvHeader);
  String batch;
  batch.reserve(1300);
  for (auto day = start / kDay; day <= now / kDay && server.client().connected(); ++day) {
    char path[32];
    pathFor(path, day);
    if (!LittleFS.exists(path)) continue;
    auto file = LittleFS.open(path, FILE_READ);
    if (!file) continue;
    AirMinute row;
    while (server.client().connected() &&
           file.read(reinterpret_cast<std::uint8_t*>(&row), sizeof(row)) == sizeof(row)) {
      if (row.timestamp < start || row.timestamp > now) continue;
      char line[96];
      if (row.count) {
        char aqi[12] = "";
        if (row.outdoorAqi >= 0) snprintf(aqi, sizeof(aqi), "%d", row.outdoorAqi);
        snprintf(line, sizeof(line), "%lu,%u,%u,%.1f,%.1f,%u,,%s\n",
                 static_cast<unsigned long>(row.timestamp), row.co2, row.peak,
                 row.temperature10 / 10.0, row.humidity10 / 10.0, row.count, aqi);
      } else {
        snprintf(line, sizeof(line), "%lu,,,,,,window_%s,\n",
                 static_cast<unsigned long>(row.timestamp), row.peak == 1 ? "closed" : "opened");
      }
      batch += line;
      if (batch.length() >= 1024) {
        server.sendContent(batch);
        batch.remove(0);
        yield();
      }
    }
  }
  if (batch.length()) server.sendContent(batch);
  server.sendContent("");
}
}  // namespace oomi
