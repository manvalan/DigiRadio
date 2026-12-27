// uses-cert: stamp-file GOLD 5780-EBCE-3410-FCA7
/// @file
/// Host tests of the pausing sleep port: the order of the prepare, the
/// time each pause may take, and the way back only by a restart on a
/// confirmed image (tasto-lungo-sonno.md, P7b, conditions 1 and 3).

#include <gtest/gtest.h>

#include <algorithm>
#include <string>

#include "pausing_sleep_fakes.hpp"
#include "power/sleep_constants.hpp"

namespace {

using pausing_test::Calls;
using pausing_test::FakeStack;
using pausing_test::PausingRig;
using platform::PlatformError;

/// Whether the log holds that call.
// uses-cert: stamp GOLD E3AF-C07D-D70C-8036
bool called(const Calls& log, const std::string& call)
{
    return std::find(log.begin(), log.end(), call) != log.end();
}

}  // namespace

/// The pauses first, the chip last, so that the task stays watched while
/// it waits (Architetto, 27/12).
// uses-cert: stamp GOLD 2B39-EC13-E31A-95F1
TEST(PausingSleepPort, PreparePausesBleThenTheNetworkThenQuietsTheChip)
{
    PausingRig rig;

    EXPECT_TRUE(rig.port.prepare());

    EXPECT_EQ(rig.log, (Calls{"ble pause", "net pause", "quiet"}));
    EXPECT_EQ(rig.delay.waited, core::Delay<core::ms>{0});
}

// uses-cert: stamp GOLD 8151-9BAB-20EC-B593
TEST(PausingSleepPort, AQuietThatFailsFailsThePrepare)
{
    PausingRig rig;
    rig.chip.quietFails = std::unexpected{PlatformError::Driver};

    EXPECT_EQ(rig.port.prepare(), rig.chip.quietFails);
    EXPECT_EQ(rig.log, (Calls{"ble pause", "net pause", "quiet"}));
}

// uses-cert: stamp GOLD 5615-3865-1FB4-A55C
TEST(PausingSleepPort, ABlePauseThatNeverComesFailsWithinItsTime)
{
    PausingRig rig;
    rig.ble.grant = FakeStack::Grant::Never;

    const platform::PlatformStatus prepared = rig.port.prepare();

    ASSERT_FALSE(prepared);
    EXPECT_EQ(prepared.error(), PlatformError::Timeout);
    EXPECT_EQ(rig.log, Calls{"ble pause"});
    EXPECT_EQ(rig.delay.waited, power::kBlePauseWait);
}

// uses-cert: stamp GOLD CEDE-11A0-6CCF-572B
TEST(PausingSleepPort, ANetworkPauseThatNeverComesFailsWithinItsTime)
{
    PausingRig rig;
    rig.network.grant = FakeStack::Grant::Never;

    const platform::PlatformStatus prepared = rig.port.prepare();

    ASSERT_FALSE(prepared);
    EXPECT_EQ(prepared.error(), PlatformError::Timeout);
    EXPECT_EQ(rig.delay.waited, power::kNetworkPauseWait);
}

/// Condition 3: after a stuck pause of BLE the way back is a restart, and
/// no stack runs again while the radio is awake.
// uses-cert: stamp GOLD 7998-B6D2-6052-B6DF
TEST(PausingSleepPort, AfterAStuckBlePauseTheWayBackOnlyRestarts)
{
    PausingRig rig;
    rig.ble.grant = FakeStack::Grant::Never;
    ASSERT_FALSE(rig.port.prepare());

    EXPECT_TRUE(rig.port.resume());

    EXPECT_EQ(rig.log, (Calls{"ble pause", "wake", "restart"}));
}

/// Condition 3, the same for the network.
// uses-cert: stamp GOLD 59BE-DF10-56B5-A07C
TEST(PausingSleepPort, AfterAStuckNetworkPauseTheWayBackOnlyRestarts)
{
    PausingRig rig;
    rig.network.grant = FakeStack::Grant::Never;
    ASSERT_FALSE(rig.port.prepare());

    EXPECT_TRUE(rig.port.resume());

    EXPECT_EQ(rig.log, (Calls{"ble pause", "net pause", "wake", "restart"}));
}

/// Condition 1: the image is read again in resume; one not confirmed is
/// never restarted, and both stacks come back.
// uses-cert: stamp GOLD C959-A281-2AF7-A3AC
TEST(PausingSleepPort, AnUnconfirmedImageIsNotRestartedAndGetsItsStacksBack)
{
    PausingRig rig;
    ASSERT_TRUE(rig.port.prepare());
    rig.image.state = boot::BootImageState::PendingVerify;

    EXPECT_TRUE(rig.port.resume());

    EXPECT_FALSE(called(rig.log, "restart"));
    EXPECT_TRUE(called(rig.log, "ble resume"));
    EXPECT_TRUE(called(rig.log, "net resume"));
}

/// The restart asked straight by the coordinator reads the image too.
// uses-cert: stamp GOLD A2FC-C5C8-0ACB-5C63
TEST(PausingSleepPort, ARestartReadsTheImageToo)
{
    PausingRig rig;
    ASSERT_TRUE(rig.port.prepare());
    rig.image.state = boot::BootImageState::Other;

    rig.port.restart();

    EXPECT_FALSE(called(rig.log, "restart"));
    EXPECT_TRUE(called(rig.log, "net resume"));
}

// uses-cert: stamp GOLD D100-7650-9EBC-58B8
TEST(PausingSleepPort, OnAConfirmedImageARestartWakesTheChipFirst)
{
    PausingRig rig;
    ASSERT_TRUE(rig.port.prepare());
    rig.log.clear();

    rig.port.restart();

    EXPECT_EQ(rig.log, (Calls{"wake", "restart"}));
}

// uses-cert: stamp GOLD 2560-DAEC-3253-C8D2
TEST(PausingSleepPort, TheSleepIsTheChips)
{
    PausingRig rig;

    EXPECT_EQ(rig.port.sleep({}), platform::WakeCause::Button);
    EXPECT_EQ(rig.log, Calls{"sleep"});
}
