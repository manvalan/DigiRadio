// uses-cert: stamp-file GOLD E59B-75C7-6046-F8A4
/// @file
/// Host tests of what the listener hears on program v6.

#include <algorithm>

#include <gtest/gtest.h>

#include "desk_bench.hpp"
#include "desk_test_constants.hpp"
#include "dsp/audio_constants.hpp"
#include "sound_test_constants.hpp"
#include "strip_test_constants.hpp"

namespace {

using namespace dsp::test;
using dsp::MixerInput;
using dsp::SourceIndex;
using dsp::TrimInput;

/// A level for an input.
// uses-cert: stamp GOLD 0257-0472-B25F-1C43
dsp::SetSourceTrim levelOf(TrimInput input, double decibels)
{
    return {input, *dsp::TrimGain::make(decibels)};
}

}  // namespace

/// A change of source closes the old input and opens the new one.
// uses-cert: stamp GOLD 2741-369B-F259-DDDE
TEST(ListeningDesk, ListeningCrossesToTheNewInput)
{
    DeskBench bench;
    ASSERT_TRUE(bench.desk.listen(SourceIndex::Bluetooth));
    EXPECT_EQ(bench.held(MixerInput::Radio), kWordClosedGain);
    EXPECT_EQ(bench.held(MixerInput::Bluetooth), kWordPassing);
    ASSERT_TRUE(bench.desk.listen(SourceIndex::Esp32));
    EXPECT_EQ(bench.held(MixerInput::Bluetooth), kWordClosedGain);
    EXPECT_EQ(bench.held(MixerInput::Esp32), kWordPassing);
}

/// The beep plays over the input heard, which stays as it is.
// uses-cert: stamp GOLD CFBD-602C-9109-F347
TEST(ListeningDesk, TheBeepTouchesNoInput)
{
    DeskBench bench;
    ASSERT_TRUE(bench.desk.listen(SourceIndex::Beep));
    EXPECT_TRUE(bench.words(kDeskRadioCell).empty());
    EXPECT_EQ(bench.words(kBeepPressedCellV6),
              std::vector<std::int32_t>{dsp::kBeepOn});
    EXPECT_EQ(bench.words(kDuckLeftCell),
              std::vector<std::int32_t>{kWordDucked});
}

/// Leaving the beep closes the gate, crosses and brings the programme up.
// uses-cert: stamp GOLD 44EE-36DE-6911-8081
TEST(ListeningDesk, LeavingTheBeepBringsTheProgrammeBack)
{
    DeskBench bench;
    ASSERT_TRUE(bench.desk.listen(SourceIndex::Beep));
    ASSERT_TRUE(bench.desk.listen(SourceIndex::Bluetooth));
    EXPECT_EQ(bench.words(kBeepPressedCellV6).back(), dsp::kBeepOff);
    EXPECT_EQ(bench.words(kDuckLeftCell).back(), kWordNotDucked);
    EXPECT_EQ(bench.held(MixerInput::Bluetooth), kWordPassing);
}

/// A cross that fails is brought back inside the same command, and the
/// programme does not stay ducked.
// uses-cert: stamp GOLD 194C-2176-B4E4-F246
TEST(ListeningDesk, AFailedCrossIsBroughtBackAtOnce)
{
    DeskBench bench;
    ASSERT_TRUE(bench.desk.listen(SourceIndex::Beep));
    bench.chip.bus.failOnCall(
        bench.chip.bus.writes().size() + kTransferInDeskCross);
    ASSERT_FALSE(bench.desk.listen(SourceIndex::Bluetooth));
    EXPECT_EQ(bench.held(MixerInput::Radio), kWordPassing);
    EXPECT_EQ(bench.held(MixerInput::Bluetooth), kWordClosedGain);
    EXPECT_EQ(bench.words(kDuckLeftCell).back(), kWordNotDucked);
}

/// The command after a repair that failed settles the old one, and its own
/// failure is brought back inside it too.
// uses-cert: stamp GOLD 9690-F7D7-244B-1FF1
TEST(ListeningDesk, AFailureWithAnOlderRepairPendingIsBroughtBackToo)
{
    DeskBench whole;
    DeskBench bench;
    for (DeskBench* desk : {&whole, &bench}) {
        desk->chip.bus.failOnCall(
            kTransferInDeskCross, kTransferInDeskRepair);
        ASSERT_FALSE(desk->desk.listen(SourceIndex::Bluetooth));
    }
    const std::size_t before = bench.chip.bus.writes().size();
    ASSERT_TRUE(whole.desk.listen(SourceIndex::Bluetooth));
    const std::size_t command = whole.chip.bus.writes().size() - before;
    bench.chip.bus.failOnCall(before + command);
    ASSERT_FALSE(bench.desk.listen(SourceIndex::Bluetooth));
    EXPECT_EQ(bench.held(MixerInput::Radio), kWordPassing);
    EXPECT_EQ(bench.held(MixerInput::Bluetooth), kWordClosedGain);
}

/// While the sources cross no input goes over where it starts or ends.
// uses-cert: stamp GOLD 6E00-F1D2-3B42-1109
TEST(ListeningDesk, NoInputEverPassesItsStartOrItsTarget)
{
    DeskBench bench;
    ASSERT_TRUE(bench.desk.trim(
        levelOf(TrimInput::Bluetooth, kDeskTrimDb)));
    ASSERT_TRUE(bench.desk.listen(SourceIndex::Bluetooth));
    for (const auto word : bench.words(kDeskRadioCell)) {
        EXPECT_LE(word, kWordPassing);
    }
    for (const auto word : bench.words(kDeskBluetoothCell)) {
        EXPECT_LE(word, kWordDeskTrim);
    }
    EXPECT_EQ(bench.held(MixerInput::Bluetooth), kWordDeskTrim);
}

/// The level of an input not heard is kept, and written when it is heard.
// uses-cert: stamp GOLD FAFF-33B4-EFDE-F28D
TEST(ListeningDesk, ATrimWaitsForItsInput)
{
    DeskBench bench;
    ASSERT_TRUE(bench.desk.trim(levelOf(TrimInput::Esp32, kDeskTrimDb)));
    EXPECT_TRUE(bench.chip.loaded().empty());
    EXPECT_EQ(bench.desk.levels().at(2).decibels(), kDeskTrimDb);
    ASSERT_TRUE(bench.desk.listen(SourceIndex::Esp32));
    EXPECT_EQ(bench.held(MixerInput::Esp32), kWordDeskTrim);
}

/// The level of the input heard is written at once; a failure keeps the one
/// it had.
// uses-cert: stamp GOLD 1058-C424-AD64-ACEE
TEST(ListeningDesk, ATrimOfTheListenedInputIsWrittenAtOnce)
{
    DeskBench bench;
    ASSERT_TRUE(bench.desk.trim(levelOf(TrimInput::Radio, kDeskTrimDb)));
    EXPECT_EQ(bench.held(MixerInput::Radio), kWordDeskTrim);
    bench.chip.bus.failOnCall(bench.chip.bus.writes().size() + 1);
    ASSERT_FALSE(bench.desk.trim(
        levelOf(TrimInput::Radio, kDeskOtherTrimDb)));
    EXPECT_EQ(bench.desk.levels().at(0).decibels(), kDeskTrimDb);
}

/// After a download the radio is heard again, at its level.
// uses-cert: stamp GOLD 1888-00BD-E4D1-3CA6
TEST(ListeningDesk, RestoreGivesTheRadioItsLevel)
{
    DeskBench bench;
    ASSERT_TRUE(bench.desk.trim(levelOf(TrimInput::Radio, kDeskTrimDb)));
    ASSERT_TRUE(bench.desk.listen(SourceIndex::Bluetooth));
    ASSERT_TRUE(bench.desk.restore());
    EXPECT_EQ(bench.held(MixerInput::Radio), kWordDeskTrim);
    ASSERT_TRUE(bench.desk.listen(SourceIndex::Bluetooth));
    EXPECT_EQ(bench.held(MixerInput::Radio), kWordClosedGain);
}

/// The image ships the radio open at 0 dB: nothing to write.
// uses-cert: stamp GOLD 0491-B5CE-9349-B766
TEST(ListeningDesk, RestoreAtTheShippedLevelWritesNothing)
{
    DeskBench bench;
    ASSERT_TRUE(bench.desk.restore());
    EXPECT_TRUE(bench.chip.log.empty());
}

/// With the core stopped nothing is written.
// uses-cert: stamp GOLD 3B89-C8C5-F3D5-71B9
TEST(ListeningDesk, AStoppedCoreIsNotWritten)
{
    DeskBench bench;
    bench.probe.stop();
    EXPECT_EQ(bench.desk.listen(SourceIndex::Bluetooth).error(),
              dsp::DspError::CoreNotRunning);
    EXPECT_TRUE(bench.chip.log.empty());
}
