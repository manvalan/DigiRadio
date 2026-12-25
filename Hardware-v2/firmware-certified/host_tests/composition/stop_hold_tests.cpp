// uses-cert: stamp-file GOLD 608A-85FB-C6FC-ED83
/// @file
/// Host tests of the sound held by the ordered switch-off.

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "listen_rig.hpp"
#include "power/listening_constants.hpp"
#include "svc/station_constants.hpp"

namespace {

using listen_test::kSettled;
using Calls = std::vector<std::string>;

const core::Instant<core::ms> kStop = kSettled;
const core::Instant<core::ms> kCut = kStop + power::kQuietSettle;

/// The listening rig with a sequence whose hold notes among the calls.
// uses-cert: stamp GOLD 66C2-8636-C5E9-C462
struct StopRig : listen_test::ListenRig {
    hold_test::FakeSoundHold noted{&log};
    composition::QuietSequence sequence{
        {ledger, dispatcher, control, noted}};

    /// A radio on, then a person's stop.
    // uses-cert: stamp GOLD 5EEF-91FD-0204-37A1
    void stopping()
    {
        control.log = &log;
        ASSERT_TRUE(play(svc::TuneTarget{svc::kFmMin}));
        starter.tick(kSettled);
        sequence.begin(
            {power::OffCause::Person, commands::Channel::Http}, kStop);
    }
};

}  // namespace

// uses-cert: stamp GOLD 9FAA-CDEF-D907-4D2F
TEST(StopHold, HoldsFromTheStartUntilTheCut)
{
    StopRig rig;
    rig.stopping();
    EXPECT_TRUE(rig.noted.held);
    rig.sequence.tick(kStop);
    EXPECT_TRUE(rig.noted.held);
    rig.sequence.tick(kCut);
    EXPECT_EQ(rig.log, (Calls{"hold", "mute", "off", "release"}));
}

// uses-cert: stamp GOLD 4ECC-5CFC-5818-E059
TEST(StopHold, APlayReleasesBeforeTheOutputReopens)
{
    StopRig rig;
    rig.stopping();
    rig.sequence.playAsked();
    EXPECT_EQ(rig.log, (Calls{"hold", "mute", "release", "unmute"}));
}
