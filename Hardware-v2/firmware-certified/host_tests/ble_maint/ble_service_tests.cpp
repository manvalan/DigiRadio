// uses-cert: stamp-file GOLD A747-BE68-69B6-BBA1
/// @file
/// Host tests of the maintenance service: whether the BLE runs depends on the
/// stored password, the advertising follows the Wi-Fi link, and failed
/// sessions make the next ones wait.

#include <cstddef>

#include <gtest/gtest.h>

#include "ble_maint/ble_constants.hpp"
#include "ble_maint/ble_service.hpp"
#include "fake_ble_transport.hpp"
#include "fake_password_store.hpp"
#include "password_endpoint_rig.hpp"
#include "password_test_constants.hpp"

namespace {

using ble_maint::AdvertisingMode;
using ble_maint::BleState;
using ble_maint_test::PasswordRig;

/// A valid, plainly fake password.
constexpr char kPassword[] = "fake-first-password";

/// Fixture: a service over a store that the test fills, a fake transport and
/// a fake link.
// uses-cert: stamp GOLD 6199-DF2C-EF1E-59C0
class ServiceFixture : public ::testing::Test {
protected:
    PasswordRig rig_;
    ble_maint_test::TransportLog transportLog_;
    ble_maint_test::FakeTransport transport_{transportLog_};
    ble_maint_test::FakeLink link_;
    ble_maint::SessionGate gate_{rig_.guard, rig_.time.clock};
    ble_maint::BleService service_{ble_maint::BleServiceParts{
        rig_.store, transport_, link_, gate_}};
};

}  // namespace

/// With no password stored, the BLE stays off and the transport is not asked
/// to do anything.
// uses-cert: stamp GOLD 52F9-DA49-72E3-1BC1
TEST_F(ServiceFixture, NoPasswordKeepsTheBleOff)
{
    service_.tick(0);

    EXPECT_EQ(service_.state(), BleState::NoPassword);
    EXPECT_EQ(transportLog_.starts, 0U);
    EXPECT_TRUE(transportLog_.advertised.empty());
}

/// A corrupt record, or one that cannot be read, keeps the BLE off with its
/// own reason.
// uses-cert: stamp GOLD FD7E-5F79-A956-05E4
TEST_F(ServiceFixture, BadRecordsKeepTheBleOffWithTheirReason)
{
    rig_.store.failLoadWith(ble_maint::StoreError::Corrupt);
    service_.tick(0);
    EXPECT_EQ(service_.state(), BleState::RecordCorrupt);

    rig_.store.failLoadWith(ble_maint::StoreError::ReadFailed);
    service_.tick(ble_maint::kBleRecheckMs);
    EXPECT_EQ(service_.state(), BleState::StoreUnreadable);
    EXPECT_EQ(transportLog_.starts, 0U);
}

/// With a password, the transport starts once and advertises slowly while
/// the Wi-Fi link is up.
// uses-cert: stamp GOLD 464D-DAE0-2955-4113
TEST_F(ServiceFixture, PasswordStartsTheTransportSlowWhileWifiIsUp)
{
    rig_.installPassword(kPassword);
    link_.bringUp();

    service_.tick(0);
    service_.tick(1);

    EXPECT_EQ(service_.state(), BleState::Running);
    EXPECT_EQ(transportLog_.starts, 1U);
    ASSERT_EQ(transportLog_.advertised.size(), 1U);
    EXPECT_EQ(transportLog_.advertised.front().mode, AdvertisingMode::Slow);
    EXPECT_EQ(transportLog_.advertised.front().intervalMs,
              ble_maint::kAdvSlowIntervalMs);
}

/// When the Wi-Fi link goes down the advertising becomes fast, and it is
/// asked only when the mode changes.
// uses-cert: stamp GOLD 7F54-8A82-5D0F-E2DF
TEST_F(ServiceFixture, TheAdvertisingFollowsTheWifiLink)
{
    rig_.installPassword(kPassword);
    link_.bringUp();
    service_.tick(0);
    link_.takeDown();
    service_.tick(1);
    service_.tick(2);

    ASSERT_EQ(transportLog_.advertised.size(), 2U);
    EXPECT_EQ(transportLog_.advertised.back().mode, AdvertisingMode::Fast);
    EXPECT_EQ(transportLog_.advertised.back().intervalMs,
              ble_maint::kAdvFastIntervalMs);
}

/// A transport that cannot start leaves the BLE off, and says why.
// uses-cert: stamp GOLD B229-288B-3143-EC18
TEST_F(ServiceFixture, ATransportThatFailsLeavesTheBleOff)
{
    rig_.installPassword(kPassword);
    transport_.failToStart();

    service_.tick(0);

    EXPECT_EQ(service_.state(), BleState::TransportFailed);
    EXPECT_TRUE(transportLog_.advertised.empty());
}

/// Shutting down stops the transport once, and nothing advertises after.
// uses-cert: stamp GOLD 2954-A7B1-38B6-F7E4
TEST_F(ServiceFixture, ShutdownStopsTheTransport)
{
    rig_.installPassword(kPassword);
    service_.tick(0);

    service_.shutdown();
    service_.tick(1);

    EXPECT_EQ(transportLog_.stops, 1U);
    EXPECT_EQ(service_.state(), BleState::Stopped);
    EXPECT_EQ(transportLog_.advertised.size(), 1U);
}

/// Setting the password while the BLE is closed opens it at the next check,
/// without a restart.
// uses-cert: stamp GOLD CF9B-D97F-0B34-C724
TEST_F(ServiceFixture, SettingThePasswordOpensTheBle)
{
    service_.tick(0);
    rig_.installPassword(kPassword);

    service_.tick(ble_maint::kBleRecheckMs);

    EXPECT_EQ(service_.state(), BleState::Running);
}

/// Changing the password while the BLE runs restarts the transport with the
/// new record; an unchanged record leaves it alone.
// uses-cert: stamp GOLD 297B-4385-B42E-5352
TEST_F(ServiceFixture, ChangingThePasswordRestartsTheTransport)
{
    rig_.installPassword(kPassword);
    service_.tick(0);
    service_.tick(ble_maint::kBleRecheckMs);
    EXPECT_EQ(transportLog_.starts, 1U);

    rig_.installPassword("fake-second-password");
    service_.tick(2 * ble_maint::kBleRecheckMs);

    EXPECT_EQ(transportLog_.starts, 2U);
    EXPECT_EQ(transportLog_.stops, 1U);
    EXPECT_EQ(service_.state(), BleState::Running);
}

/// While a wait is running the advertising is switched off, so that no new
/// session can be started; it comes back when the wait is over.
// uses-cert: stamp GOLD 5D4E-78BC-D7D4-99EE
TEST_F(ServiceFixture, TheAdvertisingStopsWhileAWaitRuns)
{
    rig_.installPassword(kPassword);
    link_.bringUp();
    service_.tick(0);
    for (std::size_t index = 0; index < ble_maint::kBleFailuresBeforeWait;
         ++index) {
        gate_.failed();
    }

    service_.tick(1);
    EXPECT_EQ(transportLog_.advertised.back().mode, AdvertisingMode::Off);
    rig_.time.clock.setMs(ble_maint::kBleBaseWaitMs);
    service_.tick(2);

    EXPECT_EQ(transportLog_.advertised.back().mode, AdvertisingMode::Slow);
}

/// A closed BLE looks for a password again after the approved interval, not
/// before: the interval is pinned here so that a change of the constant makes
/// a test fail.
// uses-cert: stamp GOLD 6DF6-3BCD-DCDA-20F5
TEST_F(ServiceFixture, TheRecheckIntervalIsTheApprovedOne)
{
    EXPECT_EQ(ble_maint::kBleRecheckMs, ble_maint_test::kApprovedRecheckMs);

    service_.tick(0);
    rig_.installPassword(kPassword);
    service_.tick(ble_maint_test::kApprovedRecheckMs - 1);
    EXPECT_EQ(service_.state(), BleState::NoPassword);

    service_.tick(ble_maint_test::kApprovedRecheckMs);
    EXPECT_EQ(service_.state(), BleState::Running);
}
