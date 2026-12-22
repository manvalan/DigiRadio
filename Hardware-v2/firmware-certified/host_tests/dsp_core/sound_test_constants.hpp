// uses-cert: stamp-file GOLD E1E1-CAF4-0FC2-0413
/// @file
/// Expected cells and words of the sound and path commands, repeated as
/// literals on purpose.
#pragma once

#include <cstdint>

namespace dsp::test {

/// Bluetooth output mute cells of program v5.
constexpr std::uint16_t kOutputMuteLeftCell = 1202;
constexpr std::uint16_t kOutputMuteRightCell = 1174;

}  // namespace dsp::test
