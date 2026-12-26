// uses-cert: stamp-file GOLD 7D91-5E67-C074-2005
/// @file
/// Host tests of the strips after a download, and of the v6 names that the
/// volume of program v5.1 stands on.

#include <gtest/gtest.h>

#include "dsp/after_download.hpp"
#include "dsp/audio_constants.hpp"
#include "dsp/cell_map_v6_constants.hpp"
#include "dsp/cell_map_v6_dynamics_constants.hpp"
#include "strip_bench.hpp"

namespace {

using namespace dsp::test;
namespace v6 = dsp::v6;

// VolumeRamp and OutputMute write these: program v6 has them under the same
// names, at its own addresses.
static_assert(v6::kCellMasterVolLeft != v6::kCellMasterVolRight);
static_assert(v6::kCellOutputMuteLeft != v6::kCellOutputMuteRight);
static_assert(
    v6::kCellLoudnessLevel == dsp::addressOf(v6::kCellLoudnessSteer));
static_assert(v6::kShippedLoudnessSteer.value() == dsp::kLoudnessFlat);

// uses-cert: stamp GOLD 5C23-76D9-214E-49E1
TEST(AfterDownload, OnlyTheOpticalMuteIsClosed)
{
    StripChip chip;
    FakeSpeakerLevel speaker;
    dsp::mixer::OutputStripWriter outputs{
        {chip.safeload, chip.delay, speaker}};
    ASSERT_TRUE(dsp::mixer::applyStripDefaults(outputs));
    const std::vector<Loaded> want{
        {dsp::addressOf(v6::kCellOutMuteToslinkLeft), kWordMuted},
        {dsp::addressOf(v6::kCellOutMuteToslinkRight), kWordMuted}};
    EXPECT_EQ(chip.loaded(), want);
    EXPECT_TRUE(speaker.asked.empty());
}

// uses-cert: stamp GOLD 2B6F-2945-BA1E-4D39
TEST(AfterDownload, ABusErrorIsReturned)
{
    StripChip chip;
    FakeSpeakerLevel speaker;
    dsp::mixer::OutputStripWriter outputs{
        {chip.safeload, chip.delay, speaker}};
    chip.bus.failOnCall(1);
    EXPECT_FALSE(dsp::mixer::applyStripDefaults(outputs));
}

}  // namespace
