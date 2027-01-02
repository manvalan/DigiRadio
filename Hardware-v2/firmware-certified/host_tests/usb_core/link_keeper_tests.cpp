// uses-cert: stamp-file GOLD BB87-C971-F7DB-62F8
/// @file
/// Host tests of the keeper of the link: the attach policy acted on a
/// fake link, and the clean exit before a restart of the chip.

#include <gtest/gtest.h>

#include <string>

#include "usb/link_keeper.hpp"
#include "usb/usb_constants.hpp"
#include "usb_fakes.hpp"
#include "usb_test_constants.hpp"

using usb::CableState;
using usb::LinkState;
using usb_test::Journal;

namespace {

/// The keeper over a fake link and a fake delay, one journal.
// uses-cert: stamp GOLD C7B3-1E37-417C-8970
struct Rig {
    Journal journal;
    usb_test::FakeLink link{journal};
    usb_test::FakeDelay delay{journal};
    usb::LinkKeeper keeper{link, delay};
};

/// What the journal says of the wait before the reset.
// uses-cert: stamp GOLD FE53-7398-EEE7-E0DA
std::string detachWait()
{
    return "wait " + std::to_string(usb::kUsbDetachBeforeReset.value());
}

}  // namespace

/// No cable seen yet: off, no speed, nothing asked of the link.
// uses-cert: stamp GOLD 5386-7C8C-D1A3-6445
TEST(LinkKeeper, StartsOff)
{
    Rig rig;
    EXPECT_EQ(rig.keeper.state(), LinkState::Off);
    EXPECT_FALSE(rig.keeper.speed().has_value());
    EXPECT_TRUE(rig.journal.empty());
}

/// The first cable installs, and the stack connects as it installs.
// uses-cert: stamp GOLD 2798-915F-6B46-5EFA
TEST(LinkKeeper, FirstCableInstallsAndConnects)
{
    Rig rig;
    rig.keeper.follow(CableState::Present);
    EXPECT_EQ(rig.journal, (Journal{"install"}));
    EXPECT_EQ(rig.keeper.state(), LinkState::Connected);
}

/// A cable that cannot be read installs too: no charger, cable power.
// uses-cert: stamp GOLD 0F0B-7D6B-AC02-6797
TEST(LinkKeeper, UnreadCableInstalls)
{
    Rig rig;
    rig.keeper.follow(CableState::Unknown);
    EXPECT_EQ(rig.keeper.state(), LinkState::Connected);
}

/// Without a cable at the start nothing is installed.
// uses-cert: stamp GOLD 64D9-51E3-BFBF-0F20
TEST(LinkKeeper, NoCableInstallsNothing)
{
    Rig rig;
    rig.keeper.follow(CableState::Absent);
    EXPECT_TRUE(rig.journal.empty());
    EXPECT_EQ(rig.keeper.state(), LinkState::Off);
}

/// Cable out: disconnect, the stack stays; cable in again: connect.
// uses-cert: stamp GOLD A5A4-7B4E-0186-DE9D
TEST(LinkKeeper, CableOutAndInAgain)
{
    Rig rig;
    rig.keeper.follow(CableState::Present);
    rig.keeper.follow(CableState::Absent);
    EXPECT_EQ(rig.keeper.state(), LinkState::Installed);
    rig.keeper.follow(CableState::Present);
    EXPECT_EQ(rig.journal, (Journal{"install", "disconnect", "connect"}));
    EXPECT_EQ(rig.keeper.state(), LinkState::Connected);
}

/// A failed install stays failed: not tried again.
// uses-cert: stamp GOLD 6620-857F-A524-B9E1
TEST(LinkKeeper, FailedInstallIsNotTriedAgain)
{
    Rig rig;
    rig.link.result = usb::InstallResult::Failed;
    rig.keeper.follow(CableState::Present);
    rig.keeper.follow(CableState::Present);
    EXPECT_EQ(rig.journal, (Journal{"install"}));
    EXPECT_EQ(rig.keeper.state(), LinkState::Failed);
}

/// Mounted while connected and configured, with the negotiated speed.
// uses-cert: stamp GOLD 8314-9A9B-5A40-51E7
TEST(LinkKeeper, MountedWithTheNegotiatedSpeed)
{
    Rig rig;
    rig.keeper.follow(CableState::Present);
    rig.link.isMounted = true;
    rig.link.negotiated = usb::UsbSpeed::Full;
    EXPECT_EQ(rig.keeper.state(), LinkState::Mounted);
    EXPECT_EQ(rig.keeper.speed(), usb::UsbSpeed::Full);
}

/// Not connected: never mounted, whatever the stack says.
// uses-cert: stamp GOLD BEE0-C62A-F058-7D3A
TEST(LinkKeeper, DisconnectedIsNeverMounted)
{
    Rig rig;
    rig.keeper.follow(CableState::Present);
    rig.keeper.follow(CableState::Absent);
    rig.link.isMounted = true;
    EXPECT_EQ(rig.keeper.state(), LinkState::Installed);
    EXPECT_FALSE(rig.keeper.speed().has_value());
}

/// Before a reset: disconnect, wait 1.5 s, then uninstall; then off.
// uses-cert: stamp GOLD BC21-A2E8-5D01-0563
TEST(LinkKeeper, LeavesTheHostBeforeTheReset)
{
    Rig rig;
    rig.keeper.follow(CableState::Present);
    rig.keeper.leave();
    EXPECT_EQ(rig.journal, (Journal{"install", "disconnect", detachWait(),
                                    "uninstall"}));
    EXPECT_EQ(rig.keeper.state(), LinkState::Off);
    EXPECT_EQ(usb::kUsbDetachBeforeReset.value(),
              usb_test::kDetachBeforeResetMs);
}

/// Already disconnected: the host saw it leave, so no wait.
// uses-cert: stamp GOLD CE4B-B6B7-7BB1-5478
TEST(LinkKeeper, DisconnectedLeavesWithoutWaiting)
{
    Rig rig;
    rig.keeper.follow(CableState::Present);
    rig.keeper.follow(CableState::Absent);
    rig.keeper.leave();
    EXPECT_EQ(rig.journal, (Journal{"install", "disconnect", "uninstall"}));
}

/// Never installed, or failed: nothing to take away.
// uses-cert: stamp GOLD 2C3B-CF60-5F77-53A9
TEST(LinkKeeper, NothingInstalledLeavesNothing)
{
    Rig rig;
    rig.keeper.leave();
    EXPECT_TRUE(rig.journal.empty());
    Rig failed;
    failed.link.result = usb::InstallResult::Failed;
    failed.keeper.follow(CableState::Present);
    failed.keeper.leave();
    EXPECT_EQ(failed.journal, (Journal{"install"}));
}

/// Once left, the cable moves nothing and a second leave does nothing:
/// the restart that comes must find the PHY off.
// uses-cert: stamp GOLD D2CC-16F8-EB4A-4BAB
TEST(LinkKeeper, LeftForGood)
{
    Rig rig;
    rig.keeper.follow(CableState::Present);
    rig.keeper.leave();
    rig.keeper.leave();
    rig.keeper.follow(CableState::Present);
    EXPECT_EQ(rig.journal, (Journal{"install", "disconnect", detachWait(),
                                    "uninstall"}));
    EXPECT_EQ(rig.keeper.state(), LinkState::Off);
}
