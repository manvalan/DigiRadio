// uses-cert: stamp-file GOLD 5C06-1B80-2E9C-416B
/// @file
/// Bytes and values of the tests of the trial image of the Si4684. Data
/// only.
#pragma once

#include <array>
#include <cstdint>

namespace trial_test {

/// A free address that neither plan writes, so that the fake chip holds a
/// value there only when the trial wrote it.
constexpr std::uint16_t kFreeAddress = 0x7000;

/// Another free one: DAB_VALID_RSSI_TIME.
constexpr std::uint16_t kOtherAddress = 0xB200;

/// Values written in the tests.
constexpr std::uint16_t kWord = 0x1234;
constexpr std::uint16_t kOtherWord = 0x0005;

/// Addresses the trial image never writes, and one just past the last.
constexpr std::array<std::uint16_t, 6> kProtected{
    0x0000, 0x0001, 0x0200, 0x0201, 0x0202, 0x0800};
constexpr std::uint16_t kNextToProtected = 0x0203;

/// SET_PROPERTY of kWord at kFreeAddress: opcode, zero, id and value,
/// low byte first.
constexpr std::array<std::uint8_t, 6> kSetFreeWordBytes{0x13, 0x00, 0x00,
                                                       0x70, 0x34, 0x12};

/// GET_PROPERTY of kFreeAddress: opcode, COUNT 1, id low byte first.
constexpr std::array<std::uint8_t, 4> kGetPropertyBytes{0x14, 0x01, 0x00,
                                                       0x70};

/// TEST_GET_RSSI: opcode and a zero argument.
constexpr std::array<std::uint8_t, 2> kTestGetRssiBytes{0xE5, 0x00};

/// A reply with CTS, then kWord low byte first (lead-in byte first).
constexpr std::array<std::uint8_t, 7> kWordReply{0x00, 0x80, 0x00, 0x00,
                                                 0x00, 0x34, 0x12};

/// A TEST_GET_RSSI reply of -1.5 dBuV: 0xFE80 in 8.8.
constexpr std::array<std::uint8_t, 7> kNegativeRssiReply{
    0x00, 0x80, 0x00, 0x00, 0x00, 0x80, 0xFE};
constexpr std::int16_t kNegativeRssiQ8 = -384;
constexpr std::uint16_t kNegativeRssiBits = 0xFE80;

/// A reply with CTS and one byte of payload: too short.
constexpr std::array<std::uint8_t, 6> kShortReply{0x00, 0x80, 0x00, 0x00,
                                                  0x00, 0x34};

/// Opcodes the fake chip is told to answer.
constexpr std::uint8_t kSetPropertyOp = 0x13;
constexpr std::uint8_t kGetPropertyOp = 0x14;
constexpr std::uint8_t kTestGetRssiOp = 0xE5;

/// A reply of the chip with CTS and nothing else, lead-in byte first.
constexpr std::array<std::uint8_t, 5> kAcceptedReply{0x00, 0x80, 0x00,
                                                     0x00, 0x00};

/// A reply of a chip that refused the command: CTS and ERR_CMD.
constexpr std::array<std::uint8_t, 5> kRefusedReply{0x00, 0xC0, 0x00,
                                                    0x00, 0x00};

/// A FAST_DECT above the threshold of 4.
constexpr std::uint8_t kFastDetect = 7;

/// First address of a run of free ones, to fill a band.
constexpr std::uint16_t kFillFrom = 0x7100;

/// SNR and CNR told apart, in dB.
constexpr std::int16_t kSignalSnr = 11;
constexpr std::int16_t kSignalCnr = 23;

/// A carrier offset of an FM channel, in ppm.
constexpr std::int32_t kFreqOffset = -9;

}  // namespace trial_test
