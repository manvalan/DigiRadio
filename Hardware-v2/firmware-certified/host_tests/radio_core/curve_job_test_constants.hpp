// uses-cert: stamp-file GOLD 1226-F4A8-B5C8-504E
/// @file
/// The commands and replies of the curve tests (AN649 pp. 63, 166 and
/// 212), written by hand and not taken from the code under test.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"

namespace radio_test {

/// DAB_TUNE_FREQ: opcode, FREQ_INDEX at 2, ANTCAP at 4-5 low byte first.
constexpr std::uint8_t kCurveTuneOp = 0xB0;
constexpr std::size_t kCurveTuneChannelAt = 2;
constexpr std::size_t kCurveTuneCapLowAt = 4;
constexpr std::size_t kCurveTuneCapHighAt = 5;

/// TEST_GET_RSSI and the places of its reply: STATUS0 at 1, RESP4-5 at 5-6.
constexpr std::uint8_t kCurveRssiOp = 0xE5;
constexpr std::size_t kCurveStatusAt = 1;
constexpr std::size_t kCurveStatusEnd = 5;
constexpr std::size_t kCurveRssiLowAt = 5;
constexpr std::size_t kCurveRssiHighAt = 6;
constexpr std::size_t kCurveReplyEnd = 7;
constexpr unsigned kCurveByteBits = 8;

/// STATUS0: CTS, and CTS with ERR_CMD.
constexpr std::uint8_t kCurveReady = 0x80;
constexpr std::uint8_t kCurveRefused = 0xC0;

/// The capacitors of one channel: 1, 5, ... 125.
constexpr std::size_t kCurveStepsPerChannel = 32;
constexpr std::uint16_t kCurveFirstCap = 1;
constexpr std::uint16_t kCurveCapStride = 4;
constexpr std::size_t kCurveReadsPerPoint = 3;

/// The curve of the tests: 40 dBuV at the peak, 1 dB less every 4 steps
/// away from it; the peak is at 13 on 6D and at 5 on 12A.
constexpr std::int32_t kCurvePeakQ8 = 10240;
constexpr std::int32_t kCurveSlopeQ8 = 64;
constexpr std::uint16_t kPeakOn6D = 13;
constexpr std::uint16_t kPeakOn12A = 5;

/// The reading refused in the refusal test, counted from 1.
constexpr std::size_t kRefusedReading = 4;

/// A budget that a curve outlasts.
constexpr core::Delay<core::ms> kCurveShortBudget{50};

}  // namespace radio_test
