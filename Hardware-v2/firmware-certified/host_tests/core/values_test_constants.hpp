// uses-cert: stamp-file GOLD 4178-3FD3-BB4D-ADE5
/// @file
/// Values used only by the tests of the common values and identifiers.
#pragma once

#include <array>
#include <cstdint>

namespace core_test {

/// Power-ups in a row, alternating alarm and person.
constexpr int kEpochSteps = 64;

/// Last OTA slot and the first number past it.
constexpr std::uint8_t kLastSlot = 1;
constexpr std::uint8_t kPastLastSlot = 2;

/// Ends of the TCP ports and the reserved one below.
constexpr std::uint16_t kReservedPort = 0;
constexpr std::uint16_t kFirstPort = 1;
constexpr std::uint16_t kLastPort = 65535;

/// Ends of the Wi-Fi channels and their neighbours.
constexpr std::uint8_t kNoChannel = 0;
constexpr std::uint8_t kFirstChannel = 1;
constexpr std::uint8_t kLastChannel = 13;
constexpr std::uint8_t kPastLastChannel = 14;

/// Ends of the task priorities and their neighbours.
constexpr std::uint8_t kIdlePriority = 0;
constexpr std::uint8_t kFirstPriority = 1;
constexpr std::uint8_t kLastPriority = 24;
constexpr std::uint8_t kPastLastPriority = 25;

/// Last CPU core and the first number past it.
constexpr std::uint8_t kLastCore = 1;
constexpr std::uint8_t kPastLastCore = 2;

/// Ends of the volumes and their neighbours, in tenths of a decibel.
constexpr std::int32_t kBelowQuietest = -801;
constexpr std::int32_t kQuietest = -800;
constexpr std::int32_t kLoudestStart = -300;
constexpr std::int32_t kPastLoudestStart = -299;
constexpr std::int32_t kLoudest = 120;
constexpr std::int32_t kPastLoudest = 121;

/// A UART controller.
constexpr std::uint8_t kSampleUart = 3;

/// An IPv4 address.
constexpr std::array<std::uint8_t, 4> kSampleIpv4{192, 168, 4, 1};

/// A step inside a partition, in bytes.
constexpr std::int64_t kSamplePartitionStep = 4096;

}  // namespace core_test
