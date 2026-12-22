// uses-cert: stamp-file GOLD 5CB0-83BE-46AB-3815
/// @file
/// Expected values of the U14 host tests, kept here so that the test sources
/// hold no number.
#pragma once

#include <cstddef>
#include <cstdint>

namespace dsp::test {

/// Byte offsets damaged by the image tests: inside the header, the middle of
/// the program and the last byte of the footer.
constexpr std::size_t kImageHeaderByte = 5;
constexpr std::size_t kImageMiddleByte = 8000;
constexpr std::size_t kImageFooterByte = 15179;

/// Last address of the chip and the first one outside it.
constexpr std::int64_t kU14LastAddress = 0x1FFFF;
constexpr std::int64_t kU14PastAddress = 0x20000;

/// Status bytes: write in progress, latch set, half of the chip protected.
constexpr std::uint8_t kStatusAllSet = 0x0B;

}  // namespace dsp::test
