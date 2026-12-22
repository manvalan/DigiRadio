// uses-cert: stamp-file GOLD D730-3E11-63E7-D16F
/// @file
/// Values of the tests of the shared SPI host. This file holds values only.
#pragma once

#include <cstddef>
#include <cstdint>

namespace platform_test {

/// Longest frame of the chip that moves the shorter ones.
constexpr std::size_t kShortFrame = 64;
/// Longest frame of the other chip.
constexpr std::size_t kLongFrame = 128;
/// Clock of both chips of the rig.
constexpr std::int32_t kRigClockHz = 1000;
/// Frames each task of the race moves.
constexpr int kRaceFrames = 2000;
/// Frames between two power-ons.
constexpr int kFramesPerPowerOn = 16;

}  // namespace platform_test
