// uses-cert: stamp-file GOLD FDC3-0ED8-5A42-67FE
/// @file
/// Byte values that the radio host tests expect, copied from the datasheet
/// (AN649) and not from the code under test.
#pragma once

#include <array>
#include <cstdint>

namespace radio_test {

/// Crystal frequency of the board, 19.2 MHz.
constexpr std::uint32_t kXtalHz = 19200000;

/// Same frequency as little-endian bytes (0x0124F800).
constexpr std::array<std::uint8_t, 4> kXtalBytes = {0x00, 0xF8, 0x24, 0x01};

/// Crystal bias and trim used by the tests.
constexpr std::uint8_t kIbias = 72;
constexpr std::uint8_t kCtun = 5;

/// POWER_UP exactly as AN649 and the legacy driver send it with the values
/// above: opcode, ARG1, clock mode, bias, four crystal bytes, trim, fixed
/// byte, three zeros, 0x18, two zeros.
constexpr std::array<std::uint8_t, 16> kPowerUpBytes = {
    0x01, 0x00, 0x17, 72, 0x00, 0xF8, 0x24, 0x01,
    5,    0x10, 0x00, 0x00, 0x00, 0x18, 0x00, 0x00};

/// SET_PROPERTY of property 0x8002 to the value 0x1234, little-endian.
constexpr std::array<std::uint8_t, 6> kSetPropertyBytes = {
    0x13, 0x00, 0x02, 0x80, 0x34, 0x12};

/// Property id and value behind kSetPropertyBytes.
constexpr std::uint16_t kPropertyId = 0x8002;
constexpr std::uint16_t kPropertyValue = 0x1234;

/// Commands with no argument: opcode and ARG1 = 0.
constexpr std::array<std::uint8_t, 2> kLoadInitBytes = {0x06, 0x00};
constexpr std::array<std::uint8_t, 2> kBootBytes = {0x07, 0x00};
constexpr std::array<std::uint8_t, 2> kGetPartInfoBytes = {0x08, 0x00};
constexpr std::array<std::uint8_t, 2> kGetSysStateBytes = {0x09, 0x00};

/// Header of a host load: opcode 0x04 and three zeros.
constexpr std::array<std::uint8_t, 4> kHostLoadHeaderBytes = {
    0x04, 0x00, 0x00, 0x00};

/// Largest host load payload of AN649 (2044) and one more.
constexpr std::size_t kMaxPayload = 2044;
constexpr std::size_t kTooBigPayload = 2045;

/// Reply of a chip that is ready: lead-in, STATUS0 = CTS, STATUS1-3, two
/// payload bytes.
constexpr std::array<std::uint8_t, 7> kReadyReply = {
    0x00, 0x80, 0x01, 0x02, 0x03, 0xAA, 0xBB};

/// Reply of a chip that is not ready yet: CTS low.
constexpr std::array<std::uint8_t, 5> kBusyReply = {
    0x00, 0x00, 0x00, 0x00, 0x00};

/// Reply of a chip that refused the command: CTS and ERR_CMD.
constexpr std::array<std::uint8_t, 5> kRejectedReply = {
    0x00, 0xC0, 0x00, 0x00, 0x00};

/// Reply of a chip that does not answer: all ones, as when the bus floats.
constexpr std::array<std::uint8_t, 7> kMuteReply = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

/// STATUS1 of kReadyReply and the payload after the four status bytes.
constexpr std::uint8_t kStatus1 = 0x01;
constexpr std::array<std::uint8_t, 2> kReadyPayload = {0xAA, 0xBB};

/// A reply cut before STATUS3: lead-in and three bytes.
constexpr std::array<std::uint8_t, 4> kShortReply = {0x00, 0x80, 0x00, 0x00};

}  // namespace radio_test
