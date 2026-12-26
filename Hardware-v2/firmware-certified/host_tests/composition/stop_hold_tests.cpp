// uses-cert: stamp-file GOLD A971-1C64-954A-3B43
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
// uses-cert: stamp GOLD 9760-C205-C283-A4DA
struct StopRig : listen_test::ListenRig {
    hold_test::FakeSoundHold noted{&log};
    hold_test::FakeSoundHold woken{&log};
    composition::QuietSequence sequence{
        {ledger, dispatcher, control, noted, woken}};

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

// uses-cert: stamp GOLD FFA7-D7D4-4B3C-F14D
TEST(StopHold, HoldsFromTheStartUntilTheCut)
{
    StopRig rig;
    rig.stopping();
    EXPECT_TRUE(rig.noted.held);
    rig.sequence.tick(kStop);
    EXPECT_TRUE(rig.noted.held);
    rig.sequence.tick(kCut);
    EXPECT_EQ(rig.log, (Calls{"hold", "hold", "mute", "off", "release"}));
}

// uses-cert: stamp GOLD 4B1D-CD9E-DD73-F5B6
TEST(StopHold, APlayReleasesBothHoldsBeforeTheOutputReopens)
{
    StopRig rig;
    rig.stopping();
    rig.sequence.playAsked();
    EXPECT_EQ(rig.log,
        (Calls{"hold", "hold", "mute", "release", "release", "unmute"}));
}
