// uses-cert: stamp-file GOLD D357-9CDD-B8D1-4843
/// @file
/// Values of the scan tests.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "fake_radio_spi.hpp"

namespace radio_test {

/// FM_SEEK_START up with wrap, down without: opcode, ARG1, ARG2 (SEEKUP,
/// WRAP), ARG3, ANTCAP automatic.
constexpr std::array<std::uint8_t, 6> kSeekUpWrapBytes = {
    0x31, 0x00, 0x03, 0x00, 0x00, 0x00};
constexpr std::array<std::uint8_t, 6> kSeekDownHaltBytes = {
    0x31, 0x00, 0x00, 0x00, 0x00, 0x00};

/// FM_RSQ_STATUS with CANCEL, and with STCACK.
constexpr std::array<std::uint8_t, 2> kSeekCancelBytes = {0x32, 0x02};
constexpr std::array<std::uint8_t, 2> kSeekClearBytes = {0x32, 0x01};

/// Replies of a seek: STC pending; found on 98.00 MHz; band limit.
constexpr std::array<std::uint8_t, 13> kSeekPendingReply = {
    0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x48, 0x26, 0x00, 0x0A, 0x0B, 0x00};
constexpr std::array<std::uint8_t, 13> kSeekFoundReply = {
    0x00, 0x81, 0x00, 0x00, 0x00, 0x00, 0x01,
    0x48, 0x26, 0x00, 0x2D, 0x1E, 0x00};
constexpr std::array<std::uint8_t, 13> kSeekLimitReply = {
    0x00, 0x81, 0x00, 0x00, 0x00, 0x00, 0x80,
    0x1C, 0x2A, 0x00, 0x05, 0x02, 0x00};

/// A name one byte too long.
constexpr std::string_view kTooLongName =
    "0123456789012345678901234567890123456789012345678";

/// Frequency of kSeekFoundReply.
constexpr std::int32_t kSeekFoundKhz = 98000;

}  // namespace radio_test
