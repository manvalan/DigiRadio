// uses-cert: stamp-file GOLD C0FC-F906-D836-0AAB
/// @file
/// Byte values that the radio host tests expect, copied from the datasheet
/// (AN649) and not from the code under test.
#pragma once

#include <array>
#include <cstdint>

namespace radio_test {

/// Crystal frequency of the board, 19.2 MHz.
constexpr std::int32_t kXtalHz = 19200000;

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

/// POWER_UP extras of the factory (AN649 and legacy v2): IBIAS_RUN,
/// TR_SIZE, ARG9.
constexpr std::uint8_t kFactoryRunBias = 0x18;
constexpr std::uint8_t kFactoryTrSize = 7;
constexpr std::uint8_t kFactoryArg9 = 0x10;

/// POWER_UP extras of a trial: half of IBIAS, TR_SIZE 9, ARG9 0x11.
constexpr std::uint8_t kTrialRunBias = 36;
constexpr std::uint8_t kTrialTrSize = 9;
constexpr std::uint8_t kTrialArg9 = 0x11;

/// POWER_UP with the crystal values above and the trial extras.
constexpr std::array<std::uint8_t, 16> kTrialPowerUpBytes = {
    0x01, 0x00, 0x19, 72, 0x00, 0xF8, 0x24, 0x01,
    5,    0x11, 0x00, 0x00, 0x00, 36,   0x00, 0x00};

/// IBIAS and CTUN of a trial, both away from the factory ones above.
constexpr std::uint8_t kTrialIbias = 80;
constexpr std::uint8_t kTrialCtun = 6;

/// POWER_UP of a trial that sets all five values: IBIAS 80, CTUN 6 and
/// the trial extras.
constexpr std::array<std::uint8_t, 16> kFullTrialPowerUpBytes = {
    0x01, 0x00, 0x19, 80,   0x00, 0xF8, 0x24, 0x01,
    6,    0x11, 0x00, 0x00, 0x00, 36,   0x00, 0x00};

/// First values past the top of IBIAS_RUN (0-127) and TR_SIZE (0-15).
constexpr std::uint8_t kRunBiasTooHigh = 128;
constexpr std::uint8_t kTrSizeTooHigh = 16;

/// SET_PROPERTY of the FM varactor slope (0x1710 = 0xEDB5), every field
/// little-endian.
constexpr std::array<std::uint8_t, 6> kSetPropertyBytes = {
    0x13, 0x00, 0x10, 0x17, 0xB5, 0xED};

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
