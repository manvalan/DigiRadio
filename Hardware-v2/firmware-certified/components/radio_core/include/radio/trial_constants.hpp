// uses-cert: stamp-file GOLD E3EC-99DC-C1B2-76CA
/// @file
/// Values of the trial image of the Si4684: the properties it never writes
/// and how many writes it keeps. Data only.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace radio {

/// Properties the trial image reads but never writes: the interrupts
/// (0x0000, 0x0001), the digital audio output (0x0200 to 0x0202) and
/// 0x0800, which the firmware relies on as the plan sets them.
constexpr std::array<std::uint16_t, 6> kProtectedProperties{
    0x0000, 0x0001, 0x0200, 0x0201, 0x0202, 0x0800};

/// Writes kept for each band, to send again after its plan.
constexpr std::size_t kTrialWritesPerBand = 16;

}  // namespace radio
