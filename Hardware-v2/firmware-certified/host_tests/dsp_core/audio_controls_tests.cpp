// uses-cert: stamp-file GOLD 8CE4-FAB1-DE05-2E70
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
#include "dsp/fixed_point.hpp"
#include "dsp_test_constants.hpp"
#include "fakes.hpp"
#include "safeload_log.hpp"

namespace {

/// The controls on fake ports.
// uses-cert: stamp GOLD 7BA1-6C8B-CD08-4DC0
struct Bench {
    /// Shared call log.
    dsp::fakes::CallLog log;
    /// Recording bus.
    dsp::fakes::FakeAdauBus bus{log};
    /// Recording delay.
    dsp::fakes::FakeDelay delay{log};
    /// Core that runs until stopped.
    dsp::fakes::FakeRunState run;
    /// Controls under test.
    dsp::AudioControls controls{{bus, delay, run}};
};

/// Words the left volume cell received.
// uses-cert: stamp GOLD 4799-957D-2D8D-66C1
std::vector<std::int32_t> leftVolume(const Bench& bench)
{
    return dsp::test::wordsOf(bench.bus, dsp::test::kMasterVolLeftCell);
}

/// Checks that no word differs from the one before by more than a step.
// uses-cert: stamp GOLD 95C6-A8F8-E3A8-2E1F
void expectSmallSteps(std::int32_t from,
                      const std::vector<std::int32_t>& words)
{
    double last = from;
    for (const std::int32_t word : words) {
        const double next = word;
        EXPECT_LE(std::max(next, last) / std::min(next, last),
                  dsp::test::kStepRatioLimit);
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
// uses-cert: stamp GOLD EF0B-873D-DEC5-434A
TEST(AudioVolume, AboveZeroAndNanAreRefused)
{
    Bench bench;
    for (const double db : {dsp::test::kAboveFullDb,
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
// uses-cert: stamp GOLD D3BA-E3D6-A709-D2E3
TEST(AudioVolume, BusErrorStopsTheRamp)
{
    Bench bench;
    bench.bus.failOnCall(dsp::test::kSecondStepRightTrigger);
    const auto done = bench.controls.setVolume(dsp::test::kMidDb);
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), dsp::DspError::Spi);
    EXPECT_EQ(bench.bus.writes().size(), dsp::test::kSecondStepRightTrigger);
    EXPECT_EQ(bench.controls.volumeDb(),
              dsp::test::kStartDb - dsp::test::kStepLimitDb);
}

/// After a half-written step no channel is raised to bring them together.
// uses-cert: stamp GOLD 9DC9-6E2A-A5C8-D6DD
TEST(AudioVolume, HalfWrittenStepIsRealignedDownwards)
{
    Bench bench;
    bench.bus.failOnCall(dsp::test::kSecondStepRightTrigger);
    ASSERT_FALSE(bench.controls.setVolume(dsp::test::kMidDb));
    const auto before = leftVolume(bench).size();
    ASSERT_TRUE(bench.controls.setVolume(dsp::test::kBetweenStepsDb));
    const auto left = leftVolume(bench);
    ASSERT_GT(left.size(), before);
    EXPECT_EQ(left[before], left[before - 1]);
    EXPECT_EQ(left.back(), wordFor(dsp::test::kBetweenStepsDb));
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

/// A bus error while switching leaves the source muted.
// uses-cert: stamp GOLD 4E74-042C-C8EF-1CE6
TEST(AudioSource, BusErrorLeavesTheSourceMuted)
{
    Bench bench;
    bench.bus.failOnCall(dsp::test::kThirdCall);
    EXPECT_FALSE(bench.controls.selectSource(dsp::SourceIndex::Esp32));
    EXPECT_EQ(bench.bus.writes().size(), dsp::test::kThirdCall);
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
