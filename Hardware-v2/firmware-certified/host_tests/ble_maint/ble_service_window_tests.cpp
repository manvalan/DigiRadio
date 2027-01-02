// uses-cert: stamp-file GOLD 3E30-1660-AA21-DFF2
/// @file
/// Host tests of the maintenance service with its window: the BLE runs only
/// while the window is open, and never without a password.

#include <gtest/gtest.h>

#include "ble_maint/ble_window_constants.hpp"
#include "ble_service_fixture.hpp"

/// The advertising follows the window: off once the boot window is over on
/// a stable network, fast again when the address has been gone for 15 s.
/// It is asked only when the mode changes.
// uses-cert: stamp GOLD 6879-250C-4E02-F03E
TEST_F(ServiceFixture, TheAdvertisingFollowsTheWindow)
{
    rig_.installPassword(kPassword);
    windows_.link.bringUp();
    service_.tick(at(Delay{0}));
    service_.tick(at(ble_maint::kBleBootWindow));
    ASSERT_EQ(transportLog_.advertised.size(), 2U);
    EXPECT_EQ(transportLog_.advertised.back().mode, AdvertisingMode::Off);
    EXPECT_EQ(windows_.cell.shown().decision.state,
              ble_maint::WindowState::Closed);
    const Delay fall = ble_maint::kBleBootWindow + Delay{1};
    windows_.link.takeDown();
    service_.tick(at(fall));
    service_.tick(at(fall + ble_maint::kBleOpenAfterDown));
    service_.tick(at(fall + ble_maint::kBleOpenAfterDown + Delay{1}));

    ASSERT_EQ(transportLog_.advertised.size(), 2U + 1U);
    EXPECT_EQ(transportLog_.advertised.back().mode, AdvertisingMode::Fast);
    EXPECT_EQ(windows_.cell.shown().cycles, 2U);
}

/// An app session keeps the BLE advertising after the boot window.
// uses-cert: stamp GOLD B2AA-A495-54C3-8893
TEST_F(ServiceFixture, AnAppSessionKeepsTheBleOpen)
{
    rig_.installPassword(kPassword);
    windows_.link.bringUp();
    service_.tick(at(Delay{0}));
    gate_.succeeded();
    service_.tick(at(ble_maint::kBleBootWindow));
    EXPECT_EQ(transportLog_.advertised.back().mode, AdvertisingMode::Fast);
    EXPECT_EQ(transportLog_.advertised.size(), 1U);
}

/// Without a password the BLE stays off in an open window too.
// uses-cert: stamp GOLD 9ADB-F4B9-2E22-A255
TEST_F(ServiceFixture, NoPasswordKeepsTheBleOffInAnOpenWindow)
{
    windows_.link.takeDown();
    for (Delay now{0}; now <= ble_maint::kBleBootWindow;
         now = now + ble_maint::kBleRecheck) {
        service_.tick(at(now));
    }
    EXPECT_EQ(windows_.cell.shown().decision.state,
              ble_maint::WindowState::Open);
    EXPECT_EQ(transportLog_.starts, 0U);
    EXPECT_TRUE(transportLog_.advertised.empty());
}
