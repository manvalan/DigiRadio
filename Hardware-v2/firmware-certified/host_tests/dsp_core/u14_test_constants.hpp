// uses-cert: stamp-file GOLD F578-4849-10D1-FB17
/// @file
/// Expected values of the U14 host tests, kept here so that the test sources
/// hold no number.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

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

/// Commands on the wire (DS20001836J), written out on purpose.
inline const std::vector<std::uint8_t> kRdidCommand{0xAB, 0, 0, 0};
inline const std::vector<std::uint8_t> kStatusCommand{0x05};
inline const std::vector<std::uint8_t> kReadLastCommand{
    0x03, 0x01, 0xFF, 0xFF};

/// Bytes of a line nobody drives.
constexpr std::uint8_t kSilentLineLow = 0x00;
constexpr std::uint8_t kSilentLineHigh = 0xFF;

}  // namespace dsp::test
