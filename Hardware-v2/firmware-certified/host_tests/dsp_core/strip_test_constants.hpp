// uses-cert: stamp-file GOLD 9B08-E522-2B33-6DDB
/// @file
/// Levels, words and counts of the tests of the v6 strip writers. Values
/// only: no function lives here.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"

namespace dsp::test {

constexpr core::Level<core::ddB> kStripClosed{-800};
constexpr core::Level<core::ddB> kStripUnity{0};
constexpr core::Level<core::ddB> kStripMinus3{-30};
constexpr core::Level<core::ddB> kStripMinus6{-60};
constexpr core::Level<core::ddB> kStripPlus6{60};

/// A gain whose way to closed is a whole number of largest steps.
constexpr core::Level<core::ddB> kStripQuiet{-350};
constexpr std::int32_t kStepsQuietToClosed = 15;

/// A transfer in the middle of a fade at unity, and one of the settle after
/// it.
constexpr std::size_t kTransferMidFade = 100;
constexpr std::size_t kTransferInSettle = 20;

/// The largest step of a strip gain, in tenths of a dB: the 3 dB of the
/// steps of the speaker volume.
constexpr std::int32_t kStripLargestStep = 30;

/// Steps of a glide between closed and unity.
constexpr std::size_t kStepsClosedToUnity = 27;

/// The last transfer of the fade between two inputs at unity: four cells a
/// step, three writes a cell.
constexpr std::size_t kTransferLastOfUnityFade = 324;

/// The first ten gains, in tenths of a dB, of a glide from unity to closed.
constexpr std::array<std::int32_t, 10> kTenthsFallToStepTen{
    -29, -58, -87, -116, -145, -174, -203, -232, -261, -290};

/// Every gain, in tenths of a dB, of a glide from closed back to unity.
constexpr std::array<std::int32_t, 27> kTenthsRiseFromClosed{-771, -742,
    -713, -684, -655, -626, -597, -568, -539, -510, -480, -450, -420,
    -390, -360, -330, -300, -270, -240, -210, -180, -150, -120, -90, -60,
    -30, 0};

/// The transfers that trigger the tenth step of the left cell of the radio
/// input, going down, and of the Bluetooth one, going up, in a change from
/// the radio scene to the Bluetooth one.
constexpr std::size_t kTransferRadioFallStepTen = 57;
constexpr std::size_t kTransferBluetoothRiseStepTen = 219;

/// A step in the middle of a glide between closed and unity.
constexpr std::size_t kGlideMiddleStep = 10;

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

/// Bus writes of one step of a pair whose cells are not neighbours.
constexpr std::size_t kBusWritesOnePairStep = 2 * kBusWritesOneCell;

}  // namespace dsp::test
