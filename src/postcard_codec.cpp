#include "postcard_codec.h"

namespace oomi::postcard {
namespace {

int decodeNibble(char value) {
  if (value >= '0' && value <= '9') return value - '0';
  if (value >= 'a' && value <= 'f') return value - 'a' + 10;
  if (value >= 'A' && value <= 'F') return value - 'A' + 10;
  return -1;
}

}  // namespace

bool decodeHexBitmap(const char* input, std::size_t inputLength,
                     std::uint8_t* output, std::size_t outputLength) {
  if (input == nullptr || output == nullptr || inputLength != kHexCharacters ||
      outputLength != kBitmapBytes) {
    return false;
  }

  for (std::size_t index = 0; index < kBitmapBytes; ++index) {
    const int high = decodeNibble(input[index * 2]);
    const int low = decodeNibble(input[index * 2 + 1]);
    if (high < 0 || low < 0) return false;
    output[index] = static_cast<std::uint8_t>((high << 4) | low);
  }
  return true;
}

}  // namespace oomi::postcard
