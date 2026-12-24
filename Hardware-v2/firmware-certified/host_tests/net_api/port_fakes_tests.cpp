// uses-cert: stamp-file GOLD B2DF-7C74-F39C-5B07
/// @file
/// The fake ports count queries apart from commands.

#include <gtest/gtest.h>

#include "fake_audio_control.hpp"
#include "fake_stored_audio_profile.hpp"
#include "fake_tuner_control.hpp"

namespace {

/// Queries of the tuner are not counted as mutations.
// uses-cert: stamp GOLD 1C1F-F887-3E70-CB5F
TEST(PortFakesTest, TunerQueriesChangeNothing)
{
    const api_test::FakeTunerControl tuner;

    EXPECT_TRUE(tuner.status().has_value());
    EXPECT_TRUE(tuner.services().has_value());
    EXPECT_EQ(tuner.calls.reads, 2U);
    EXPECT_EQ(tuner.calls.mutations, 0U);
}

/// A scripted failure is answered by a command, which is still counted.
// uses-cert: stamp GOLD 3B8F-61C4-53E6-53FC
TEST(PortFakesTest, AudioFailureIsAnsweredAndTheCallCounted)
{
    api_test::FakeAudioControl audio;
    audio.failure = api::PortFailure::Timeout;

    const auto outcome = audio.apply(api::AudioProfileView{});

    EXPECT_EQ(outcome.error(), api::PortFailure::Timeout);
    EXPECT_EQ(audio.calls.mutations, 1U);
}

/// The stored profile port answers the scripted failure and counts the call.
// uses-cert: stamp GOLD 4DB9-26F7-1085-EAF1
TEST(PortFakesTest, StoredProfileFailureIsAnsweredAndTheCallCounted)
{
    api_test::FakeStoredAudioProfile profile;
    profile.failure = api::PortFailure::AnalogOff;

    const auto outcome = profile.reapply();

    EXPECT_EQ(outcome.error(), api::PortFailure::AnalogOff);
    EXPECT_EQ(profile.reapplications, 1U);
}

}  // namespace
