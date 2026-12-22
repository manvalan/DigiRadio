// uses-cert: stamp-file GOLD 652B-D854-891E-D9B1
/// @file
/// Values of the broadcast text tests.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace radio_test {

/// CRC-32 of the UTF-8 of the 256 glyphs in byte order, computed from the
/// redsea table apart from the code under test.
inline constexpr std::uint32_t kEbuTableCrc = 0x0852F250;

/// Length of that UTF-8.
inline constexpr std::size_t kEbuTableBytes = 395;

/// "Citta" with the grave a of the table and trailing spaces.
inline constexpr std::array<std::uint8_t, 8> kCityBytes = {
    'C', 'i', 't', 't', 0x81, ' ', ' ', ' '};

/// What kCityBytes reads as.
inline constexpr std::string_view kCityText = "Citt\xC3\xA0";

/// More characters than a PS holds.
inline constexpr std::array<std::uint8_t, 10> kTooLongBytes = {
    'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J'};

/// What a PS keeps of kTooLongBytes.
inline constexpr std::string_view kTooLongKept = "ABCDEFGH";

/// Only spaces and control codes.
inline constexpr std::array<std::uint8_t, 4> kBlankBytes = {
    ' ', 0x00, 0x20, 0x01};

}  // namespace radio_test
