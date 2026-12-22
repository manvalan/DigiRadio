// uses-cert: stamp-file GOLD 598A-8D09-420D-3777
/// @file
/// Values of the scan tests.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "core/quantity.hpp"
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

/// The fake band: opcodes and places of FM_TUNE_FREQ, FM_SEEK_START and
/// FM_RSQ_STATUS.
constexpr std::uint8_t kBandTuneOp = 0x30;
constexpr std::uint8_t kBandSeekOp = 0x31;
constexpr std::uint8_t kBandRsqOp = 0x32;
constexpr std::uint8_t kBandCancelArg = 0x02;
constexpr std::size_t kBandTuneLowAt = 2;
constexpr std::size_t kBandTuneHighAt = 3;
constexpr std::size_t kBandSeekFlagsAt = 2;
constexpr std::uint8_t kBandUpFlag = 0x02;
constexpr std::uint8_t kBandWrapFlag = 0x01;
constexpr unsigned kBandByteBits = 8;

/// Its FM_RSQ_STATUS reply: status byte and places of the fields.
constexpr std::uint8_t kBandCts = 0x80;
constexpr std::uint8_t kBandCtsStc = 0x81;
constexpr std::size_t kBandReplyBytes = 13;
constexpr std::size_t kBandFlagsAt = 6;
constexpr std::size_t kBandFreqLowAt = 7;
constexpr std::size_t kBandFreqHighAt = 8;
constexpr std::size_t kBandRssiAt = 10;
constexpr std::size_t kBandSnrAt = 11;
constexpr std::uint8_t kBandValidBit = 0x01;
constexpr std::uint8_t kBandLimitFlag = 0x80;

/// Ends of the band in chip units, and a station's usual signal.
constexpr std::uint16_t kBandBottomUnits = 8750;
constexpr std::uint16_t kBandTopUnits = 10800;
constexpr std::uint8_t kBandStrongRssi = 45;
constexpr std::uint8_t kBandStrongSnr = 30;

/// Time enough for any operation of the tests, and a bound of its turns.
constexpr core::Delay<core::ms> kAmpleBudget{600000};
constexpr std::size_t kMostTurns = 5000;

/// Stations of the band, in chip units, and in kHz.
constexpr std::uint16_t kLowStation = 8920;
constexpr std::uint16_t kMidStation = 9500;
constexpr std::uint16_t kHighStation = 10450;
constexpr std::int32_t kLowStationKhz = 89200;
constexpr std::int32_t kMidStationKhz = 95000;

/// RDS of the middle station: its PS, a part of it, a name nobody has,
/// and the looks its PS needs.
constexpr std::string_view kMidName = "Radio Uno";
constexpr std::string_view kMidPart = "uno";
constexpr std::string_view kAbsentName = "Nessuna";
constexpr std::size_t kLateLooks = 10;

/// Stations the first scan puts on the air.
constexpr std::size_t kThreeStations = 3;

/// A channel next to kMidStation; signals; a spacing of separate stations.
constexpr std::uint16_t kMidNeighbour = 9510;
constexpr std::int32_t kMidNeighbourKhz = 95100;
constexpr std::uint8_t kWeakerSnr = 20;
constexpr std::uint8_t kTooLowSnr = 5;
constexpr std::size_t kApartUnits = 20;

/// A seek that needs more looks than its short budget allows.
constexpr std::size_t kSlowLooks = 100;
constexpr core::Delay<core::ms> kShortBudget{200};

/// A name one byte too long.
constexpr std::string_view kTooLongName =
    "0123456789012345678901234567890123456789012345678";

/// Frequency of kSeekFoundReply.
constexpr std::int32_t kSeekFoundKhz = 98000;

}  // namespace radio_test
