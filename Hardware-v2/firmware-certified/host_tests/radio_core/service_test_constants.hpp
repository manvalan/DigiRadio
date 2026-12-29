// uses-cert: stamp-file GOLD D7FF-58DA-2813-B1FC
/// @file
/// Values that the radio service tests expect. Every byte is synthetic.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace radio_test {

/// Opcodes of the tuner commands, from AN649.
constexpr std::uint8_t kSeenFmTune = 0x30;
constexpr std::uint8_t kSeenFmRsq = 0x32;
constexpr std::uint8_t kSeenFmAcf = 0x33;
constexpr std::uint8_t kSeenFmRds = 0x34;

/// FM_RDS_STATUS with one group of PI 0x5204 left to read.
constexpr std::array<std::uint8_t, 21> kRdsNamedPi = {
    0, 0x80, 0, 0, 0, 0, 0x02, 0, 0, 0, 0, 1, 0, 0x04, 0x52};
constexpr std::uint8_t kSeenServiceList = 0x80;
constexpr std::uint8_t kSeenStart = 0x81;
constexpr std::uint8_t kSeenStop = 0x82;
constexpr std::uint8_t kSeenDabTune = 0xB0;
constexpr std::uint8_t kSeenDigrad = 0xB2;
constexpr std::uint8_t kSeenEvents = 0xB3;
constexpr std::uint8_t kSeenData = 0x84;

/// RESP4 flag of a new service list.
constexpr std::uint8_t kListNewsBit = 0x01;
constexpr std::uint8_t kSeenFreqList = 0xB8;

/// STCINT in STATUS0.
constexpr std::uint8_t kStcBit = 0x01;

/// Polls of the health by the second thread of the concurrency test.
constexpr std::size_t kConcurrentReads = 200;

/// Places of the FREQOFF, RSSI and SNR bytes in the FM_RSQ_STATUS reply.
constexpr std::size_t kRsqStepsAt = 9;
constexpr std::size_t kRsqStrengthAt = 10;
constexpr std::size_t kRsqNoiseAt = 11;

/// Signal of a station good enough for a measure.
constexpr std::uint8_t kStrongRssi = 45;
constexpr std::uint8_t kStrongSnr = 30;

/// Places of the frequency in FM_TUNE_FREQ, and the bits of its low byte.
constexpr std::size_t kTuneLowAt = 2;
constexpr std::size_t kTuneHighAt = 3;
constexpr unsigned kByteBits = 8;

}  // namespace radio_test
