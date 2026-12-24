// uses-cert: stamp-file GOLD C3C8-944D-80E2-AAC9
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

/// Inside the band but between two channels of the 50 kHz grid.
constexpr std::uint32_t kOffGridKhz = 100020;

/// Italian station on the 50 kHz grid (101.55 MHz): must be tunable.
constexpr std::uint32_t kHalfChannelKhz = 101550;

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

/// The middle channel with ANTCAP 128, low byte first, and the limits.
constexpr std::uint16_t kForcedAntCap = 128;
constexpr std::uint16_t kAntCapPastMax = 129;
constexpr std::array<std::uint8_t, kTuneLength> kTuneMidForcedBytes = {
    0x30, 0x00, 0x10, 0x27, 0x80, 0x00, 0x00};

/// FM_RSQ_STATUS with and without STCACK (ARG1 bit 0).
constexpr std::array<std::uint8_t, 2> kRsqKeepBytes = {0x32, 0x00};
constexpr std::array<std::uint8_t, 2> kRsqClearBytes = {0x32, 0x01};

/// Lead-in, four status bytes and RESP4 to RESP11.
constexpr std::size_t kRsqReplyLength = 13;

/// Weak channel, all signed fields negative: STATUS0 = CTS | STCINT, then
/// RESP4, RESP5 = VALID, READFREQ 10000, FREQOFF -3, RSSI -5, SNR -2,
/// MULT 17.
constexpr std::array<std::uint8_t, kRsqReplyLength> kRsqReply = {
    0x00, 0x81, 0x00, 0x00, 0x00, 0x00, 0x01,
    0x10, 0x27, 0xFD, 0xFB, 0xFE, 0x11};

/// Values carried by kRsqReply.
constexpr std::int8_t kRsqRssi = -5;
constexpr std::int8_t kRsqSnr = -2;
constexpr std::int16_t kRsqOffsetPpm = -6;
constexpr std::uint8_t kRsqMultipath = 17;

/// Reply that ends at SNR, so without multipath: not VALID, AFCRL set,
/// READFREQ 8750 (87.5 MHz), FREQOFF -128, RSSI 45, SNR 30.
constexpr std::array<std::uint8_t, kRsqReplyLength - 1> kRsqRailReply = {
    0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x02,
    0x2E, 0x22, 0x80, 0x2D, 0x1E};

/// Values carried by kRsqRailReply.
constexpr std::int8_t kRailRssi = 45;
constexpr std::int8_t kRailSnr = 30;
constexpr std::int16_t kRailOffsetPpm = -256;

/// Reply cut before SNR.
constexpr std::array<std::uint8_t, kRsqReplyLength - 2> kRsqShortReply = {
    0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x01, 0x10, 0x27, 0x00, 0x20};

/// Full-length reply read before CTS rose.
constexpr std::array<std::uint8_t, kRsqReplyLength> kRsqBusyReply = {};

}  // namespace radio_test
