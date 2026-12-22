// uses-cert: stamp-file GOLD 42E7-B6D2-7654-8C60
/// @file
/// Host tests of the follow desk.

#include <gtest/gtest.h>

#include "follow_rig.hpp"

namespace {

using namespace radio_test;

// uses-cert: stamp GOLD 06F8-32AF-0113-28FF
radio::DabChannel channel(std::size_t index)
{
    return radio::DabChannel::fromIndex(index).value();
}

/// The tune is sent, then each look is one look.
// uses-cert: stamp GOLD 1354-A240-697D-37EC
TEST(FollowDesk, DabTuneTakesOneLookAtATime)
{
    FollowRig rig;
    rig.dab.air(kHomeChannel, {});
    ASSERT_TRUE(rig.desk.startDab(channel(kHomeChannel)));
    const auto progress = rig.desk.pollDab();
    ASSERT_TRUE(progress);
    EXPECT_EQ(*progress, radio::TuneProgress::Done);
    EXPECT_EQ(rig.desk.listening().dab, channel(kHomeChannel));
}

// uses-cert: stamp GOLD 8C06-C08D-B177-0B3D
TEST(FollowDesk, PlaysAServiceOfTheListAndRefusesOthers)
{
    FollowRig rig;
    rig.dab.air(kHomeChannel, {});
    ASSERT_TRUE(rig.desk.startDab(channel(kHomeChannel)));
    ASSERT_TRUE(rig.desk.pollDab());
    EXPECT_FALSE(rig.desk.play(radio::DabServiceId{kAbsentSid}));
    ASSERT_TRUE(rig.desk.loadServices());
    const auto list =
        rig.desk.hardware().tuners.dab().serviceList().value();
    ASSERT_TRUE(rig.desk.play(list.services().front().serviceId));
    EXPECT_TRUE(rig.desk.listening().service.has_value());
    const auto absent = rig.desk.play(radio::DabServiceId{kAbsentSid});
    ASSERT_FALSE(absent);
    EXPECT_EQ(absent.error(), radio::RadioError::UnknownService);
}

// uses-cert: stamp GOLD 0020-E1B5-CEF4-2ABF
TEST(FollowDesk, MutesOnlyARunningChip)
{
    FollowRig rig;
    EXPECT_TRUE(rig.desk.mute(radio::AudioMute::Muted));
    EXPECT_TRUE(rig.fm.mutes().empty());
    ASSERT_TRUE(rig.desk.probe(
        radio::FmFrequency::make(kHomeFm).value()));
    ASSERT_TRUE(rig.desk.mute(radio::AudioMute::Muted));
    EXPECT_FALSE(rig.fm.mutes().empty());
}

}  // namespace
