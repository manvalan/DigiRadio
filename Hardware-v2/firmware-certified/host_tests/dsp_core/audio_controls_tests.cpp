// uses-cert: stamp-file GOLD 3725-99BE-BB7A-71A3
/// @file
/// Host tests of the audio controls: volume ramp, mute and source.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "audio_bench.hpp"
#include "dsp/audio_controls.hpp"
#include "dsp/safeload.hpp"
#include "dsp/fixed_point.hpp"
#include "dsp_test_constants.hpp"
#include "v6_cell_test_constants.hpp"
#include "fakes.hpp"
#include "safeload_log.hpp"

namespace {

using Bench = dsp::test::AudioBench;
using dsp::test::loads;
using dsp::test::sourceMute;

/// Words the left volume cell received.
// uses-cert: stamp GOLD 5A7F-C031-02BF-4DD1
std::vector<std::int32_t> leftVolume(const Bench& bench)
{
    return dsp::test::wordsOf(bench.bus, dsp::test::kMasterVolLeftCellV6);
}

/// Checks that no word differs from the one before by more than a step.
// uses-cert: stamp GOLD 1282-B10F-99B0-3E88
void expectSmallSteps(std::int32_t from,
                      const std::vector<std::int32_t>& words,
                      double limit = dsp::test::kStepRatioLimit)
{
    double last = from;
    for (const std::int32_t word : words) {
        const double next = word;
        EXPECT_LE(std::max(next, last) / std::min(next, last), limit);
        last = next;
    }
}

/// The linear word of a gain in dB.
// uses-cert: stamp GOLD DBFC-A618-2DA0-43A7
std::int32_t wordFor(double db)
{
    return dsp::gainDbToFixed824(db).value_or(dsp::test::kSilenceWord);
}

/// Number of log entries equal to the wait of this length.
// uses-cert: stamp GOLD 999E-E336-3023-8B46
std::ptrdiff_t waits(const Bench& bench, std::uint32_t milliseconds)
{
    return std::count(bench.log.begin(), bench.log.end(),
                      "delay.wait " + std::to_string(milliseconds));
}

}  // namespace

/// -6 to -30 dB: monotonic steps of at most 3 dB that end on the target.
// uses-cert: stamp GOLD BE19-72F8-6E0C-0859
TEST(AudioVolume, RampDownIsMonotonicAndEndsOnTarget)
{
    Bench bench;
    ASSERT_TRUE(bench.controls.setVolume(dsp::test::kMidDb));
    const auto words = leftVolume(bench);
    ASSERT_EQ(words.size(), dsp::test::kStepsToMid);
    EXPECT_TRUE(std::is_sorted(words.rbegin(), words.rend()));
    expectSmallSteps(dsp::test::kStartWord, words);
    EXPECT_EQ(words.back(), wordFor(dsp::test::kMidDb));
    EXPECT_EQ(bench.controls.volumeDb(), dsp::test::kMidDb);
}

/// The loudness starts off: each step loads left and right with the same
/// word and leaves the loudness cell as the program ships it.
// uses-cert: stamp GOLD F7B7-9608-927A-2E88
TEST(AudioVolume, StepLoadsBothChannelsAndLeavesTheLoudness)
{
    Bench bench;
    ASSERT_TRUE(bench.controls.setVolume(dsp::test::kMidDb));
    const auto words = leftVolume(bench);
    EXPECT_EQ(words, dsp::test::wordsOf(
                         bench.bus, dsp::test::kMasterVolRightCellV6));
    EXPECT_TRUE(
        dsp::test::wordsOf(bench.bus, dsp::test::kLoudnessCellV6).empty());
    EXPECT_EQ(loads(bench).size(),
              words.size() * dsp::test::kSafeloadsPerStep);
}

/// With the loudness on, each step loads the loudness with its word too.
// uses-cert: stamp GOLD 04C2-045E-72EB-1FF2
TEST(AudioVolume, LoudnessOnFollowsEachStep)
{
    Bench bench;
    ASSERT_TRUE(bench.controls.setLoudness(dsp::LoudnessMode::On));
    ASSERT_TRUE(bench.controls.setVolume(dsp::test::kMidDb));
    const auto words = leftVolume(bench);
    auto loudness = dsp::test::wordsOf(bench.bus, dsp::test::kLoudnessCellV6);
    ASSERT_EQ(loudness.size(), words.size() + 1);
    loudness.erase(loudness.begin());
    EXPECT_EQ(words, loudness);
}

/// The wait is between steps, not after the last one.
// uses-cert: stamp GOLD BE85-5859-24A0-047E
TEST(AudioVolume, WaitsBetweenSteps)
{
    Bench bench;
    ASSERT_TRUE(bench.controls.setVolume(dsp::test::kMidDb));
    EXPECT_EQ(waits(bench, dsp::test::kStepWaitMs),
              dsp::test::kStepsToMid - 1);
    EXPECT_NE(bench.log.back(),
              "delay.wait " + std::to_string(dsp::test::kStepWaitMs));
}

/// Up to the limit of 0 dB, in small steps.
// uses-cert: stamp GOLD 7479-8400-798D-5F56
TEST(AudioVolume, RampUpReachesZeroDb)
{
    Bench bench;
    ASSERT_TRUE(bench.controls.setVolume(dsp::test::kFullDb));
    const auto words = leftVolume(bench);
    EXPECT_TRUE(std::is_sorted(words.begin(), words.end()));
    expectSmallSteps(dsp::test::kStartWord, words);
    EXPECT_EQ(words.back(), dsp::test::kUnityCell);
}

/// Above 0 dB and NaN are refused without a write.
// uses-cert: stamp GOLD 4BBA-C48D-C805-FC8C
TEST(AudioVolume, AboveTheTopAndNanAreRefused)
{
    Bench bench;
    for (const double db : {dsp::test::kAboveTopDb,
                            std::numeric_limits<double>::quiet_NaN(),
                            std::numeric_limits<double>::infinity()}) {
        const auto done = bench.controls.setVolume(db);
        ASSERT_FALSE(done);
        EXPECT_EQ(done.error(), dsp::DspError::BadArgument);
    }
    EXPECT_TRUE(bench.bus.writes().empty());
}

/// Below -80 dB the cells end at linear zero.
// uses-cert: stamp GOLD 0BAD-D181-2AB5-D7A7
TEST(AudioVolume, BelowTheFloorIsSilence)
{
    Bench bench;
    ASSERT_TRUE(bench.controls.setLoudness(dsp::LoudnessMode::On));
    ASSERT_TRUE(bench.controls.setVolume(dsp::test::kBelowFloorDb));
    EXPECT_EQ(leftVolume(bench).back(), dsp::test::kSilenceWord);
    EXPECT_EQ(dsp::test::wordsOf(bench.bus, dsp::test::kLoudnessCellV6).back(),
              dsp::test::kSilenceWord);
}

/// Out of silence the volume climbs from the floor, not in one jump.
// uses-cert: stamp GOLD D058-FC5B-9969-7E79
TEST(AudioVolume, LeavingSilenceStartsAtTheFloor)
{
    Bench bench;
    ASSERT_TRUE(bench.controls.setVolume(dsp::test::kBelowFloorDb));
    const auto before = leftVolume(bench).size();
    ASSERT_TRUE(bench.controls.setVolume(dsp::test::kMidDb));
    EXPECT_LE(leftVolume(bench)[before],
              wordFor(dsp::test::kFloorDb + dsp::test::kStepLimitDb));
}

/// The floor itself is still audible.
// uses-cert: stamp GOLD E054-F403-DC24-2B75
TEST(AudioVolume, TheFloorIsNotSilence)
{
    Bench bench;
    ASSERT_TRUE(bench.controls.setVolume(dsp::test::kFloorDb));
    EXPECT_EQ(leftVolume(bench).back(), wordFor(dsp::test::kFloorDb));
}

/// A bus error ends the ramp and only whole steps count.
// uses-cert: stamp GOLD 0846-DFF4-8365-4A11
TEST(AudioVolume, BusErrorStopsTheRamp)
{
    Bench bench;
    bench.bus.failOnCall(dsp::test::kVolumeReads
                         + dsp::test::kSecondStepRightTrigger);
    const auto done = bench.controls.setVolume(dsp::test::kMidDb);
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), dsp::DspError::Spi);
    EXPECT_EQ(bench.bus.writes().size(), dsp::test::kSecondStepRightTrigger);
    EXPECT_EQ(bench.controls.volumeDb(),
              dsp::test::kStartDb - dsp::test::kStepLimitDb);
}

/// After a half-written step no channel is raised to bring them together.
// uses-cert: stamp GOLD 396B-D1A9-5AD9-4BB6
TEST(AudioVolume, HalfWrittenStepIsRealignedDownwards)
{
    Bench bench;
    bench.bus.failOnCall(dsp::test::kVolumeReads
                         + dsp::test::kSecondStepRightTrigger);
    ASSERT_FALSE(bench.controls.setVolume(dsp::test::kMidDb));
    const auto before = leftVolume(bench).size();
    ASSERT_TRUE(bench.controls.setVolume(dsp::test::kBetweenStepsDb));
    const auto left = leftVolume(bench);
    ASSERT_GT(left.size(), before);
    EXPECT_EQ(left[before], left[before - 1]);
    EXPECT_EQ(left.back(), wordFor(dsp::test::kBetweenStepsDb));
}

/// The ramp starts from the volume the chip holds, not from the default.
// uses-cert: stamp GOLD 12F9-5DD4-C7A2-9D1A
TEST(AudioReadback, RampStartsFromTheChipVolume)
{
    Bench bench;
    const auto chip = wordFor(dsp::test::kChipDb);
    bench.chipHolds(chip, chip);
    ASSERT_TRUE(bench.controls.setVolume(dsp::test::kMidDb));
    const auto words = leftVolume(bench);
    ASSERT_FALSE(words.empty());
    EXPECT_LT(words.front(), chip);
    EXPECT_GE(words.front(),
              wordFor(dsp::test::kChipDb - dsp::test::kStepLimitDb));
    expectSmallSteps(chip, words);
    EXPECT_EQ(words.back(), wordFor(dsp::test::kMidDb));
}

/// A silent chip is raised from the floor in small steps.
// uses-cert: stamp GOLD 8596-3E07-B7CB-713D
TEST(AudioReadback, SilentChipRampsUpFromTheFloor)
{
    Bench bench;
    bench.chipHolds(dsp::test::kSilenceWord, dsp::test::kSilenceWord);
    ASSERT_TRUE(bench.controls.setVolume(dsp::test::kMidDb));
    const auto words = leftVolume(bench);
    ASSERT_FALSE(words.empty());
    EXPECT_LE(words.front(),
              wordFor(dsp::test::kFloorDb + dsp::test::kStepLimitDb));
    expectSmallSteps(words.front(), words,
                     dsp::test::kFloorStepRatioLimit);
    EXPECT_EQ(words.back(), wordFor(dsp::test::kMidDb));
}

/// A word under the audible range counts as silence.
// uses-cert: stamp GOLD EA6A-9FDD-02B8-13F8
TEST(AudioReadback, UnderTheFloorCountsAsSilence)
{
    Bench bench;
    bench.chipHolds(dsp::test::kUnderFloorWord, dsp::test::kUnderFloorWord);
    ASSERT_TRUE(bench.controls.setVolume(dsp::test::kFloorDb));
    EXPECT_EQ(leftVolume(bench),
              std::vector<std::int32_t>{wordFor(dsp::test::kFloorDb)});
}

/// Uneven channels are first brought to the lower one, even when that is
/// already the target.
// uses-cert: stamp GOLD 1B3A-E9E6-140C-00FC
TEST(AudioReadback, UnevenChannelsMeetAtTheLowerOne)
{
    const auto low = wordFor(dsp::test::kMidDb);
    const auto high = wordFor(dsp::test::kChipDb);
    for (const auto& [left, right] :
         {std::pair{low, high}, std::pair{high, low}}) {
        Bench bench;
        bench.chipHolds(left, right);
        ASSERT_TRUE(bench.controls.setVolume(dsp::test::kMidDb));
        EXPECT_EQ(leftVolume(bench), std::vector<std::int32_t>{low});
        EXPECT_EQ(dsp::test::wordsOf(bench.bus,
                                     dsp::test::kMasterVolRightCellV6),
                  std::vector<std::int32_t>{low});
    }
}

/// Every ramp reads again, so a chip reloaded in between is not jumped.
// uses-cert: stamp GOLD C3E5-7011-622E-6F84
TEST(AudioReadback, EveryRampReadsTheChipAgain)
{
    Bench bench;
    ASSERT_TRUE(bench.controls.setVolume(dsp::test::kMidDb));
    const auto before = leftVolume(bench).size();
    bench.chipHolds(dsp::test::kStartWord, dsp::test::kStartWord);
    ASSERT_TRUE(bench.controls.setVolume(dsp::test::kMidDb));
    ASSERT_GT(leftVolume(bench).size(), before);
    EXPECT_GE(leftVolume(bench)[before],
              wordFor(dsp::test::kStartDb - dsp::test::kStepLimitDb));
}

/// A failed read of either cell is returned and nothing is written.
// uses-cert: stamp GOLD C54F-67D6-7780-0185
TEST(AudioReadback, ReadErrorWritesNothing)
{
    for (const std::size_t call :
         {dsp::test::kFirstCall, dsp::test::kSecondCall}) {
        Bench bench;
        bench.bus.failOnCall(call);
        const auto done = bench.controls.setVolume(dsp::test::kMidDb);
        ASSERT_FALSE(done) << call;
        EXPECT_EQ(done.error(), dsp::DspError::Spi) << call;
        EXPECT_TRUE(bench.bus.writes().empty()) << call;
    }
}

/// A floating line or a volume above 0 dB proves a bad read: no write.
// uses-cert: stamp GOLD 0D46-3048-BDE7-0B4C
TEST(AudioReadback, ImplausibleReadWritesNothing)
{
    for (const std::int32_t word :
         {dsp::test::kFloatingWord, dsp::test::kHugeWord}) {
        for (const std::uint16_t cell : {dsp::test::kMasterVolLeftCellV6,
                                         dsp::test::kMasterVolRightCellV6}) {
            Bench bench;
            bench.preload(cell, word);
            const auto done = bench.controls.setVolume(dsp::test::kMidDb);
            ASSERT_FALSE(done) << word;
            EXPECT_EQ(done.error(), dsp::DspError::Unhealthy) << word;
            EXPECT_TRUE(bench.bus.writes().empty()) << word;
        }
    }
}

/// Mute loads zero and unmute unity on both source cells.
// uses-cert: stamp GOLD 5D46-1E8C-4381-9494
TEST(AudioMute, MuteAndUnmuteLoadTheSourceCells)
{
    Bench bench;
    ASSERT_TRUE(bench.controls.mute());
    EXPECT_EQ(loads(bench), sourceMute(dsp::test::kSilenceWord));
    Bench other;
    ASSERT_TRUE(other.controls.unmute());
    EXPECT_EQ(loads(other), sourceMute(dsp::test::kUnityCell));
}

/// Switching is mute, index, unmute, with time for the mute to slew.
// uses-cert: stamp GOLD C615-46CA-F7BF-DEAA
TEST(AudioSource, SelectMutesThenSwitchesThenUnmutes)
{
    Bench bench;
    ASSERT_TRUE(bench.controls.selectSource(dsp::SourceIndex::Bluetooth));
    auto expected = sourceMute(dsp::test::kSilenceWord);
    expected.push_back(
        {dsp::test::kBeepPressedCellV6, dsp::test::kSilenceWord});
    expected.push_back(
        {dsp::test::kSourceSelectCell, dsp::test::kBluetoothIndex});
    const auto unmute = sourceMute(dsp::test::kUnityCell);
    expected.insert(expected.end(), unmute.begin(), unmute.end());
    EXPECT_EQ(loads(bench), expected);
    EXPECT_EQ(waits(bench, dsp::test::kMuteWaitMs), 1);
}

/// The index of each source is the one of the DSP selector.
// uses-cert: stamp GOLD 1706-4D0A-27E2-3403
TEST(AudioSource, IndexesMatchTheSelector)
{
    const std::vector<std::pair<dsp::SourceIndex, std::int32_t>> cases{
        {dsp::SourceIndex::Radio, dsp::test::kRadioIndex},
        {dsp::SourceIndex::Bluetooth, dsp::test::kBluetoothIndex},
        {dsp::SourceIndex::Beep, dsp::test::kBeepIndex},
        {dsp::SourceIndex::Esp32, dsp::test::kEsp32Index}};
    for (const auto& [source, index] : cases) {
        Bench bench;
        ASSERT_TRUE(bench.controls.selectSource(source));
        EXPECT_EQ(dsp::test::wordsOf(bench.bus, dsp::test::kSourceSelectCell),
                  std::vector<std::int32_t>{index});
    }
}

/// Switching the source never lifts a mute asked by the user.
// uses-cert: stamp GOLD F775-F01B-FB64-6C71
TEST(AudioSource, SelectKeepsAUserMute)
{
    Bench bench;
    ASSERT_TRUE(bench.controls.mute());
    ASSERT_TRUE(bench.controls.selectSource(dsp::SourceIndex::Beep));
    for (const std::int32_t word : dsp::test::wordsOf(
             bench.bus, dsp::test::kSourceMuteLeftCellV6)) {
        EXPECT_EQ(word, dsp::test::kSilenceWord);
    }
}

/// A bus error while switching leaves the source muted.
// uses-cert: stamp GOLD 51E7-ECD5-C5D3-78E9
TEST(AudioSource, BusErrorLeavesTheSourceMuted)
{
    Bench bench;
    bench.bus.failOnCall(dsp::test::kThirdCall);
    EXPECT_FALSE(bench.controls.selectSource(dsp::SourceIndex::Esp32));
    EXPECT_EQ(bench.bus.writes().size(), dsp::test::kThirdCall);
}

/// With the core stopped no command touches the bus.
// uses-cert: stamp GOLD B525-D096-AC5D-DE98
TEST(AudioControls, NothingIsWrittenWhileTheCoreIsStopped)
{
    Bench bench;
    bench.run.stop();
    for (const auto& done :
         {bench.controls.setVolume(dsp::test::kMidDb), bench.controls.mute(),
          bench.controls.unmute(),
          bench.controls.selectSource(dsp::SourceIndex::Radio)}) {
        ASSERT_FALSE(done);
        EXPECT_EQ(done.error(), dsp::DspError::CoreNotRunning);
    }
    EXPECT_TRUE(bench.log.empty());
}

/// routeTo writes the index and the beep cell only: the caller mutes around
/// it.
// uses-cert: stamp GOLD 3DD7-E400-79FB-9F30
TEST(AudioSource, RouteDoesNotMute)
{
    Bench bench;
    ASSERT_TRUE(bench.controls.routeTo(dsp::SourceIndex::Bluetooth));
    EXPECT_EQ(dsp::test::wordsOf(bench.bus, dsp::test::kSourceMuteLeftCellV6),
              std::vector<std::int32_t>{});
}

/// With the core stopped routeTo does not touch the bus.
// uses-cert: stamp GOLD C233-E7CD-1CC9-B62A
TEST(AudioSource, RouteNeedsARunningCore)
{
    Bench bench;
    bench.run.stop();
    const auto done = bench.controls.routeTo(dsp::SourceIndex::Radio);
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), dsp::DspError::CoreNotRunning);
    EXPECT_TRUE(bench.log.empty());
}

/// +12 dB, the top of the app's range, is written and read back.
// uses-cert: stamp GOLD F8DB-265C-629C-B659
TEST(AudioVolume, TheTopIsTwelveDb)
{
    Bench bench;
    ASSERT_TRUE(bench.controls.setVolume(dsp::test::kTopDb));
    EXPECT_EQ(leftVolume(bench).back(), wordFor(dsp::test::kTopDb));
    const auto held = bench.controls.settings();
    ASSERT_TRUE(held);
    EXPECT_EQ(held->volumeDb, dsp::test::kTopDb);
}
