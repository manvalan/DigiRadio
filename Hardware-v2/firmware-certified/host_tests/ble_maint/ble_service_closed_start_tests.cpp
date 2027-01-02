// uses-cert: stamp-file GOLD CF9F-99DB-B2A7-54E7
/// @file
/// Host tests of the maintenance service with the window closed: the stack
/// never starts then, not for a first password, a changed one or a retry; it
/// starts with the record as soon as the window opens.

#include <gtest/gtest.h>

#include "ble_maint/ble_window_constants.hpp"
#include "ble_service_fixture.hpp"

namespace {

/// A second valid, plainly fake password.
constexpr char kSecondPassword[] = "fake-second-password";

/// The service on a stable network once the boot window is over.
// uses-cert: stamp GOLD 28E0-5B8B-0D7E-FF6C
class ClosedWindowFixture : public ServiceFixture {
protected:
    /// The link is up from the boot; ticks at the boot and at the end of
    /// the boot window, which closes.
    // uses-cert: stamp GOLD E6DC-A266-DD65-7C55
    void closeTheWindow()
    {
        windows_.link.bringUp();
        service_.tick(at(Delay{0}));
        service_.tick(at(ble_maint::kBleBootWindow));
        ASSERT_EQ(windows_.cell.shown().decision.state,
                  ble_maint::WindowState::Closed);
    }

    /// The address is lost at `from` and the window opens 15 s later.
    // uses-cert: stamp GOLD 50EF-45C4-664E-DEE3
    void openTheWindowAfter(Delay from)
    {
        windows_.link.takeDown();
        service_.tick(at(from));
        service_.tick(at(from + ble_maint::kBleOpenAfterDown));
        ASSERT_EQ(windows_.cell.shown().decision.state,
                  ble_maint::WindowState::Open);
    }
};

/// When the record check after the boot window is due.
constexpr Delay kCheckAfterClose =
    ble_maint::kBleBootWindow + ble_maint::kBleRecheck;

/// When the address is lost, after that check.
constexpr Delay kLossAfterCheck = kCheckAfterClose + ble_maint::kBleRecheck;

}  // namespace

/// A first password set with the window closed does not start the stack;
/// the window that opens starts it at once.
// uses-cert: stamp GOLD B10A-FD9C-262F-5F2B
TEST_F(ClosedWindowFixture, AFirstPasswordWaitsForTheWindow)
{
    closeTheWindow();
    rig_.installPassword(kPassword);
    service_.tick(at(kCheckAfterClose));
    EXPECT_EQ(transportLog_.startAttempts, 0U);
    EXPECT_TRUE(transportLog_.advertised.empty());
    EXPECT_EQ(observed_.status.get(), BleState::Locked);

    openTheWindowAfter(kLossAfterCheck);

    EXPECT_EQ(transportLog_.starts, 1U);
    ASSERT_FALSE(transportLog_.advertised.empty());
    EXPECT_EQ(transportLog_.advertised.back().mode, AdvertisingMode::Fast);
    EXPECT_EQ(service_.state(), BleState::Running);
}

/// A password changed with the window closed stops the old stack and starts
/// the new record only when the window opens.
// uses-cert: stamp GOLD 196D-87C8-3D9B-9B55
TEST_F(ClosedWindowFixture, AChangedPasswordWaitsForTheWindow)
{
    rig_.installPassword(kPassword);
    closeTheWindow();
    ASSERT_EQ(transportLog_.starts, 1U);
    rig_.installPassword(kSecondPassword);
    service_.tick(at(kCheckAfterClose));
    EXPECT_EQ(transportLog_.starts, 1U);
    EXPECT_EQ(transportLog_.stops, 1U);
    EXPECT_EQ(observed_.status.get(), BleState::Locked);

    openTheWindowAfter(kLossAfterCheck);

    EXPECT_EQ(transportLog_.starts, 2U);
    EXPECT_EQ(service_.state(), BleState::Running);
}

/// A start that failed is not tried again while the window is closed: what
/// it may have left up is stopped, and the window that opens tries again.
// uses-cert: stamp GOLD DFBF-617C-DA75-F492
TEST_F(ClosedWindowFixture, AFailedStartIsRetriedOnlyInAnOpenWindow)
{
    rig_.installPassword(kPassword);
    transport_.failToStart();
    closeTheWindow();
    const std::size_t attempts = transportLog_.startAttempts;
    EXPECT_EQ(transportLog_.stops, 1U);
    EXPECT_EQ(observed_.status.get(), BleState::Locked);
    service_.tick(at(kCheckAfterClose));
    EXPECT_EQ(transportLog_.startAttempts, attempts);
    transport_.startWorks();

    openTheWindowAfter(kLossAfterCheck);

    EXPECT_EQ(transportLog_.starts, 1U);
    EXPECT_EQ(service_.state(), BleState::Running);
}

/// A window that opens between two checks of the record starts the waiting
/// record at once, not at the next check.
// uses-cert: stamp GOLD EC3B-6E1C-390D-B6EC
TEST_F(ClosedWindowFixture, AWindowThatOpensStartsTheStackAtOnce)
{
    closeTheWindow();
    rig_.installPassword(kPassword);
    service_.tick(at(kCheckAfterClose));
    ASSERT_EQ(observed_.status.get(), BleState::Locked);
    gate_.succeeded();

    service_.tick(at(kCheckAfterClose + Delay{1}));

    EXPECT_EQ(transportLog_.starts, 1U);
    EXPECT_EQ(service_.state(), BleState::Running);
}

/// A record that waits for a closed window is read at the checks only, not
/// at every tick in between.
// uses-cert: stamp GOLD 1EB9-FD9C-AF8D-62B1
TEST_F(ClosedWindowFixture, AWaitingRecordIsReadOnlyAtTheChecks)
{
    closeTheWindow();
    rig_.installPassword(kPassword);
    service_.tick(at(kCheckAfterClose));
    const std::size_t loads = rig_.storeLog.loads;

    service_.tick(at(kCheckAfterClose + Delay{1}));

    EXPECT_EQ(rig_.storeLog.loads, loads);
    EXPECT_EQ(transportLog_.startAttempts, 0U);
}
