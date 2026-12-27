// uses-cert: stamp-file GOLD 2D04-CB2D-FA54-FBA8
/// @file
/// Digests of the bytes the release sends to the Si4684, recorded on the
/// candidate v0.14.2 before any code of the trial image. Data only.
#pragma once

#include <cstdint>

namespace release_bytes {

/// CRC-32 of POWER_UP with the parameters of the command tests.
constexpr std::uint32_t kPowerUpDigest = 0xF9E45F0C;

/// CRC-32 of the SET_PROPERTY commands of the FM plan, in order.
constexpr std::uint32_t kFmPlanDigest = 0x786E0ED7;

/// CRC-32 of the SET_PROPERTY commands of the DAB plan, in order.
constexpr std::uint32_t kDabPlanDigest = 0x0C240701;

/// CRC-32 of DAB_TUNE_FREQ on every channel, automatic injection and
/// capacitor.
constexpr std::uint32_t kDabTuneDigest = 0x8DA407B4;

}  // namespace release_bytes
