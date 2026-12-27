// uses-cert: stamp-file GOLD ED0E-4052-4C82-B72E
/// @file
/// Bytes and values of the tests of the trial image of the Si4684. Data
/// only.
#pragma once

#include <array>
#include <cstdint>

namespace trial_test {

/// A property anyone may write: FM_VALID_SNR_THRESHOLD.
constexpr std::uint16_t kFreeAddress = 0x3204;

/// Another free one: DAB_VALID_RSSI_TIME.
constexpr std::uint16_t kOtherAddress = 0xB200;

/// Values written in the tests.
constexpr std::uint16_t kWord = 0x1234;
constexpr std::uint16_t kOtherWord = 0x0005;

/// Addresses the trial image never writes, and one just past the last.
constexpr std::array<std::uint16_t, 6> kProtected{
    0x0000, 0x0001, 0x0200, 0x0201, 0x0202, 0x0800};
constexpr std::uint16_t kNextToProtected = 0x0203;

/// GET_PROPERTY of kFreeAddress: opcode, COUNT 1, id low byte first.
constexpr std::array<std::uint8_t, 4> kGetPropertyBytes{0x14, 0x01, 0x04,
                                                       0x32};

/// TEST_GET_RSSI: opcode and a zero argument.
constexpr std::array<std::uint8_t, 2> kTestGetRssiBytes{0xE5, 0x00};

/// A reply with CTS, then kWord low byte first (lead-in byte first).
constexpr std::array<std::uint8_t, 7> kWordReply{0x00, 0x80, 0x00, 0x00,
                                                 0x00, 0x34, 0x12};

/// A TEST_GET_RSSI reply of -1.5 dBuV: 0xFE80 in 8.8.
constexpr std::array<std::uint8_t, 7> kNegativeRssiReply{
    0x00, 0x80, 0x00, 0x00, 0x00, 0x80, 0xFE};
constexpr std::int16_t kNegativeRssiQ8 = -384;

/// A reply with CTS and one byte of payload: too short.
constexpr std::array<std::uint8_t, 6> kShortReply{0x00, 0x80, 0x00, 0x00,
                                                  0x00, 0x34};

}  // namespace trial_test
