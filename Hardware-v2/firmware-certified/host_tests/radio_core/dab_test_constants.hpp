// uses-cert: stamp-file GOLD B105-9D00-98AB-A0D5
/// @file
/// Values that the DAB host tests expect, written from the legacy driver
/// and the Band III plan, not from the code under test.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace radio_test {

/// First and last channel of the Band III plan.
constexpr std::size_t kFirstIndex = 0;
constexpr std::size_t kLastIndex = 37;
constexpr std::size_t kPastLastIndex = 38;
constexpr std::string_view kFirstName = "5A";
constexpr std::string_view kLastName = "13F";
constexpr std::uint32_t kFirstKhz = 174928;
constexpr std::uint32_t kLastKhz = 239200;

/// DAB_TUNE_FREQ of the last channel: opcode, injection 0, index 37, 0,
/// antenna capacitor 0 (automatic) as 16 bits.
constexpr std::array<std::uint8_t, 6> kTuneLastBytes = {
    0xB0, 0x00, 37, 0x00, 0x00, 0x00};

/// DAB_DIGRAD_STATUS with STC_ACK (bit 0) and without it.
constexpr std::array<std::uint8_t, 2> kDigradAckBytes = {0xB2, 0x01};
constexpr std::array<std::uint8_t, 2> kDigradKeepBytes = {0xB2, 0x00};

/// GET_DIGITAL_SERVICE_LIST of the DAB list (SERTYPE 0).
constexpr std::array<std::uint8_t, 2> kServiceListBytes = {0x80, 0x00};

/// A service and one of its components.
constexpr std::uint32_t kServiceId = 0x12345678;
constexpr std::uint32_t kComponentId = 0x0000ABCD;

/// START (0x81) and STOP (0x82) of that audio service: SERTYPE 0, two zero
/// bytes, service id and component id, little-endian.
constexpr std::array<std::uint8_t, 12> kStartBytes = {
    0x81, 0x00, 0x00, 0x00, 0x78, 0x56, 0x34, 0x12, 0xCD, 0xAB, 0x00, 0x00};
constexpr std::array<std::uint8_t, 12> kStopBytes = {
    0x82, 0x00, 0x00, 0x00, 0x78, 0x56, 0x34, 0x12, 0xCD, 0xAB, 0x00, 0x00};

/// DAB_SET_FREQ_LIST: 38 channels of 4 bytes after a 4-byte header.
constexpr std::size_t kFreqListSize = 156;

/// Header (0xB8, count, 0, 0) and the first frequency, 174928 kHz.
constexpr std::array<std::uint8_t, 8> kFreqListStart = {
    0xB8, 38, 0x00, 0x00, 0x50, 0xAB, 0x02, 0x00};

/// Last frequency, 239200 kHz.
constexpr std::array<std::uint8_t, 4> kFreqListEnd = {
    0x60, 0xA6, 0x03, 0x00};

}  // namespace radio_test
