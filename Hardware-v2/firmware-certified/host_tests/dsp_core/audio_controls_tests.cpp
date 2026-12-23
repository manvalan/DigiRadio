// uses-cert: stamp-file GOLD 38A0-45ED-1DC9-5CFF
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

#include "dsp/audio_controls.hpp"
#include "dsp/cell_read.hpp"
#include "dsp/safeload.hpp"
#include "dsp/fixed_point.hpp"
#include "dsp_test_constants.hpp"
#include "fakes.hpp"
#include "safeload_log.hpp"
#include "sound_test_constants.hpp"

namespace {

/// The controls on fake ports, on a chip with the export volume.
// uses-cert: stamp GOLD 1F7C-3551-5922-A12B
struct Bench {
    /// Shared call log.
    dsp::fakes::CallLog log;
    /// Recording bus.
    dsp::fakes::FakeAdauBus bus{log};
    /// Recording delay.
    dsp::fakes::FakeDelay delay{log};
    /// Core that runs until stopped.
    dsp::fakes::FakeCoreProbe run;
    /// Controls under test.
    dsp::AudioControls controls{{bus, delay, run}};

    /// Loads both volume cells with the export default.
    // uses-cert: stamp GOLD 234E-A360-F05D-4030
    Bench() { chipHolds(dsp::test::kStartWord, dsp::test::kStartWord); }

    /// Puts words in the two master volume cells of the chip.
    // uses-cert: stamp GOLD DF15-F3A7-D06D-AE33
    void chipHolds(std::int32_t left, std::int32_t right)
    {
        preload(dsp::test::kMasterVolLeftCell, left);
        preload(dsp::test::kMasterVolRightCell, right);
    }

    /// Puts one word in a cell.
    // uses-cert: stamp GOLD 8299-98F1-88D3-3F3E
    void preload(std::uint16_t cell, std::int32_t word)
    {
        const auto bytes = dsp::cellBytes(word);
        bus.preload(cell, {bytes.begin(), bytes.end()});
    }
};

/// Words the left volume cell received.
// uses-cert: stamp GOLD 4799-957D-2D8D-66C1
std::vector<std::int32_t> leftVolume(const Bench& bench)
{
    return dsp::test::wordsOf(bench.bus, dsp::test::kMasterVolLeftCell);
}

/// The words of the two source mute cells.
// uses-cert: stamp GOLD F663-5FFD-5348-DF21
std::vector<std::int32_t> sourceCells(Bench& bench)
{
    return {dsp::readCellWord(bench.bus, dsp::test::kSourceMuteLeftCell)
                .value(),
        dsp::readCellWord(bench.bus, dsp::test::kSourceMuteRightCell)
            .value()};
}

/// Both source mute cells letting the signal through.
// uses-cert: stamp GOLD A7FD-6F1A-77E6-C3B0
std::vector<std::int32_t> openCells()
{
    return {dsp::test::kUnityCell, dsp::test::kUnityCell};
}

/// Checks that no word differs from the one before by more than a step.
// uses-cert: stamp GOLD B8FA-7AD4-9DC5-3804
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
// uses-cert: stamp GOLD E49B-1921-2393-F9C6
std::int32_t wordFor(double db)
{
    return dsp::gainDbToFixed824(db).value_or(dsp::test::kSilenceWord);
}

/// Number of log entries equal to the wait of this length.
// uses-cert: stamp GOLD 621A-CC11-2529-0716
std::ptrdiff_t waits(const Bench& bench, std::uint32_t milliseconds)
{
    return std::count(bench.log.begin(), bench.log.end(),
                      "delay.wait " + std::to_string(milliseconds));
}

/// Every cell load of the bench, as (cell, word).
// uses-cert: stamp GOLD 0BF1-66DF-9E46-41BB
std::vector<dsp::test::Loaded> loads(const Bench& bench)
{
    return dsp::test::loadedCells(bench.bus);
}

/// The loads that mute or unmute both source cells with a word.
// uses-cert: stamp GOLD A5FC-8A3F-0920-2C89
std::vector<dsp::test::Loaded> sourceMute(std::int32_t word)
{
    return {{dsp::test::kSourceMuteLeftCell, word},
            {dsp::test::kSourceMuteRightCell, word}};
}

}  // namespace

/// -6 to -30 dB: monotonic steps of at most 3 dB that end on the target.
// uses-cert: stamp GOLD B0D4-AA6B-8E5E-0FA3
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

/// Each step loads left, right and loudness with the same word.
// uses-cert: stamp GOLD B0E3-E603-87E3-EE8F
TEST(AudioVolume, StepLoadsBothChannelsAndLoudness)
{
    Bench bench;
    ASSERT_TRUE(bench.controls.setVolume(dsp::test::kMidDb));
    const auto words = leftVolume(bench);
    EXPECT_EQ(words, dsp::test::wordsOf(
                         bench.bus, dsp::test::kMasterVolRightCell));
    EXPECT_EQ(words,
              dsp::test::wordsOf(bench.bus, dsp::test::kLoudnessCell));
    EXPECT_EQ(loads(bench).size(),
              words.size() * dsp::test::kSafeloadsPerStep);
}

/// The wait is between steps, not after the last one.
// uses-cert: stamp GOLD 441C-BED0-FFDF-CCFD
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
// uses-cert: stamp GOLD 0687-3B61-86B1-0EC5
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
// uses-cert: stamp GOLD 4475-91E3-59D0-C07F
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
// uses-cert: stamp GOLD 4B78-2A6E-359B-54B6
TEST(AudioVolume, BelowTheFloorIsSilence)
{
    Bench bench;
    ASSERT_TRUE(bench.controls.setVolume(dsp::test::kBelowFloorDb));
    EXPECT_EQ(leftVolume(bench).back(), dsp::test::kSilenceWord);
    EXPECT_EQ(dsp::test::wordsOf(bench.bus, dsp::test::kLoudnessCell).back(),
              dsp::test::kSilenceWord);
}

/// Out of silence the volume climbs from the floor, not in one jump.
// uses-cert: stamp GOLD F5F2-8C3C-B241-8B34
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
// uses-cert: stamp GOLD 099C-2456-23A3-5F0C
TEST(AudioVolume, TheFloorIsNotSilence)
{
    Bench bench;
    ASSERT_TRUE(bench.controls.setVolume(dsp::test::kFloorDb));
    EXPECT_EQ(leftVolume(bench).back(), wordFor(dsp::test::kFloorDb));
}

/// A bus error ends the ramp and only whole steps count.
// uses-cert: stamp GOLD AC64-689F-34AC-422C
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
// uses-cert: stamp GOLD FB9E-587B-2A47-FE1F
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
// uses-cert: stamp GOLD D648-B2E1-E430-C0EA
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
// uses-cert: stamp GOLD 41D7-6E94-9B99-8FA0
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
// uses-cert: stamp GOLD A1DC-D72F-8395-EF43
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
// uses-cert: stamp GOLD 5370-1C83-6850-DE43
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
                                     dsp::test::kMasterVolRightCell),
                  std::vector<std::int32_t>{low});
    }
}

/// Every ramp reads again, so a chip reloaded in between is not jumped.
// uses-cert: stamp GOLD 7039-75C4-C93C-0D0B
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
// uses-cert: stamp GOLD B5B7-6899-2D5F-6185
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
// uses-cert: stamp GOLD 5521-50D8-E78B-04D3
TEST(AudioReadback, ImplausibleReadWritesNothing)
{
    for (const std::int32_t word :
         {dsp::test::kFloatingWord, dsp::test::kHugeWord}) {
        for (const std::uint16_t cell : {dsp::test::kMasterVolLeftCell,
                                         dsp::test::kMasterVolRightCell}) {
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
// uses-cert: stamp GOLD B62E-68A1-DCC0-94EB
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
// uses-cert: stamp GOLD 54C0-3334-69E8-B344
TEST(AudioSource, SelectMutesThenSwitchesThenUnmutes)
{
    Bench bench;
    ASSERT_TRUE(bench.controls.selectSource(dsp::SourceIndex::Bluetooth));
    auto expected = sourceMute(dsp::test::kSilenceWord);
    expected.push_back(
        {dsp::test::kSourceSelectCell, dsp::test::kBluetoothIndex});
    const auto unmute = sourceMute(dsp::test::kUnityCell);
    expected.insert(expected.end(), unmute.begin(), unmute.end());
    EXPECT_EQ(loads(bench), expected);
    EXPECT_EQ(waits(bench, dsp::test::kMuteWaitMs), 1);
}

/// The index of each source is the one of the DSP selector.
// uses-cert: stamp GOLD 5F0E-D997-5D87-E8E9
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
// uses-cert: stamp GOLD 6A3C-F193-BA58-55F3
TEST(AudioSource, SelectKeepsAUserMute)
{
    Bench bench;
    ASSERT_TRUE(bench.controls.mute());
    ASSERT_TRUE(bench.controls.selectSource(dsp::SourceIndex::Beep));
    for (const std::int32_t word : dsp::test::wordsOf(
             bench.bus, dsp::test::kSourceMuteLeftCell)) {
        EXPECT_EQ(word, dsp::test::kSilenceWord);
    }
}

/// A selector that cannot be written leaves no mute behind.
// uses-cert: stamp GOLD 85FF-325E-2A67-7A95
TEST(AudioSource, ASelectorThatFailsGivesTheSourceBack)
{
    Bench bench;
    bench.bus.failOnCall(dsp::test::kSelectorCountCall);
    const auto done =
        bench.controls.selectSource(dsp::SourceIndex::Esp32);
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), dsp::DspError::Spi);
    EXPECT_EQ(sourceCells(bench), openCells());
    EXPECT_EQ(bench.controls.muteWish(), dsp::MuteState::Passing);
}

/// Nor does a mute that was only half put on.
// uses-cert: stamp GOLD 0D65-4C1F-75D5-6D48
TEST(AudioSource, AMuteThatFailsIsTakenBack)
{
    Bench bench;
    bench.bus.failOnCall(dsp::test::kThirdCall);
    EXPECT_FALSE(bench.controls.selectSource(dsp::SourceIndex::Esp32));
    EXPECT_EQ(sourceCells(bench), openCells());
}

/// The mute of the user outlives a failed change.
// uses-cert: stamp GOLD A08B-A5B9-4459-E395
TEST(AudioSource, AFailedSelectKeepsAUserMute)
{
    Bench bench;
    ASSERT_TRUE(bench.controls.mute());
    bench.bus.failOnCall(
        dsp::test::kWritesOfStereo + dsp::test::kSelectorCountCall);
    EXPECT_FALSE(bench.controls.selectSource(dsp::SourceIndex::Esp32));
    EXPECT_EQ(sourceCells(bench),
        (std::vector<std::int32_t>{
            dsp::test::kSilenceWord, dsp::test::kSilenceWord}));
    EXPECT_EQ(bench.controls.muteWish(), dsp::MuteState::Muted);
}

/// With the core stopped no command touches the bus.
// uses-cert: stamp GOLD 8876-078F-BB13-F069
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

/// routeTo writes only the index: the caller mutes around it.
// uses-cert: stamp GOLD 9860-5DC4-1C12-F2BE
TEST(AudioSource, RouteWritesOnlyTheIndex)
{
    Bench bench;
    ASSERT_TRUE(bench.controls.routeTo(dsp::SourceIndex::Bluetooth));
    EXPECT_EQ(loads(bench),
              (std::vector<dsp::test::Loaded>{
                  {dsp::test::kSourceSelectCell,
                   dsp::test::kBluetoothIndex}}));
}

/// With the core stopped routeTo does not touch the bus.
// uses-cert: stamp GOLD 8383-FE3C-AB00-DE7F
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
// uses-cert: stamp GOLD 72A8-7BF2-EA6A-31CF
TEST(AudioVolume, TheTopIsTwelveDb)
{
    Bench bench;
    ASSERT_TRUE(bench.controls.setVolume(dsp::test::kTopDb));
    EXPECT_EQ(leftVolume(bench).back(), wordFor(dsp::test::kTopDb));
    const auto held = bench.controls.settings();
    ASSERT_TRUE(held);
    EXPECT_EQ(held->volumeDb, dsp::test::kTopDb);
}
