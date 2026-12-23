// uses-cert: stamp-file GOLD 3CEF-3BFD-9F1E-A97F
/// @file
/// Host tests of the beep gate that follows the source selector.

#include <cstdint>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "audio_bench.hpp"

namespace {

using Bench = dsp::test::AudioBench;
using dsp::test::loads;
using dsp::test::sourceMute;

}  // namespace

/// The beep sounds only once the selector has moved to it.
// uses-cert: stamp GOLD 8490-409E-68CD-8FB8
TEST(AudioBeep, RouteOpensTheBeepAfterTheSelector)
{
    Bench bench;
    ASSERT_TRUE(bench.controls.routeTo(dsp::SourceIndex::Beep));
    EXPECT_EQ(loads(bench),
              (std::vector<dsp::test::Loaded>{
                  {dsp::test::kSourceSelectCell, dsp::test::kBeepIndex},
                  {dsp::test::kBeepPressedCell, dsp::test::kUnityCell}}));
}

/// The beep stops before the selector leaves for any other source.
// uses-cert: stamp GOLD 7BF5-A927-CB8F-32F1
TEST(AudioBeep, RouteShutsTheBeepBeforeTheSelector)
{
    const std::vector<std::pair<dsp::SourceIndex, std::int32_t>> cases{
        {dsp::SourceIndex::Radio, dsp::test::kRadioIndex},
        {dsp::SourceIndex::Bluetooth, dsp::test::kBluetoothIndex},
        {dsp::SourceIndex::Esp32, dsp::test::kEsp32Index}};
    for (const auto& [source, index] : cases) {
        Bench bench;
        ASSERT_TRUE(bench.controls.routeTo(source));
        EXPECT_EQ(loads(bench),
                  (std::vector<dsp::test::Loaded>{
                      {dsp::test::kBeepPressedCell, dsp::test::kSilenceWord},
                      {dsp::test::kSourceSelectCell, index}}));
    }
}

/// The muted switch opens the beep under the mute, after the selector.
// uses-cert: stamp GOLD EDCA-B29E-9A2B-E8AC
TEST(AudioBeep, SelectOpensTheBeepUnderTheMute)
{
    Bench bench;
    ASSERT_TRUE(bench.controls.selectSource(dsp::SourceIndex::Beep));
    auto expected = sourceMute(dsp::test::kSilenceWord);
    expected.push_back(
        {dsp::test::kSourceSelectCell, dsp::test::kBeepIndex});
    expected.push_back(
        {dsp::test::kBeepPressedCell, dsp::test::kUnityCell});
    const auto unmute = sourceMute(dsp::test::kUnityCell);
    expected.insert(expected.end(), unmute.begin(), unmute.end());
    EXPECT_EQ(loads(bench), expected);
}

/// A beep that cannot be stopped is returned and the selector stays.
// uses-cert: stamp GOLD 25E0-A283-AB6E-6840
TEST(AudioBeep, AFailedStopIsReturnedBeforeTheSelector)
{
    Bench bench;
    bench.bus.failOnCall(dsp::test::kSecondCall);
    const auto done = bench.controls.routeTo(dsp::SourceIndex::Radio);
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), dsp::DspError::Spi);
    ASSERT_EQ(bench.bus.writes().size(), dsp::test::kSecondCall);
    EXPECT_EQ(dsp::test::busWord(bench.bus.writes().back()),
              dsp::test::kBeepPressedCell);
    EXPECT_TRUE(dsp::test::wordsOf(bench.bus, dsp::test::kSourceSelectCell)
                    .empty());
}

/// A beep that cannot be started is returned after the selector.
// uses-cert: stamp GOLD ABF2-9DCF-3C4B-21CA
TEST(AudioBeep, AFailedStartIsReturned)
{
    Bench bench;
    bench.bus.failOnCall(dsp::test::kWritesPerSafeload + 1);
    const auto done = bench.controls.routeTo(dsp::SourceIndex::Beep);
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), dsp::DspError::Spi);
    EXPECT_EQ(dsp::test::wordsOf(bench.bus, dsp::test::kSourceSelectCell),
              std::vector<std::int32_t>{dsp::test::kBeepIndex});
}
