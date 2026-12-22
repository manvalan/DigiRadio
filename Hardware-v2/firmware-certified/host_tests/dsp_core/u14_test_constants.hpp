// uses-cert: stamp-file GOLD 9F69-AE5E-7885-7013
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

/// A byte that is not its own mirror image.
constexpr std::uint8_t kPatternByte = 0x29;

/// What the delay logs after a level change.
constexpr const char* kSettleLog = "delay.wait_us 25";

/// Cell write that fails in the bus error test, inside the first byte.
constexpr std::size_t kFailedCellWrite = 7;

}  // namespace dsp::test
