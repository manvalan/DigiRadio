// uses-cert: stamp-file GOLD 54A6-D4A2-B2A8-8D74
/// @file
/// Cells of program v6 written by the audio controls, repeated on purpose.
/// Values only: no function lives here.
#pragma once

#include <cstdint>

namespace dsp::test {

constexpr std::uint16_t kSourceMuteLeftCellV6 = 175;
constexpr std::uint16_t kSourceMuteRightCellV6 = 159;
constexpr std::uint16_t kMasterVolLeftCellV6 = 1466;
constexpr std::uint16_t kMasterVolRightCellV6 = 1460;
constexpr std::uint16_t kLoudnessCellV6 = 1517;

/// Cell that opens the beep; 1.0 sounds it.
constexpr std::uint16_t kBeepPressedCellV6 = 51;

}  // namespace dsp::test
