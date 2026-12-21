#include "oomi_renderer.h"

#include <Fonts/FreeSans9pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold24pt7b.h>

#include <cstdio>
#include <cstring>
#include <ctime>
#include <qrcode.h>

namespace oomi {
namespace {
void drawOomiMark(OomiDisplay& display, int x, int y) {
  display.fillRoundRect(x, y, 16, 16, 4, GxEPD_BLACK);
  display.fillCircle(x + 8, y + 8, 5, GxEPD_WHITE);
  display.fillCircle(x + 8, y + 8, 3, GxEPD_BLACK);
  display.fillCircle(x + 9, y + 7, 1, GxEPD_WHITE);
}

constexpr int kQrMax = 33;
std::uint8_t qrBits[((kQrMax+7)/8)*kQrMax];
int qrSize;
void captureQr(esp_qrcode_handle_t qr) {
  qrSize=esp_qrcode_get_size(qr);
  if(qrSize>kQrMax){qrSize=0;return;}
  const auto stride=(qrSize+7)/8;
  for(int y=0;y<qrSize;++y)for(int x=0;x<qrSize;++x)
    if(esp_qrcode_get_module(qr,x,y))qrBits[y*stride+x/8]|=0x80>>(x%8);
}
void encodeQr(const char* text) {
  qrSize=0;
  std::memset(qrBits,0,sizeof(qrBits));
  esp_qrcode_config_t config{captureQr,4,ESP_QRCODE_ECC_MED};
  esp_qrcode_generate(&config,text);
}
void drawQr(OomiDisplay& display) {
  const int scale=3,x0=(128-qrSize*scale)/2,y0=(128-qrSize*scale)/2;
  const auto stride=(qrSize+7)/8;
  for(int y=0;y<qrSize;++y)for(int x=0;x<qrSize;++x)
    if(qrBits[y*stride+x/8]&(0x80>>(x%8)))
      display.fillRect(x0+x*scale,y0+y*scale,scale,scale,GxEPD_BLACK);
}
}

void Renderer::begin() {
  display_.init(115200, true, 2, false);
  display_.setRotation(1);
  display_.setTextColor(GxEPD_BLACK);
}

void Renderer::showStarting() {
  display_.setFullWindow();
  display_.firstPage();
  do {
    display_.fillScreen(GxEPD_WHITE);
    drawWordmark();
    display_.setFont(&FreeSansBold12pt7b);
    drawCentered("STARTING", 148, 64);
    display_.setFont(&FreeSans9pt7b);
    drawCentered("Indoor sensing is warming up", 148, 91);
  } while (display_.nextPage());
}

void Renderer::showUpdateCode(const char* code) {
  display_.setPartialWindow(0, 0, 296, 128);
  display_.firstPage();
  do {
    display_.fillScreen(GxEPD_WHITE);
    drawOomiMark(display_, 7, 5);
    display_.setFont(&FreeSansBold12pt7b);
    drawCentered("Wi-Fi update code", 148, 33);
    display_.setFont(&FreeSansBold24pt7b);
    drawCentered(code, 148, 81);
    display_.setFont(&FreeSans9pt7b);
    drawCentered("Valid for two minutes", 148, 112);
  } while (display_.nextPage());
}

void Renderer::showWifiSetup(const char* ssid,const char* password) {
  char payload[80];
  snprintf(payload,sizeof(payload),"WIFI:T:WPA;S:%s;P:%s;;",ssid,password);
  encodeQr(payload);
  display_.setFullWindow();
  display_.firstPage();
  do {
    display_.fillScreen(GxEPD_WHITE);
    drawQr(display_);
    display_.setTextSize(1);
    display_.setFont(&FreeSansBold9pt7b);
    drawOomiMark(display_,125,5);
    display_.setCursor(148,20);display_.print(qrSize?"Scan to set up":"Join setup Wi-Fi");
    display_.setFont(nullptr);
    display_.setCursor(125,38);display_.print("Wi-Fi network");
    display_.setCursor(125,50);display_.print(ssid);
    display_.setCursor(125,67);display_.print("Setup password");
    display_.setCursor(125,79);display_.print(password);
    display_.setCursor(125,99);display_.print("Page not opening? Visit");
    display_.setCursor(125,113);display_.print("http://192.168.4.1");
  } while(display_.nextPage());
}

void Renderer::showWifiConnected(const char* ip) {
  char url[44];
  snprintf(url,sizeof(url),"http://%s/air",ip);
  encodeQr(url);
  display_.setFullWindow();
  display_.firstPage();
  do {
    display_.fillScreen(GxEPD_WHITE);
    drawQr(display_);
    display_.setFont(&FreeSansBold9pt7b);
    drawOomiMark(display_,125,15);
    display_.setCursor(148,30);display_.print("Wi-Fi connected");
    display_.setFont(nullptr);
    display_.setCursor(125,56);display_.print("Switch your phone back");
    display_.setCursor(125,67);display_.print("to your home Wi-Fi.");
    display_.setCursor(125,88);display_.print("Then open:");
    display_.setCursor(125,102);display_.print(url);
  } while(display_.nextPage());
}

void Renderer::show(const Reading& reading, bool fullRefresh) {
  if (fullRefresh) {
    display_.setFullWindow();
  } else {
    display_.setPartialWindow(0, 0, 296, 128);
  }

  display_.firstPage();
  do {
    drawScreen(reading);
  } while (display_.nextPage());
}

void Renderer::clearPostcard(bool fullRefresh) {
  if (fullRefresh) {
    display_.setFullWindow();
  } else {
    display_.setPartialWindow(0, 0, 296, 128);
  }
  display_.firstPage();
  do {
    display_.fillScreen(GxEPD_WHITE);
  } while (display_.nextPage());
}

void Renderer::showBirthdayWord(const char* word, bool fullRefresh,
                                std::size_t visibleCharacters) {
  display_.setFont(&FreeSansBold24pt7b);
  display_.setTextSize(1);
  display_.setTextWrap(false);
  std::int16_t x, y;
  std::uint16_t width, height;
  display_.getTextBounds(word, 0, 0, &x, &y, &width, &height);
  const int cursorX = (296 - static_cast<int>(width)) / 2 - x;
  const int cursorY = (128 - static_cast<int>(height)) / 2 - y;
  if (fullRefresh) {
    display_.setFullWindow();
  } else if (visibleCharacters > 1) {
    // The first character replaces the previous slide; subsequent updates
    // only touch the new glyph. Redraw the prefix in that window too, since
    // the driver can round the window out to a byte boundary.
    int glyphX = cursorX;
    for (std::size_t i = 0; i + 1 < visibleCharacters; ++i) {
      glyphX += pgm_read_byte(
          &FreeSansBold24pt7bGlyphs[word[i] - 0x20].xAdvance);
    }
    const char glyph[] = {word[visibleCharacters - 1], '\0'};
    display_.getTextBounds(glyph, glyphX, cursorY, &x, &y, &width, &height);
    display_.setPartialWindow(x, y, width, height);
  } else {
    display_.setPartialWindow(0, 0, 296, 128);
  }
  display_.firstPage();
  do {
    display_.fillScreen(GxEPD_WHITE);
    display_.setCursor(cursorX, cursorY);
    if (visibleCharacters == 0) {
      display_.print(word);
    } else {
      for (std::size_t i = 0; i < visibleCharacters; ++i) display_.write(word[i]);
    }
  } while (display_.nextPage());
  display_.setTextWrap(true);
}

void Renderer::showPostcard(const std::uint8_t* bitmap,
                            std::size_t bitmapSize, bool fullRefresh) {
  if (bitmap == nullptr || bitmapSize != 296U * 128U / 8U) return;
  if (fullRefresh) {
    display_.setFullWindow();
  } else {
    display_.setPartialWindow(0, 0, 296, 128);
  }
  display_.firstPage();
  do {
    display_.fillScreen(GxEPD_WHITE);
    display_.drawBitmap(0, 0, bitmap, 296, 128, GxEPD_BLACK);
  } while (display_.nextPage());
}

void Renderer::showPostcardRegion(const std::uint8_t* bitmap,
                                  std::size_t bitmapSize, std::int16_t x,
                                  std::int16_t y, std::int16_t width,
                                  std::int16_t height) {
  if (bitmap == nullptr || bitmapSize != 296U * 128U / 8U || width <= 0 ||
      height <= 0) {
    return;
  }
  display_.setPartialWindow(x, y, width, height);
  display_.firstPage();
  do {
    display_.fillScreen(GxEPD_WHITE);
    display_.drawBitmap(0, 0, bitmap, 296, 128, GxEPD_BLACK);
  } while (display_.nextPage());
}

void Renderer::drawScreen(const Reading& reading) {
  display_.fillScreen(GxEPD_WHITE);
  display_.setTextSize(1);
  display_.setTextWrap(false);
  drawWordmark();
  const std::time_t now = std::time(nullptr);
  if (now >= 1600000000) {
    // Match the dashboard's Asia/Kolkata clock. India does not use DST.
    const std::time_t ist = now + 5 * 3600 + 30 * 60;
    std::tm local{};
    if (gmtime_r(&ist, &local)) {
      constexpr const char* months[] = {"Jan","Feb","Mar","Apr","May","Jun",
                                        "Jul","Aug","Sep","Oct","Nov","Dec"};
      char stamp[32];
      std::snprintf(stamp, sizeof(stamp), "%d %s  %02d:%02d IST",
                    local.tm_mday, months[local.tm_mon], local.tm_hour, local.tm_min);
      display_.setFont(&FreeSans9pt7b);
      std::int16_t x, y;
      std::uint16_t w, h;
      display_.getTextBounds(stamp, 0, 18, &x, &y, &w, &h);
      display_.setCursor(286 - w - x, 18);
      display_.print(stamp);
    }
  }
  display_.drawFastHLine(9, 22, 278, GxEPD_BLACK);

  char co2[12] = {};
  formatCo2Value(reading.co2Ppm, co2, sizeof(co2));
  display_.setFont(reading.co2Ppm >= 10000 ? &FreeSansBold12pt7b
                   : reading.co2Ppm >= 1000 ? &FreeSansBold18pt7b : &FreeSansBold24pt7b);
  display_.setCursor(8, 68);
  display_.print(co2);
  const auto ppmX = display_.getCursorX() + 6;
  display_.setFont(&FreeSansBold9pt7b);
  display_.setCursor(ppmX, 66);
  display_.print("ppm");

  const auto band = displayCo2Band(reading.co2Ppm);
  display_.drawFastVLine(148, 32, 38, GxEPD_BLACK);
  display_.setCursor(160, 57);
  display_.print("CO");
  const auto subscriptX = display_.getCursorX();
  display_.setFont(nullptr);
  display_.setCursor(subscriptX, 53);
  display_.print('2');
  display_.setFont(&FreeSansBold9pt7b);
  display_.setCursor(subscriptX + 8, 57);
  display_.print(band == Co2Band::kHigh ? "is high"
                 : band == Co2Band::kElevated ? "elevated" : "is low");

  display_.drawFastHLine(9, 77, 278, GxEPD_BLACK);
  display_.setFont(&FreeSans9pt7b);
  display_.setCursor(9, 95);
  display_.print("Temperature");
  display_.setCursor(149, 95);
  display_.print("Relative humidity");

  char value[16];
  display_.setFont(&FreeSansBold12pt7b);
  std::snprintf(value, sizeof(value), "%.1f", reading.temperatureC);
  display_.setCursor(9, 119);
  display_.print(value);
  const auto degreeX = display_.getCursorX() + 5;
  display_.drawCircle(degreeX, 105, 2, GxEPD_BLACK);
  display_.setCursor(degreeX + 4, 119);
  display_.print('C');
  std::snprintf(value, sizeof(value), "%.0f%%", reading.humidityRh);
  display_.setCursor(149, 119);
  display_.print(value);
  display_.setTextWrap(true);
}

void Renderer::drawWordmark() {
  drawOomiMark(display_, 7, 3);
  display_.setFont(&FreeSansBold9pt7b);
  display_.setCursor(29, 18);
  display_.print("Oomi");
}

void Renderer::drawCentered(const char* text, std::int16_t centerX,
                            std::int16_t baselineY) {
  std::int16_t x = 0;
  std::int16_t y = 0;
  std::uint16_t width = 0;
  std::uint16_t height = 0;
  display_.getTextBounds(text, 0, baselineY, &x, &y, &width, &height);
  display_.setCursor(centerX - static_cast<std::int16_t>(width / 2), baselineY);
  display_.print(text);
}

void Renderer::formatCo2Value(std::uint16_t value, char* output,
                              std::size_t outputSize) {
  if (value >= 1000) {
    std::snprintf(output, outputSize, "%u,%03u", value / 1000,
                  value % 1000);
  } else {
    std::snprintf(output, outputSize, "%u", value);
  }
}

}  // namespace oomi
