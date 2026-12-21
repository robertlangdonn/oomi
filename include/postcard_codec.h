#pragma once

#include <cstddef>
#include <cstdint>

namespace oomi::postcard {

constexpr std::size_t kWidth = 296;
constexpr std::size_t kHeight = 128;
constexpr std::size_t kBytesPerRow = kWidth / 8;
constexpr std::size_t kBitmapBytes = kBytesPerRow * kHeight;
constexpr std::size_t kHexCharacters = kBitmapBytes * 2;

bool decodeHexBitmap(const char* input, std::size_t inputLength,
                     std::uint8_t* output, std::size_t outputLength);

}  // namespace oomi::postcard
