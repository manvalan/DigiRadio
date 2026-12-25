// uses-cert: stamp-file GOLD 772A-87BB-2710-2D07
/// @file
/// Levels, words and counts of the tests of the v6 strip writers. Values
/// only: no function lives here.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"

namespace dsp::test {

constexpr core::Level<core::ddB> kStripClosed{-800};
constexpr core::Level<core::ddB> kStripUnity{0};
constexpr core::Level<core::ddB> kStripMinus1p5{-15};
constexpr core::Level<core::ddB> kStripMinus3{-30};
constexpr core::Level<core::ddB> kStripMinus6{-60};
constexpr core::Level<core::ddB> kStripPlus6{60};

/// The largest step of a strip gain, in tenths of a dB.
constexpr std::int32_t kStripLargestStep = 15;

/// Steps of a glide between closed and unity.
constexpr std::size_t kStepsClosedToUnity = 54;

/// Words of a mute cell and of a closed gain (-80 dB).
constexpr std::int32_t kWordMuted = 0;
constexpr std::int32_t kWordPassing = 0x01000000;
constexpr std::int32_t kWordClosedGain = 0x0000068E;

/// Cells loaded by two steps of a pair, or by a mute and one step.
constexpr std::size_t kCellsOfTwoPairs = 4;

/// Word of a section switch that is in.
constexpr std::int32_t kWordSectionIn = 1;

/// How a fake power switch logs a request.
constexpr const char* kLoggedPower = "power.set";

/// Waits of the strips, as the fake delay records them.
constexpr const char* kLoggedStepWait = "delay.wait 1";
constexpr const char* kLoggedMuteWait = "delay.wait 20";

/// Bus writes of a safeload of one cell and of two.
constexpr std::size_t kBusWritesOneCell = 3;
constexpr std::size_t kBusWritesTwoCells = 4;

}  // namespace dsp::test
