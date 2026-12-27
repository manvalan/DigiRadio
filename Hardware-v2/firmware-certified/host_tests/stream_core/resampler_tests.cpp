// uses-cert: stamp-file GOLD 7347-43EA-18AD-96F0
/// @file
/// The resampler passes 48 kHz untouched, keeps a tone at other rates and
/// does not care how the blocks are cut.

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <span>
#include <vector>

#include "stream/resampler.hpp"
#include "stream_test_constants.hpp"

namespace {

using stream::Resampler;
using stream::StereoFrame;
using namespace stream_test;

using Samples = std::vector<std::int16_t>;
using Frames = std::vector<StereoFrame>;

// uses-cert: stamp GOLD 4CCB-C440-B46F-E5B4
Resampler resamplerAt(core::Frequency<core::Hz> rate, std::uint8_t channels)
{
    return Resampler(
        {stream::SampleRate::make(rate).value(),
         stream::ChannelCount::make(channels).value()});
}

// uses-cert: stamp GOLD 542C-5300-0F15-6E92
std::int16_t toneAt(std::size_t index, core::Frequency<core::Hz> rate)
{
    const double turns =
        kToneHz * static_cast<double>(index) / rate.value();
    return static_cast<std::int16_t>(std::lround(
        kToneAmplitude * std::sin(2.0 * std::numbers::pi * turns)));
}

/// One second and a little more of the tone, mono.
// uses-cert: stamp GOLD 36CF-1578-1B1B-DB24
Samples tone(core::Frequency<core::Hz> rate)
{
    Samples out;
    const auto count = static_cast<std::size_t>(rate.value()) + 2;
    for (std::size_t i = 0; i < count; ++i) {
        out.push_back(toneAt(i, rate));
    }
    return out;
}

// uses-cert: stamp GOLD 77E7-3B24-911E-4D0C
Samples scrambled(std::size_t count)
{
    Samples out;
    for (std::size_t i = 0; i < count; ++i) {
        out.push_back(static_cast<std::int16_t>(i * kScramble));
    }
    return out;
}

/// Everything the resampler makes of the input, a room at a time.
// uses-cert: stamp GOLD 54B8-90B0-F720-EE14
void convertInto(Resampler& resampler, std::span<const std::int16_t> in,
                 std::size_t room, Frames& out)
{
    Frames block(room);
    std::size_t made = room;
    while (made == room) {
        std::span<StereoFrame> left(block);
        resampler.convert(in, left);
        made = room - left.size();
        out.insert(out.end(), block.begin(), block.begin() + made);
    }
}

// uses-cert: stamp GOLD 39A4-25D0-475B-93EE
Frames converted(Resampler resampler, const Samples& in)
{
    Frames out;
    convertInto(resampler, in, kRoomFrames, out);
    return out;
}

// uses-cert: stamp GOLD F4F8-917D-59ED-2F9C
TEST(Resampler, PassesStereoAt48kHzBitForBit)
{
    const Samples in = scrambled(2 * kSignalFrames);
    const Frames out = converted(resamplerAt(kDspRate, kStereo), in);
    ASSERT_EQ(out.size(), kSignalFrames - kHeldFrames);
    for (std::size_t i = 0; i < out.size(); ++i) {
        ASSERT_EQ(out[i], (StereoFrame{in[2 * i], in[2 * i + 1]})) << i;
    }
}

// uses-cert: stamp GOLD F787-A922-7CF6-6097
TEST(Resampler, DoublesMonoOnBothChannels)
{
    const Samples in = scrambled(kSignalFrames);
    const Frames out = converted(resamplerAt(kDspRate, 1), in);
    ASSERT_EQ(out.size(), kSignalFrames - kHeldFrames);
    for (std::size_t i = 0; i < out.size(); ++i) {
        ASSERT_EQ(out[i], (StereoFrame{in[i], in[i]})) << i;
    }
}

// uses-cert: stamp GOLD 79CF-2713-0748-463D
int worstToneError(const Frames& out)
{
    int worst = 0;
    for (std::size_t i = kSettlingFrames; i < out.size(); ++i) {
        worst = std::max(worst,
                         std::abs(out[i].left - toneAt(i, kDspRate)));
    }
    return worst;
}

// uses-cert: stamp GOLD 6F16-0720-6CDD-5632
TEST(Resampler, KeepsATone44100To48000)
{
    const Frames out = converted(resamplerAt(kCdRate, 1), tone(kCdRate));
    ASSERT_GE(out.size(), kOneSecondFrames);
    EXPECT_LE(worstToneError(out), kToneErrorSteps);
}

// uses-cert: stamp GOLD CD75-CDD5-97FB-61D7
TEST(Resampler, MakesOneSecondOfOutputFromOneSecondAtEveryRate)
{
    for (const std::int32_t hertz : kValidRates) {
        const core::Frequency<core::Hz> rate{hertz};
        const Frames out = converted(resamplerAt(rate, 1), tone(rate));
        EXPECT_GE(out.size(), kOneSecondFrames - kCountSlack) << hertz;
        EXPECT_LE(out.size(), kOneSecondFrames + kCountSlack) << hertz;
    }
}

/// The input and the room cut in uneven pieces, turn after turn.
// uses-cert: stamp GOLD D658-3124-634E-9272
Frames convertedInPieces(Resampler resampler, const Samples& in)
{
    Frames out;
    std::span<const std::int16_t> rest(in);
    for (std::size_t turn = 0; !rest.empty(); ++turn) {
        const std::size_t count = std::min(
            kInputPieces[turn % kInputPieces.size()], rest.size());
        convertInto(resampler, rest.first(count),
                    kOutputPieces[turn % kOutputPieces.size()], out);
        rest = rest.subspan(count);
    }
    return out;
}

// uses-cert: stamp GOLD AE6D-6A8D-78CD-5E7B
TEST(Resampler, GivesTheSameOutputHoweverTheBlocksAreCut)
{
    const Samples in = tone(kCdRate);
    const Frames whole = converted(resamplerAt(kCdRate, 1), in);
    const Frames cut = convertedInPieces(resamplerAt(kCdRate, 1), in);
    ASSERT_FALSE(whole.empty());
    EXPECT_EQ(cut, whole);
}

// uses-cert: stamp GOLD BF27-647E-EE24-D037
std::size_t framesMadeWith(core::Deviation<core::ppm> trim)
{
    Resampler resampler = resamplerAt(kDspRate, 1);
    resampler.correct(stream::DriftPpm::clamped(trim));
    return converted(resampler, Samples(kTrimFrames)).size();
}

// uses-cert: stamp GOLD D356-0694-DB77-D8DA
TEST(Resampler, APositiveTrimMakesMoreSamplesAndANegativeOneFewer)
{
    EXPECT_NEAR(framesMadeWith(kDriftLimit), kTrimmedMore, kCountSlack);
    EXPECT_NEAR(framesMadeWith(kNoDrift), kTrimFrames, kCountSlack);
    EXPECT_NEAR(framesMadeWith(kDriftFloor), kTrimmedLess, kCountSlack);
}

// uses-cert: stamp GOLD 4978-7E87-A657-312E
int largestStep(const Frames& out)
{
    int largest = 0;
    for (std::size_t i = kSettlingFrames; i < out.size(); ++i) {
        largest = std::max(largest,
                           std::abs(out[i].left - out[i - 1].left));
    }
    return largest;
}

// uses-cert: stamp GOLD 4F21-962C-5681-040B
TEST(Resampler, AChangeOfTrimMakesNoJump)
{
    // A whole number of periods, so that feeding it again has no seam.
    Samples in = tone(kDspRate);
    in.resize(kOneSecondFrames);
    const std::span<const std::int16_t> all(in);
    Resampler resampler = resamplerAt(kDspRate, 1);
    Frames out;
    for (const auto trim : {kDriftLimit, kNoDrift, kDriftFloor, kNoDrift}) {
        resampler.correct(stream::DriftPpm::clamped(trim));
        convertInto(resampler, all, kRoomFrames, out);
    }
    ASSERT_GE(out.size(), kOneSecondFrames);
    EXPECT_LE(largestStep(out), kLargestToneStep);
}

}  // namespace
