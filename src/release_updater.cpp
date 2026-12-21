#include "release_updater.h"
#include <Arduino.h>

#if defined(OOMI_TEST_RELEASE_CONFIG)
#include "oomi_release_config.example.h"
#elif __has_include("oomi_release_config.h")
#include "oomi_release_config.h"
#endif

#if defined(OOMI_RELEASE_FEED) || defined(OOMI_LOCAL_SIGNED_UPDATE)
#include <esp_ota_ops.h>
#include <mbedtls/md.h>
#include <mbedtls/pk.h>
static_assert(OOMI_RELEASE_VERSION > 0, "A positive installed release number is required");

// Don't let Arduino bless a new app before Oomi's own startup check.
extern "C" bool verifyRollbackLater() { return true; }
#endif
#ifdef OOMI_RELEASE_FEED
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ctime>
#endif

namespace oomi {
unsigned long installedReleaseVersion() {
#ifdef OOMI_RELEASE_VERSION
  return OOMI_RELEASE_VERSION;
#else
  return 0;
#endif
}
namespace {
#if defined(OOMI_RELEASE_FEED) || defined(OOMI_LOCAL_SIGNED_UPDATE)
bool rollbackReady() {
  esp_ota_img_states_t state;
  return esp_ota_get_state_partition(esp_ota_get_running_partition(), &state) == ESP_OK &&
         state == ESP_OTA_IMG_VALID;
}
#endif
#ifdef OOMI_LOCAL_SIGNED_UPDATE
// "OOM1", version and size (big endian), SHA-256, DER length, DER signature
// padded to 80 bytes, followed by the exact application image.
constexpr size_t kSignedFields = 44, kHeaderSize = 125;
struct LocalUpload {
  uint8_t header[kHeaderSize];
  size_t headerUsed, remaining;
  esp_ota_handle_t handle;
  const esp_partition_t* slot;
  mbedtls_md_context_t sha;
  bool active, writing;
} local{};
uint32_t readU32(const uint8_t* p) {
  return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3];
}
bool startLocalImage() {
  const auto* h = local.header;
  const size_t signatureLength = h[kSignedFields];
  local.remaining = readU32(h + 8);
  local.slot = esp_ota_get_next_update_partition(nullptr);
  if (memcmp(h, "OOM1", 4) || readU32(h + 4) <= OOMI_RELEASE_VERSION ||
      !local.slot || local.slot == esp_ota_get_running_partition() ||
      local.remaining < 36 || local.remaining > local.slot->size ||
      !signatureLength || signatureLength > 80) return false;
  const auto* algorithm = mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
  uint8_t digest[32];
  mbedtls_pk_context key;
  mbedtls_pk_init(&key);
  const bool verified = algorithm && mbedtls_md(algorithm, h, kSignedFields, digest) == 0 &&
      mbedtls_pk_parse_public_key(&key, reinterpret_cast<const uint8_t*>(kOomiReleasePublicKey),
                                 sizeof(kOomiReleasePublicKey)) == 0 &&
      mbedtls_pk_can_do(&key, MBEDTLS_PK_ECDSA) && mbedtls_pk_get_bitlen(&key) == 256 &&
      mbedtls_pk_verify(&key, MBEDTLS_MD_SHA256, digest, sizeof(digest),
                        h + kSignedFields + 1, signatureLength) == 0;
  mbedtls_pk_free(&key);
  if (!verified || mbedtls_md_setup(&local.sha, algorithm, 0) ||
      mbedtls_md_starts(&local.sha) ||
      esp_ota_begin(local.slot, OTA_WITH_SEQUENTIAL_WRITES, &local.handle) != ESP_OK) return false;
  return local.writing = true;
}
#endif
#ifdef OOMI_RELEASE_FEED
constexpr char kTarget[] = "oomi-esp32-c3-ws29v2";
constexpr unsigned long kReadTimeout = 5000, kDownloadTimeout = 90000;
struct Manifest {
  unsigned long release;
  size_t length;
  uint8_t digest[32];
  char path[32];
};

class Download {
 public:
  bool open(const char* file) {
    if (!String(OOMI_RELEASE_FEED).startsWith("https://") || std::time(nullptr) < 1600000000)
      return false;
    tls_.setCACert(kOomiReleaseCa);
    tls_.setHandshakeTimeout(8);
    http_.setConnectTimeout(kReadTimeout);
    http_.setTimeout(kReadTimeout);
    // No redirects or chunked transfer; the feed must provide Content-Length.
    http_.useHTTP10(true);
    started_ = millis();
    return http_.begin(tls_, String(OOMI_RELEASE_FEED) + "/" + file) && http_.GET() == HTTP_CODE_OK;
  }
  int length() { return http_.getSize(); }
  bool read(uint8_t* out, size_t count) {
    auto* stream = http_.getStreamPtr();
    if (!stream) return false;
    unsigned long lastByte = millis();
    while (count) {
      if (millis() - started_ >= kDownloadTimeout || millis() - lastByte >= kReadTimeout)
        return false;
      const int available = stream->available();
      if (available <= 0) {
        if (!stream->connected()) return false;
        delay(1);
        continue;
      }
      const int got = stream->read(out, count < size_t(available) ? count : size_t(available));
      if (got <= 0) { delay(1); continue; }
      out += got;
      count -= got;
      lastByte = millis();
    }
    return true;
  }
 private:
  WiFiClientSecure tls_;
  HTTPClient http_;
  unsigned long started_ = 0;
};

int fetchSmall(const char* file, uint8_t* buffer, size_t capacity) {
  Download download;
  if (!download.open(file)) return 0;
  const int length = download.length();
  return length > 0 && size_t(length) <= capacity && download.read(buffer, length) ? length : 0;
}

int hex(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  return -1;
}

bool verifiedManifest(Manifest& out) {
  uint8_t manifest[512], signature[80], digest[32];
  const int length = fetchSmall("manifest.json", manifest, sizeof(manifest));
  if (!length) return false;
  const int sigLength = fetchSmall("manifest.sig", signature, sizeof(signature));
  if (!sigLength) return false;
  const auto* sha = mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
  mbedtls_pk_context key;
  mbedtls_pk_init(&key);
  const bool valid = sha && mbedtls_md(sha, manifest, length, digest) == 0 &&
      mbedtls_pk_parse_public_key(&key, reinterpret_cast<const uint8_t*>(kOomiReleasePublicKey),
                                 sizeof(kOomiReleasePublicKey)) == 0 &&
      mbedtls_pk_can_do(&key, MBEDTLS_PK_ECDSA) && mbedtls_pk_get_bitlen(&key) == 256 &&
      mbedtls_pk_verify(&key, MBEDTLS_MD_SHA256, digest, sizeof(digest), signature, sigLength) == 0;
  mbedtls_pk_free(&key);
  if (!valid) return false;

  JsonDocument json;
  if (deserializeJson(json, static_cast<const uint8_t*>(manifest), length,
                      DeserializationOption::NestingLimit(2)) ||
      strcmp(json["target"] | "", kTarget) != 0 || !json["release"].is<unsigned long>() ||
      !json["length"].is<size_t>()) return false;
  out.release = json["release"];
  out.length = json["length"];
  const auto* slot = esp_ota_get_next_update_partition(nullptr);
  if (!out.release || !slot || slot == esp_ota_get_running_partition() ||
      out.length < 36 || out.length > slot->size) return false;
  snprintf(out.path, sizeof(out.path), "oomi-%lu.bin", out.release);
  if (strcmp(out.path, json["path"] | "") != 0) return false;
  const char* expected = json["sha256"] | "";
  if (strlen(expected) != 64) return false;
  for (size_t i = 0; i < sizeof(out.digest); ++i) {
    const int a = hex(expected[i * 2]), b = hex(expected[i * 2 + 1]);
    if (a < 0 || b < 0) return false;
    out.digest[i] = (a << 4) | b;
  }
  return true;
}

ReleaseResult stageFirmware(const Manifest& manifest) {
  const ReleaseResult downloadFailed{504, "The download was interrupted. Oomi kept its current firmware. Try again."};
  const ReleaseResult badImage{422, "The downloaded file did not match the signed release. Oomi kept its current firmware."};
  const ReleaseResult flashFailed{500, "Oomi could not prepare the update. Its current firmware is unchanged."};
  const auto* slot = esp_ota_get_next_update_partition(nullptr);
  if (!slot || slot == esp_ota_get_running_partition() || manifest.length > slot->size) return flashFailed;
  Download download;
  if (!download.open(manifest.path)) return downloadFailed;
  if (download.length() != int(manifest.length)) return badImage;
  esp_ota_handle_t handle;
  if (esp_ota_begin(slot, OTA_WITH_SEQUENTIAL_WRITES, &handle) != ESP_OK) return flashFailed;
  mbedtls_md_context_t sha;
  mbedtls_md_init(&sha);
  const auto* info = mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
  ReleaseResult failure{0, nullptr};
  if (!info || mbedtls_md_setup(&sha, info, 0) || mbedtls_md_starts(&sha)) failure = flashFailed;
  uint8_t buffer[1024], digest[32];
  for (size_t remaining = manifest.length; !failure.status && remaining;) {
    const size_t count = remaining < sizeof(buffer) ? remaining : sizeof(buffer);
    if (!download.read(buffer, count)) failure = downloadFailed;
    else if (mbedtls_md_update(&sha, buffer, count) ||
             esp_ota_write(handle, buffer, count) != ESP_OK) failure = flashFailed;
    remaining -= count;
    delay(1);
  }
  if (!failure.status) {
    if (mbedtls_md_finish(&sha, digest)) failure = flashFailed;
    else if (memcmp(digest, manifest.digest, sizeof(digest))) failure = badImage;
  }
  mbedtls_md_free(&sha);
  if (failure.status) { esp_ota_abort(handle); return failure; }
  if (esp_ota_end(handle) != ESP_OK) return badImage;
  if (esp_ota_set_boot_partition(slot) != ESP_OK) return flashFailed;
  return {200, "Update verified. Oomi is restarting."};
}

#endif
}

bool beginSignedUpload() {
#ifdef OOMI_LOCAL_SIGNED_UPDATE
  if (local.active || !rollbackReady()) return false;
  local = {};
  mbedtls_md_init(&local.sha);
  return local.active = true;
#else
  return false;
#endif
}

bool writeSignedUpload(const uint8_t* data, size_t length) {
#ifdef OOMI_LOCAL_SIGNED_UPDATE
  if (!local.active) return false;
  if (!local.writing) {
    const size_t space = kHeaderSize - local.headerUsed;
    const size_t n = length < space ? length : space;
    memcpy(local.header + local.headerUsed, data, n);
    local.headerUsed += n;
    data += n;
    length -= n;
    if (local.headerUsed != kHeaderSize) return true;
    if (!startLocalImage()) return false;
  }
  if (!length) return true;
  if (length > local.remaining || mbedtls_md_update(&local.sha, data, length) ||
      esp_ota_write(local.handle, data, length) != ESP_OK) return false;
  local.remaining -= length;
  return true;
#else
  (void)data; (void)length;
  return false;
#endif
}

void abortSignedUpload() {
#ifdef OOMI_LOCAL_SIGNED_UPDATE
  if (!local.active) return;
  if (local.writing) esp_ota_abort(local.handle);
  mbedtls_md_free(&local.sha);
  local = {};
#endif
}

bool finishSignedUpload() {
#ifdef OOMI_LOCAL_SIGNED_UPDATE
  uint8_t digest[32];
  if (!local.writing || local.remaining || mbedtls_md_finish(&local.sha, digest) ||
      memcmp(digest, local.header + 12, sizeof(digest))) {
    abortSignedUpload();
    return false;
  }
  const auto result = esp_ota_end(local.handle);
  const auto* slot = local.slot;
  local.writing = false;
  abortSignedUpload();
  return result == ESP_OK && esp_ota_set_boot_partition(slot) == ESP_OK;
#else
  return false;
#endif
}

ReleaseResult checkOfficialRelease(unsigned long& version) {
  version = 0;
#ifdef OOMI_RELEASE_FEED
  if (!rollbackReady()) return {409, "Official updates need a confirmed rollback-capable startup."};
  Manifest manifest{};
  if (!verifiedManifest(manifest)) return {502, "Could not verify the official release. Check Wi-Fi and try again."};
  if (manifest.release <= OOMI_RELEASE_VERSION) return {200, "Oomi is up to date."};
  version = manifest.release;
  return {200, "An official update is available."};
#else
  return {503, "Official updates are not configured on this Oomi."};
#endif
}

ReleaseResult installOfficialRelease(unsigned long expectedVersion) {
#ifdef OOMI_RELEASE_FEED
  if (!rollbackReady()) return {409, "Official updates need a confirmed rollback-capable startup."};
  Manifest manifest{};
  if (!verifiedManifest(manifest)) return {502, "Could not verify the official release."};
  if (manifest.release != expectedVersion || manifest.release <= OOMI_RELEASE_VERSION)
    return {409, "The release changed. Check for updates again."};
  return stageFirmware(manifest);
#else
  (void)expectedVersion;
  return {503, "Official updates are not configured on this Oomi."};
#endif
}

void confirmOfficialStartup(bool ready) {
#if defined(OOMI_RELEASE_FEED) || defined(OOMI_LOCAL_SIGNED_UPDATE)
  static bool done = false;
  if (done) return;
  esp_ota_img_states_t state;
  if (esp_ota_get_state_partition(esp_ota_get_running_partition(), &state) != ESP_OK ||
      state != ESP_OTA_IMG_PENDING_VERIFY) { done = true; return; }
  if (ready) {
    done = esp_ota_mark_app_valid_cancel_rollback() == ESP_OK;
  }
  if (!done && millis() > 90000 && esp_ota_check_rollback_is_possible())
    esp_ota_mark_app_invalid_rollback_and_reboot();
#else
  (void)ready;
#endif
}
}
