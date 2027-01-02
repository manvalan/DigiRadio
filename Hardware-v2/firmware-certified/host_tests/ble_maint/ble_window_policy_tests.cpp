// uses-cert: stamp-file GOLD 7660-E0D2-2333-69D9
/// @file
/// Host tests of the window of the maintenance BLE: it opens without an
/// address, with an unstable network, after the boot and for an app session,
/// and it closes once the network is stable.

#include <gtest/gtest.h>

#include "ble_maint/ble_window_constants.hpp"
#include "ble_maint/ble_window_policy.hpp"
#include "ble_window_test_constants.hpp"
#include "../instant_at.hpp"

namespace {

using ble_maint::BleWindowReason;
using ble_maint::kBleAfterSessionGrace;
using ble_maint::kBleBootWindow;
using ble_maint::kBleCloseAfterStable;
using ble_maint::kBleOpenAfterDown;
using ble_maint::kBleUnstableHold;
using ble_maint::kBleUnstableWindow;
using ble_maint::LinkState;
using ble_maint::SessionState;
using ble_maint::WindowState;
using ble_window_test::Delay;
using ble_window_test::kTick;
using test_time::at;

/// A policy fed by the test, the boot at zero.
// uses-cert: stamp GOLD E724-F2A7-C9C3-A4F1
class WindowFixture : public ::testing::Test {
protected:
    /// The link and the session at this instant.
    // uses-cert: stamp GOLD D355-23B4-88A9-713F
    void feed(LinkState link, SessionState session, Delay now)
    {
        policy_.observe(ble_maint::LinkSample{link, session, at(now)});
    }

    /// The link at this instant, with no session.
    // uses-cert: stamp GOLD C356-BD7A-3C76-6781
    void link(LinkState state, Delay now)
    {
        feed(state, SessionState::None, now);
    }

    /// The state of the window after a sample of the link at `now`.
    // uses-cert: stamp GOLD DFF5-2B32-B049-21F2
    WindowState stateAt(LinkState state, Delay now)
    {
        link(state, now);
        return policy_.decision().state;
    }

    /// Up from the boot, and closed at the end of the boot window.
    // uses-cert: stamp GOLD DCFF-80EE-5681-3E29
    void closeAfterBoot()
    {
        link(LinkState::Up, Delay{0});
        link(LinkState::Up, kBleBootWindow);
        ASSERT_EQ(policy_.decision().state, WindowState::Closed);
    }

    /// A short loss of the address that starts at `from`.
    // uses-cert: stamp GOLD 68E0-4B1E-B61A-EA13
    void blip(Delay from)
    {
        link(LinkState::Down, from);
        link(LinkState::Up, from + ble_window_test::kBlip);
    }

    ble_maint::BleWindowPolicy policy_{at(Delay{0})};
};

}  // namespace

/// In the first two minutes after the boot the window is open, even with the
/// network there from the start.
// uses-cert: stamp GOLD E9F7-BCB0-8845-8BB1
TEST_F(WindowFixture, TheBootWindowOpensItWithTheNetworkUp)
{
    link(LinkState::Up, Delay{0});
    EXPECT_EQ(policy_.decision().state, WindowState::Open);
    EXPECT_EQ(policy_.decision().why, BleWindowReason::AfterBoot);
    EXPECT_EQ(stateAt(LinkState::Up, kBleBootWindow - kTick),
              WindowState::Open);
    EXPECT_EQ(policy_.cycles(), 1U);
}

/// At the end of the boot window a network stable for a minute closes it.
// uses-cert: stamp GOLD CEC4-3810-1780-049B
TEST_F(WindowFixture, TheEndOfTheBootWindowClosesItOnAStableNetwork)
{
    link(LinkState::Up, Delay{0});
    EXPECT_EQ(stateAt(LinkState::Up, kBleBootWindow), WindowState::Closed);
    EXPECT_EQ(policy_.decision().why, BleWindowReason::Stable);
}

/// A network that fell near the end of the boot window keeps it open.
// uses-cert: stamp GOLD 4BF5-0A3C-1761-459D
TEST_F(WindowFixture, AFallenNetworkKeepsTheBootWindowOpen)
{
    link(LinkState::Up, Delay{0});
    link(LinkState::Down, ble_window_test::kFallInBootWindow);
    EXPECT_EQ(stateAt(LinkState::Down, kBleBootWindow), WindowState::Open);
    link(LinkState::Down, ble_window_test::kFallInBootWindow +
                              kBleOpenAfterDown);
    EXPECT_EQ(policy_.decision().why, BleWindowReason::NoAddress);
    EXPECT_EQ(policy_.cycles(), 1U);
}

/// A network that came late in the boot window keeps it open until it has
/// been there for a minute.
// uses-cert: stamp GOLD C529-94B3-A84D-4701
TEST_F(WindowFixture, ALateNetworkKeepsItOpenUntilStable)
{
    link(LinkState::Down, Delay{0});
    link(LinkState::Up, ble_window_test::kLateRise);
    const Delay stable = ble_window_test::kLateRise + kBleCloseAfterStable;
    EXPECT_EQ(stateAt(LinkState::Up, kBleBootWindow), WindowState::Open);
    EXPECT_EQ(stateAt(LinkState::Up, stable - kTick), WindowState::Open);
    EXPECT_EQ(stateAt(LinkState::Up, stable), WindowState::Closed);
}

/// A bounce of ten seconds leaves a closed window closed.
// uses-cert: stamp GOLD E339-4D16-BC2A-DB76
TEST_F(WindowFixture, ABounceLeavesItClosed)
{
    closeAfterBoot();
    link(LinkState::Down, ble_window_test::kLateFall);
    EXPECT_EQ(stateAt(LinkState::Down,
                      ble_window_test::kLateFall + ble_window_test::kBounce),
              WindowState::Closed);
    EXPECT_EQ(stateAt(LinkState::Up,
                      ble_window_test::kLateFall + ble_window_test::kBounce),
              WindowState::Closed);
    EXPECT_EQ(policy_.cycles(), 1U);
}

/// Fifteen seconds without an address open it, not one less.
// uses-cert: stamp GOLD BF59-2F8A-0C93-6AF5
TEST_F(WindowFixture, FifteenSecondsWithoutAddressOpenIt)
{
    closeAfterBoot();
    const Delay opens = ble_window_test::kLateFall + kBleOpenAfterDown;
    link(LinkState::Down, ble_window_test::kLateFall);
    EXPECT_EQ(stateAt(LinkState::Down, opens - kTick), WindowState::Closed);
    EXPECT_EQ(stateAt(LinkState::Down, opens), WindowState::Open);
    EXPECT_EQ(policy_.decision().why, BleWindowReason::NoAddress);
    EXPECT_EQ(policy_.cycles(), 2U);
}

/// Back on the network, the window stays open for 59 s and closes at 60 s.
// uses-cert: stamp GOLD 7330-F70C-494A-24D4
TEST_F(WindowFixture, ItClosesAfterAMinuteOfNetwork)
{
    closeAfterBoot();
    const Delay back = ble_window_test::kLateFall + kBleOpenAfterDown;
    link(LinkState::Down, ble_window_test::kLateFall);
    link(LinkState::Down, back);
    link(LinkState::Up, back);
    const Delay closes = back + kBleCloseAfterStable;
    EXPECT_EQ(stateAt(LinkState::Up, closes - kTick), WindowState::Open);
    EXPECT_EQ(policy_.decision().why, BleWindowReason::NoAddress);
    EXPECT_EQ(stateAt(LinkState::Up, closes), WindowState::Closed);
}

/// A short loss while open starts the minute of network again.
// uses-cert: stamp GOLD 5F14-38AB-0EE0-F3EF
TEST_F(WindowFixture, ABounceWhileOpenKeepsItOpen)
{
    link(LinkState::Up, Delay{0});
    blip(kBleBootWindow - kTick);
    const Delay back = kBleBootWindow - kTick + ble_window_test::kBlip;
    EXPECT_EQ(stateAt(LinkState::Up, back + kBleCloseAfterStable - kTick),
              WindowState::Open);
    EXPECT_EQ(stateAt(LinkState::Up, back + kBleCloseAfterStable),
              WindowState::Closed);
}

/// Three losses in ten minutes make the network unstable: the window opens
/// at the third and stays open ten minutes.
// uses-cert: stamp GOLD A3A4-8A2E-01E5-86B4
TEST_F(WindowFixture, ThreeLossesMakeItUnstableForTenMinutes)
{
    closeAfterBoot();
    const Delay third = ble_window_test::kLateFall +
                        ble_window_test::kDropSpacing * 2;
    blip(ble_window_test::kLateFall);
    blip(ble_window_test::kLateFall + ble_window_test::kDropSpacing);
    EXPECT_EQ(policy_.decision().state, WindowState::Closed);
    EXPECT_EQ(stateAt(LinkState::Down, third), WindowState::Open);
    EXPECT_EQ(policy_.decision().why, BleWindowReason::Unstable);
    link(LinkState::Up, third + ble_window_test::kBlip);
    EXPECT_EQ(stateAt(LinkState::Up, third + kBleUnstableHold - kTick),
              WindowState::Open);
    EXPECT_EQ(policy_.decision().why, BleWindowReason::Unstable);
    EXPECT_EQ(stateAt(LinkState::Up, third + kBleUnstableHold),
              WindowState::Closed);
}

/// The three losses must fall within ten minutes: one exactly ten minutes
/// before the third does not count.
// uses-cert: stamp GOLD FDDC-B88B-4B50-60E8
TEST_F(WindowFixture, LossesTenMinutesApartAreNotUnstable)
{
    closeAfterBoot();
    const Delay first = ble_window_test::kLateFall;
    blip(first);
    blip(first + ble_window_test::kDropSpacing);
    EXPECT_EQ(stateAt(LinkState::Down, first + kBleUnstableWindow),
              WindowState::Closed);
}

/// Three losses within a millisecond less than ten minutes are unstable.
// uses-cert: stamp GOLD 7D78-11DE-5F15-3328
TEST_F(WindowFixture, LossesJustWithinTenMinutesAreUnstable)
{
    closeAfterBoot();
    const Delay first = ble_window_test::kLateFall;
    blip(first);
    blip(first + ble_window_test::kDropSpacing);
    EXPECT_EQ(stateAt(LinkState::Down, first + kBleUnstableWindow - kTick),
              WindowState::Open);
    EXPECT_EQ(policy_.decision().why, BleWindowReason::Unstable);
}

/// A new loss while unstable holds the window ten more minutes.
// uses-cert: stamp GOLD 5499-1919-B5C5-B01E
TEST_F(WindowFixture, ANewLossHoldsItAgain)
{
    closeAfterBoot();
    const Delay step = ble_window_test::kDropSpacing;
    const Delay fourth = ble_window_test::kLateFall + step * 2 + step;
    for (Delay drop = ble_window_test::kLateFall; drop <= fourth;
         drop = drop + step) {
        blip(drop);
    }
    EXPECT_EQ(stateAt(LinkState::Up, fourth + kBleUnstableHold - kTick),
              WindowState::Open);
    EXPECT_EQ(stateAt(LinkState::Up, fourth + kBleUnstableHold),
              WindowState::Closed);
}

/// An app session begun in the boot window keeps it open after it, and for
/// as long as the session runs.
// uses-cert: stamp GOLD CAEA-5C1C-DD88-CF8E
TEST_F(WindowFixture, ASessionKeepsItOpen)
{
    link(LinkState::Up, Delay{0});
    feed(LinkState::Up, SessionState::Active, ble_window_test::kSessionStart);
    feed(LinkState::Up, SessionState::Active,
         ble_window_test::kJustAfterBootWindow);
    EXPECT_EQ(policy_.decision().state, WindowState::Open);
    EXPECT_EQ(policy_.decision().why, BleWindowReason::Session);
    feed(LinkState::Up, SessionState::Active, ble_window_test::kHalfHour);
    EXPECT_EQ(policy_.decision().state, WindowState::Open);
    EXPECT_EQ(policy_.cycles(), 1U);
}

/// When the session ends on a stable network the window closes 30 s later,
/// not before.
// uses-cert: stamp GOLD 7F9F-3A0E-2F81-2D21
TEST_F(WindowFixture, TheEndOfASessionClosesItAfterTheGrace)
{
    const Delay end = ble_window_test::kHalfHour;
    link(LinkState::Up, Delay{0});
    feed(LinkState::Up, SessionState::Active, ble_window_test::kSessionStart);
    link(LinkState::Up, end);
    EXPECT_EQ(policy_.decision().why, BleWindowReason::Session);
    EXPECT_EQ(stateAt(LinkState::Up, end + kBleAfterSessionGrace - kTick),
              WindowState::Open);
    EXPECT_EQ(stateAt(LinkState::Up, end + kBleAfterSessionGrace),
              WindowState::Closed);
}

/// A closed window opened by nothing stays closed: no session, no reason.
// uses-cert: stamp GOLD 58A9-AF9C-99F4-B722
TEST_F(WindowFixture, WithoutASessionItStaysClosed)
{
    closeAfterBoot();
    EXPECT_EQ(stateAt(LinkState::Up, ble_window_test::kHalfHour),
              WindowState::Closed);
    EXPECT_EQ(policy_.cycles(), 1U);
}

/// Before the first sample the window is closed and never opened.
// uses-cert: stamp GOLD 5BCD-B605-C1E4-FD81
TEST_F(WindowFixture, BeforeAnySampleItIsClosed)
{
    EXPECT_EQ(policy_.decision().state, WindowState::Closed);
    EXPECT_EQ(policy_.cycles(), 0U);
}

/// The approved times, pinned so that a change of a constant fails a test.
// uses-cert: stamp GOLD E6C5-FCE1-92E0-E7DB
TEST(BleWindowConstants, AreTheApprovedOnes)
{
    using namespace ble_window_test;
    EXPECT_EQ(kBleOpenAfterDown, kApprovedOpenAfterDown);
    EXPECT_EQ(kBleCloseAfterStable, kApprovedCloseAfterStable);
    EXPECT_EQ(ble_maint::kBleUnstableDrops, kApprovedUnstableDrops);
    EXPECT_EQ(kBleUnstableWindow, kApprovedUnstableWindow);
    EXPECT_EQ(kBleUnstableHold, kApprovedUnstableHold);
    EXPECT_EQ(kBleBootWindow, kApprovedBootWindow);
    EXPECT_EQ(kBleAfterSessionGrace, kApprovedSessionGrace);
}

/// A session outranks an absent address.
// uses-cert: stamp GOLD C81A-B204-0A0B-5B1C
TEST_F(WindowFixture, ASessionOutranksAnAbsentAddress)
{
    link(LinkState::Down, Delay{0});
    feed(LinkState::Down, SessionState::Active, kBleOpenAfterDown);
    EXPECT_EQ(policy_.decision().why, BleWindowReason::Session);
}

/// An address gone for 15 s outranks an unstable network.
// uses-cert: stamp GOLD 4EEA-C91C-E967-3C07
TEST_F(WindowFixture, AnAbsentAddressOutranksAnUnstableNetwork)
{
    closeAfterBoot();
    const Delay third = ble_window_test::kLateFall +
                        ble_window_test::kDropSpacing * 2;
    blip(ble_window_test::kLateFall);
    blip(ble_window_test::kLateFall + ble_window_test::kDropSpacing);
    link(LinkState::Down, third);
    ASSERT_EQ(policy_.decision().why, BleWindowReason::Unstable);
    link(LinkState::Down, third + kBleOpenAfterDown);
    EXPECT_EQ(policy_.decision().why, BleWindowReason::NoAddress);
}

/// An address gone for 15 s outranks the boot window.
// uses-cert: stamp GOLD 872A-0265-ADF1-DB58
TEST_F(WindowFixture, AnAbsentAddressOutranksTheBootWindow)
{
    link(LinkState::Down, Delay{0});
    ASSERT_EQ(policy_.decision().why, BleWindowReason::AfterBoot);
    link(LinkState::Down, kBleOpenAfterDown);
    EXPECT_EQ(policy_.decision().why, BleWindowReason::NoAddress);
}

/// An unstable network outranks the boot window.
// uses-cert: stamp GOLD 9E79-C7FB-5356-6935
TEST_F(WindowFixture, AnUnstableNetworkOutranksTheBootWindow)
{
    const Delay step = ble_window_test::kBounce;
    link(LinkState::Up, Delay{0});
    blip(step);
    blip(step * 2);
    link(LinkState::Down, step * 2 + step);
    EXPECT_EQ(policy_.decision().why, BleWindowReason::Unstable);
}

/// The boot window outranks the grace after a session.
// uses-cert: stamp GOLD 9B11-E108-C531-7EDE
TEST_F(WindowFixture, TheBootWindowOutranksTheGrace)
{
    link(LinkState::Up, Delay{0});
    feed(LinkState::Up, SessionState::Active, ble_window_test::kBounce);
    link(LinkState::Up, ble_window_test::kBounce * 2);
    EXPECT_EQ(policy_.decision().why, BleWindowReason::AfterBoot);
}
