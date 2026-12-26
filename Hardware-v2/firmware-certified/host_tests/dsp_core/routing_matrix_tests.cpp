// uses-cert: stamp-file GOLD 5DC3-2BAC-2D6E-3AD2
/// @file
/// Host tests of the matrix that routes an output of the v6 mixer.

#include <gtest/gtest.h>

#include "dsp/routing_matrix.hpp"
#include "routing_test_constants.hpp"

namespace {

using dsp::mixer::CrossGain;
using dsp::mixer::StereoCross;
using dsp::mixer::StereoRouting;

constexpr CrossGain kNone = CrossGain::fixed(dsp::test::kShareNone);
constexpr CrossGain kHalf = CrossGain::fixed(dsp::test::kShareHalf);
constexpr CrossGain kWhole = CrossGain::fixed(dsp::test::kShareWhole);

/// Expects the routing to cross the channels as listed.
// uses-cert: stamp GOLD 3936-7CC1-31C7-73A4
void expectCross(StereoRouting routing, const StereoCross& want)
{
    EXPECT_EQ(dsp::mixer::crossOf(routing), want);
}

/// The word of that gain.
// uses-cert: stamp GOLD 18C1-743A-850D-7D3E
std::int32_t wordOf(CrossGain gain)
{
    return dsp::mixer::crossWord(gain).value();
}

}  // namespace

/// A cross gain is between nothing and the whole.
// uses-cert: stamp GOLD 17F6-F133-C316-8118
TEST(MixCrossGain, RefusesOutOfRange)
{
    EXPECT_FALSE(CrossGain::make(dsp::test::kShareBelow).has_value());
    EXPECT_FALSE(CrossGain::make(dsp::test::kShareAbove).has_value());
}

/// The words are the 8.24 ones of the chip.
// uses-cert: stamp GOLD D7F3-AE89-2C05-2AB0
TEST(MixCrossGain, GivesTheWordOfTheChip)
{
    EXPECT_EQ(wordOf(kNone), dsp::test::kWordNone);
    EXPECT_EQ(wordOf(kHalf), dsp::test::kWordHalf);
    EXPECT_EQ(wordOf(kWhole), dsp::test::kWordWhole);
}

/// Stereo and swapped pass each input whole to one output.
// uses-cert: stamp GOLD CB08-2C5E-1B5B-3094
TEST(MixRoutingMatrix, KeepsOrSwapsTheChannels)
{
    expectCross(StereoRouting::Stereo, {kWhole, kNone, kNone, kWhole});
    expectCross(StereoRouting::Swapped, {kNone, kWhole, kWhole, kNone});
}

/// Mono gives half of each input to each output.
// uses-cert: stamp GOLD 8E79-A94D-685B-343D
TEST(MixRoutingMatrix, SumsToMono)
{
    expectCross(StereoRouting::Mono, {kHalf, kHalf, kHalf, kHalf});
}

/// One input alone plays on both outputs.
// uses-cert: stamp GOLD D0F9-15BB-4FE2-EAE3
TEST(MixRoutingMatrix, PlaysOneChannelOnBoth)
{
    expectCross(StereoRouting::LeftOnly, {kWhole, kNone, kWhole, kNone});
    expectCross(StereoRouting::RightOnly, {kNone, kWhole, kNone, kWhole});
}
