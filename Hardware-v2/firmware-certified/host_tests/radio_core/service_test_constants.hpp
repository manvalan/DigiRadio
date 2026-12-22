// uses-cert: stamp-file GOLD DA53-519E-3750-14E8
/// @file
/// Values that the radio service tests expect. Every byte is synthetic.
#pragma once

#include <cstddef>
#include <cstdint>

namespace radio_test {

/// Opcodes of the tuner commands, from AN649.
constexpr std::uint8_t kSeenFmTune = 0x30;
constexpr std::uint8_t kSeenFmRsq = 0x32;
constexpr std::uint8_t kSeenServiceList = 0x80;
constexpr std::uint8_t kSeenStart = 0x81;
constexpr std::uint8_t kSeenStop = 0x82;
constexpr std::uint8_t kSeenDabTune = 0xB0;
constexpr std::uint8_t kSeenDigrad = 0xB2;
constexpr std::uint8_t kSeenEvents = 0xB3;

/// RESP4 flag of a new service list.
constexpr std::uint8_t kListNewsBit = 0x01;
constexpr std::uint8_t kSeenFreqList = 0xB8;

/// STCINT in STATUS0.
constexpr std::uint8_t kStcBit = 0x01;

/// Polls of the health by the second thread of the concurrency test.
constexpr std::size_t kConcurrentReads = 200;

}  // namespace radio_test
