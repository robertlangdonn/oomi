#pragma once
#include <cstddef>
#include <cstdint>

namespace oomi {
struct ReleaseResult {
  int status;
  const char* message;
};
ReleaseResult checkOfficialRelease(unsigned long& version);
ReleaseResult installOfficialRelease(unsigned long expectedVersion);
void confirmOfficialStartup(bool ready);
bool beginSignedUpload();
bool writeSignedUpload(const uint8_t* data, size_t length);
bool finishSignedUpload();
void abortSignedUpload();
unsigned long installedReleaseVersion();
}
