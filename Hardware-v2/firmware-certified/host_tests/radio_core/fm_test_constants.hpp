// uses-cert: stamp-file GOLD 10EC-EFA6-AFF2-1CD1
/// @file
/// Values that the FM host tests expect, worked out from the datasheet
/// (AN649) and the legacy driver, not from the code under test.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace radio_test {

/// Band edges and middle, in kHz and in the 10 kHz units of the chip.
constexpr std::uint32_t kLowKhz = 87500;
constexpr std::uint32_t kMidKhz = 100000;
constexpr std::uint32_t kHighKhz = 108000;
constexpr std::uint16_t kMidChipUnits = 10000;

/// Outside the band, one channel away from each edge.
constexpr std::uint32_t kBelowBandKhz = 87400;
constexpr std::uint32_t kAboveBandKhz = 108100;

/// Inside the band but between two channels.
constexpr std::uint32_t kOffGridKhz = 100050;

/// Length of an FM_TUNE_FREQ command.
constexpr std::size_t kTuneLength = 7;

/// FM_TUNE_FREQ as the legacy driver sends it: opcode, ARG1, frequency low
/// and high byte (10 kHz units), antcap auto (two bytes), program id.
constexpr std::array<std::uint8_t, kTuneLength> kTuneLowBytes = {
    0x30, 0x00, 0x2E, 0x22, 0x00, 0x00, 0x00};
constexpr std::array<std::uint8_t, kTuneLength> kTuneMidBytes = {
    0x30, 0x00, 0x10, 0x27, 0x00, 0x00, 0x00};
constexpr std::array<std::uint8_t, kTuneLength> kTuneHighBytes = {
    0x30, 0x00, 0x30, 0x2A, 0x00, 0x00, 0x00};

/// FM_RSQ_STATUS with and without STCACK (ARG1 bit 0).
constexpr std::array<std::uint8_t, 2> kRsqKeepBytes = {0x32, 0x00};
constexpr std::array<std::uint8_t, 2> kRsqClearBytes = {0x32, 0x01};

}  // namespace radio_test
