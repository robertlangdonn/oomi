#include "postcard_codec.h"

#include <array>
#include <cassert>
#include <string>

int main() {
  using namespace oomi::postcard;
  std::array<std::uint8_t, kBitmapBytes> output{};
  std::string allWhite(kHexCharacters, '0');
  assert(decodeHexBitmap(allWhite.c_str(), allWhite.size(), output.data(),
                         output.size()));
  for (const std::uint8_t value : output) assert(value == 0);

  allWhite[0] = 'a';
  allWhite[1] = '5';
  assert(decodeHexBitmap(allWhite.c_str(), allWhite.size(), output.data(),
                         output.size()));
  assert(output[0] == 0xA5);

  allWhite[9] = 'z';
  assert(!decodeHexBitmap(allWhite.c_str(), allWhite.size(), output.data(),
                          output.size()));
  assert(!decodeHexBitmap(allWhite.c_str(), allWhite.size() - 2, output.data(),
                          output.size()));
  assert(!decodeHexBitmap(nullptr, allWhite.size(), output.data(),
                          output.size()));
  return 0;
}
