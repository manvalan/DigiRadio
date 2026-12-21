// uses-cert: stamp-file GOLD F358-FEF8-2EF2-FC84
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

namespace {

using ble_maint::AdvertisingMode;
using ble_maint::BleState;
using ble_maint_test::PasswordRig;

/// A valid, plainly fake password.
constexpr char kPassword[] = "fake-first-password";

/// Fixture: a service over a store that the test fills, a fake transport and
/// a fake link.
// uses-cert: stamp GOLD B41A-5CEC-1CFE-644F
class ServiceFixture : public ::testing::Test {
protected:
    PasswordRig rig_;
    ble_maint_test::TransportLog transportLog_;
    ble_maint_test::FakeTransport transport_{transportLog_};
    ble_maint_test::FakeLink link_;
    ble_maint::BleService service_{ble_maint::BleServiceParts{
        rig_.store, transport_, link_, rig_.guard, rig_.time.clock}};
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

/// Sessions are admitted while the guard says the channel is free.
// uses-cert: stamp GOLD 1896-A310-0154-E192
TEST_F(ServiceFixture, SessionsAreAdmittedWhileTheChannelIsFree)
{
    EXPECT_EQ(service_.admitSession(), ble_maint::SessionVerdict::Admit);
}

/// After the tolerated failed sessions the next ones are told to wait, and
/// admitted again once the wait is over.
// uses-cert: stamp GOLD 571A-A38A-A1CC-F6FA
TEST_F(ServiceFixture, FailedSessionsMakeTheNextOnesWait)
{
    for (std::size_t index = 0; index < ble_maint::kBleFailuresBeforeWait;
         ++index) {
        service_.sessionFailed();
    }

    EXPECT_EQ(service_.admitSession(), ble_maint::SessionVerdict::Wait);
    rig_.time.clock.setMs(ble_maint::kBleBaseWaitMs);
    EXPECT_EQ(service_.admitSession(), ble_maint::SessionVerdict::Admit);
}

/// A session that succeeds forgets the failures.
// uses-cert: stamp GOLD 8468-AC95-ED06-DBF6
TEST_F(ServiceFixture, ASuccessfulSessionClearsTheFailures)
{
    for (std::size_t index = 0; index < ble_maint::kBleFailuresBeforeWait;
         ++index) {
        service_.sessionFailed();
    }
    service_.sessionSucceeded();

    EXPECT_EQ(service_.admitSession(), ble_maint::SessionVerdict::Admit);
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
