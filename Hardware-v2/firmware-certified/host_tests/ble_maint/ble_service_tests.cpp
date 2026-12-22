// uses-cert: stamp-file GOLD 4D59-7BDD-693C-B63B
/// @file
/// Host tests of the maintenance service: whether the BLE runs depends on the
/// stored password, the advertising follows the Wi-Fi link, and failed
/// sessions make the next ones wait.

#include <cstddef>
#include <cstdint>

#include <gtest/gtest.h>

#include "ble_maint/ble_constants.hpp"
#include "ble_maint/ble_service.hpp"
#include "fake_ble_transport.hpp"
#include "fake_password_store.hpp"
#include "password_endpoint_rig.hpp"
#include "password_test_constants.hpp"
#include "../instant_at.hpp"

namespace {

using test_time::at;

/// A duration of the service.
using Delay = core::Delay<core::ms>;

using ble_maint::AdvertisingMode;
using ble_maint::BleState;
using ble_maint_test::PasswordRig;

/// A valid, plainly fake password.
constexpr char kPassword[] = "fake-first-password";

/// What the tests watch besides the transport: how many checks of the record
/// ran, and the state the service published.
// uses-cert: stamp GOLD B278-FDF8-4D3D-3895
struct Observed {
    /// Checks of the record the test has made due so far.
    std::uint32_t checks = 0;

    /// State the service publishes for the health card.
    boot::BleStatusCell status;
};

/// Fixture: a service over a store that the test fills, a fake transport and
/// a fake link.
// uses-cert: stamp GOLD B598-00C0-B7E9-DF9B
class ServiceFixture : public ::testing::Test {
protected:
    PasswordRig rig_;
    ble_maint_test::TransportLog transportLog_;
    ble_maint_test::FakeTransport transport_{transportLog_};
    ble_maint_test::FakeLink link_;
    ble_maint::SessionGate gate_{rig_.guard, rig_.time.clock};
    ble_maint::BleService service_{ble_maint::BleServiceParts{
        rig_.store, transport_, link_, gate_, observed_.status}};
    Observed observed_;

    /// Ticks at the time of the next check of the record.
    // uses-cert: stamp GOLD B9E4-0E40-90B7-4613
    void nextCheck()
    {
        service_.tick(at(ble_maint::kBleRecheck * ++observed_.checks));
    }

    /// Wrong passwords enough to make the next sessions wait.
    // uses-cert: stamp GOLD AC9D-55B3-38EF-06AC
    void startAWait()
    {
        for (std::size_t index = 0;
             index < ble_maint::kBleFailuresBeforeWait; ++index) {
            gate_.failed();
        }
    }

    /// Ticks just before the wait is over, when nothing may be asked of the
    /// transport, then at its end, when one new start must be.
    // uses-cert: stamp GOLD 9ED5-E33A-FD33-5D6B
    void expectAttemptAfter(Delay from, Delay wait)
    {
        const std::size_t before = transportLog_.startAttempts;
        service_.tick(at(from + wait - Delay{1}));
        EXPECT_EQ(transportLog_.startAttempts, before) << wait.value();
        service_.tick(at(from + wait));
        EXPECT_EQ(transportLog_.startAttempts, before + 1) << wait.value();
    }
};

}  // namespace

/// With no password stored, the BLE stays off and the transport is not asked
/// to do anything.
// uses-cert: stamp GOLD B36E-7987-3059-3217
TEST_F(ServiceFixture, NoPasswordKeepsTheBleOff)
{
    service_.tick(at(Delay{0}));

    EXPECT_EQ(service_.state(), BleState::NoPassword);
    EXPECT_EQ(transportLog_.starts, 0U);
    EXPECT_TRUE(transportLog_.advertised.empty());
}

/// A corrupt record, or one that cannot be read, keeps the BLE off with its
/// own reason.
// uses-cert: stamp GOLD 84F2-5540-1E74-E424
TEST_F(ServiceFixture, BadRecordsKeepTheBleOffWithTheirReason)
{
    rig_.store.failLoadWith(ble_maint::StoreError::Corrupt);
    service_.tick(at(Delay{0}));
    EXPECT_EQ(service_.state(), BleState::RecordCorrupt);

    rig_.store.failLoadWith(ble_maint::StoreError::ReadFailed);
    service_.tick(at(ble_maint::kBleRecheck));
    EXPECT_EQ(service_.state(), BleState::StoreUnreadable);
    EXPECT_EQ(transportLog_.starts, 0U);
}

/// With a password, the transport starts once and advertises slowly while
/// the Wi-Fi link is up.
// uses-cert: stamp GOLD 01AE-1C76-20D4-1C8E
TEST_F(ServiceFixture, PasswordStartsTheTransportSlowWhileWifiIsUp)
{
    rig_.installPassword(kPassword);
    link_.bringUp();

    service_.tick(at(Delay{0}));
    service_.tick(at(Delay{1}));

    EXPECT_EQ(service_.state(), BleState::Running);
    EXPECT_EQ(transportLog_.starts, 1U);
    ASSERT_EQ(transportLog_.advertised.size(), 1U);
    EXPECT_EQ(transportLog_.advertised.front().mode, AdvertisingMode::Slow);
    EXPECT_EQ(transportLog_.advertised.front().interval,
              ble_maint::kAdvSlowInterval);
}

/// When the Wi-Fi link goes down the advertising becomes fast, and it is
/// asked only when the mode changes.
// uses-cert: stamp GOLD 3D9C-CF3E-6BB0-4028
TEST_F(ServiceFixture, TheAdvertisingFollowsTheWifiLink)
{
    rig_.installPassword(kPassword);
    link_.bringUp();
    service_.tick(at(Delay{0}));
    link_.takeDown();
    service_.tick(at(Delay{1}));
    service_.tick(at(Delay{2}));

    ASSERT_EQ(transportLog_.advertised.size(), 2U);
    EXPECT_EQ(transportLog_.advertised.back().mode, AdvertisingMode::Fast);
    EXPECT_EQ(transportLog_.advertised.back().interval,
              ble_maint::kAdvFastInterval);
}

/// A transport that cannot start leaves the BLE off, and says why.
// uses-cert: stamp GOLD 1EFD-E4C5-CC2E-0E96
TEST_F(ServiceFixture, ATransportThatFailsLeavesTheBleOff)
{
    rig_.installPassword(kPassword);
    transport_.failToStart();

    service_.tick(at(Delay{0}));

    EXPECT_EQ(service_.state(), BleState::TransportFailed);
    EXPECT_TRUE(transportLog_.advertised.empty());
}

/// Shutting down stops the transport once, and nothing advertises after.
// uses-cert: stamp GOLD 1B06-9C0A-CE67-DAA5
TEST_F(ServiceFixture, ShutdownStopsTheTransport)
{
    rig_.installPassword(kPassword);
    service_.tick(at(Delay{0}));

    service_.shutdown();
    service_.tick(at(Delay{1}));

    EXPECT_EQ(transportLog_.stops, 1U);
    EXPECT_EQ(service_.state(), BleState::Stopped);
    EXPECT_EQ(transportLog_.advertised.size(), 1U);
}

/// Setting the password while the BLE is closed opens it at the next check,
/// without a restart.
// uses-cert: stamp GOLD 7740-D789-6897-56D6
TEST_F(ServiceFixture, SettingThePasswordOpensTheBle)
{
    service_.tick(at(Delay{0}));
    rig_.installPassword(kPassword);

    service_.tick(at(ble_maint::kBleRecheck));

    EXPECT_EQ(service_.state(), BleState::Running);
}

/// Changing the password while the BLE runs restarts the transport with the
/// new record; an unchanged record leaves it alone.
// uses-cert: stamp GOLD 70F4-4323-FD53-9695
TEST_F(ServiceFixture, ChangingThePasswordRestartsTheTransport)
{
    rig_.installPassword(kPassword);
    service_.tick(at(Delay{0}));
    service_.tick(at(ble_maint::kBleRecheck));
    EXPECT_EQ(transportLog_.starts, 1U);

    rig_.installPassword("fake-second-password");
    service_.tick(at(ble_maint::kBleRecheck * 2));

    EXPECT_EQ(transportLog_.starts, 2U);
    EXPECT_EQ(transportLog_.stops, 1U);
    EXPECT_EQ(service_.state(), BleState::Running);
}

/// While a wait is running the advertising is switched off, so that no new
/// session can be started; it comes back when the wait is over.
// uses-cert: stamp GOLD 83A5-CEEB-3E9B-866B
TEST_F(ServiceFixture, TheAdvertisingStopsWhileAWaitRuns)
{
    rig_.installPassword(kPassword);
    link_.bringUp();
    service_.tick(at(Delay{0}));
    for (std::size_t index = 0; index < ble_maint::kBleFailuresBeforeWait;
         ++index) {
        gate_.failed();
    }

    service_.tick(at(Delay{1}));
    EXPECT_EQ(transportLog_.advertised.back().mode, AdvertisingMode::Off);
    EXPECT_EQ(observed_.status.get(), boot::BleStatus::Locked);
    rig_.time.clock.setUptime(ble_maint::kBleBaseWait);
    service_.tick(at(Delay{2}));

    EXPECT_EQ(transportLog_.advertised.back().mode, AdvertisingMode::Slow);
    EXPECT_EQ(observed_.status.get(), boot::BleStatus::Running);
}

/// A closed BLE looks for a password again after the approved interval, not
/// before: the interval is pinned here so that a change of the constant makes
/// a test fail.
// uses-cert: stamp GOLD 6E30-7D40-AA08-8700
TEST_F(ServiceFixture, TheRecheckIntervalIsTheApprovedOne)
{
    EXPECT_EQ(ble_maint::kBleRecheck, ble_maint_test::kApprovedRecheck);

    service_.tick(at(Delay{0}));
    rig_.installPassword(kPassword);
    service_.tick(at(ble_maint_test::kApprovedRecheck - Delay{1}));
    EXPECT_EQ(service_.state(), BleState::NoPassword);

    service_.tick(at(ble_maint_test::kApprovedRecheck));
    EXPECT_EQ(service_.state(), BleState::Running);
}

/// A record that is gone while the BLE runs closes it, but only at the
/// second check in a row: one miss may be a passing fault.
// uses-cert: stamp GOLD EEE9-2976-36BC-4579
TEST_F(ServiceFixture, ALostRecordClosesTheBleAtTheSecondCheck)
{
    rig_.installPassword(kPassword);
    service_.tick(at(Delay{0}));
    rig_.store.forget();

    nextCheck();
    EXPECT_EQ(service_.state(), BleState::Running);
    EXPECT_EQ(transportLog_.stops, 0U);

    nextCheck();
    EXPECT_EQ(service_.state(), BleState::NoPassword);
    EXPECT_EQ(transportLog_.stops, 1U);
}

/// A corrupt record closes the BLE the same way, with its own reason.
// uses-cert: stamp GOLD 296C-AE66-87E1-6A97
TEST_F(ServiceFixture, ACorruptRecordClosesTheBleAtTheSecondCheck)
{
    rig_.installPassword(kPassword);
    service_.tick(at(Delay{0}));
    rig_.store.failLoadWith(ble_maint::StoreError::Corrupt);

    nextCheck();
    EXPECT_EQ(service_.state(), BleState::Running);

    nextCheck();
    EXPECT_EQ(service_.state(), BleState::RecordCorrupt);
    EXPECT_EQ(transportLog_.stops, 1U);
}

/// A good read between two misses starts the count again.
// uses-cert: stamp GOLD A8D0-06B2-1E5B-6013
TEST_F(ServiceFixture, AGoodReadRestartsTheCountOfMisses)
{
    rig_.installPassword(kPassword);
    service_.tick(at(Delay{0}));
    const auto saved = rig_.store.held();
    ASSERT_TRUE(saved.has_value());
    rig_.store.forget();
    nextCheck();
    rig_.store.hold(*saved);
    nextCheck();
    rig_.store.forget();

    nextCheck();

    EXPECT_EQ(service_.state(), BleState::Running);
    EXPECT_EQ(transportLog_.stops, 0U);
}

/// A store that cannot be read never closes the BLE, and it breaks the row
/// of misses: it says nothing about the record.
// uses-cert: stamp GOLD FE5B-C947-B668-36D7
TEST_F(ServiceFixture, AnUnreadableStoreNeverClosesTheBle)
{
    rig_.installPassword(kPassword);
    service_.tick(at(Delay{0}));
    rig_.store.failLoadWith(ble_maint::StoreError::ReadFailed);
    nextCheck();
    nextCheck();
    nextCheck();
    EXPECT_EQ(service_.state(), BleState::Running);

    rig_.store.loadWorks();
    rig_.store.forget();
    nextCheck();
    EXPECT_EQ(service_.state(), BleState::Running);
    EXPECT_EQ(transportLog_.stops, 0U);
}

/// After it closed, a new password opens the BLE again.
// uses-cert: stamp GOLD 81BD-DA7A-82A8-1580
TEST_F(ServiceFixture, ANewPasswordOpensTheBleAgainAfterItClosed)
{
    rig_.installPassword(kPassword);
    service_.tick(at(Delay{0}));
    rig_.store.forget();
    nextCheck();
    nextCheck();
    ASSERT_EQ(service_.state(), BleState::NoPassword);

    rig_.installPassword("fake-second-password");
    nextCheck();

    EXPECT_EQ(service_.state(), BleState::Running);
    EXPECT_EQ(transportLog_.starts, 2U);
}

/// A read that fails between two corrupt reads breaks the row: the BLE stays
/// open.
// uses-cert: stamp GOLD 1139-BCC9-039C-CE2C
TEST_F(ServiceFixture, AReadFailureBetweenTwoCorruptReadsKeepsTheBleOpen)
{
    rig_.installPassword(kPassword);
    service_.tick(at(Delay{0}));
    rig_.store.failLoadWith(ble_maint::StoreError::Corrupt);
    nextCheck();
    rig_.store.failLoadWith(ble_maint::StoreError::ReadFailed);
    nextCheck();
    rig_.store.failLoadWith(ble_maint::StoreError::Corrupt);

    nextCheck();

    EXPECT_EQ(service_.state(), BleState::Running);
    EXPECT_EQ(transportLog_.stops, 0U);
}

/// After the BLE closed and opened again, one miss is not enough to close it
/// again: the count of misses starts from zero.
// uses-cert: stamp GOLD 9447-85FF-927D-6DC0
TEST_F(ServiceFixture, AReopenedBleNeedsTwoMissesToCloseAgain)
{
    rig_.installPassword(kPassword);
    service_.tick(at(Delay{0}));
    rig_.store.forget();
    nextCheck();
    nextCheck();
    ASSERT_EQ(service_.state(), BleState::NoPassword);
    rig_.installPassword("fake-second-password");
    nextCheck();
    ASSERT_EQ(service_.state(), BleState::Running);
    rig_.store.forget();

    nextCheck();

    EXPECT_EQ(service_.state(), BleState::Running);
}

/// The state of the service is published, so that the health card tells why
/// the BLE is closed and when it runs.
// uses-cert: stamp GOLD 4884-4C87-0BA6-8CC2
TEST_F(ServiceFixture, PublishesItsStateForTheHealthCard)
{
    service_.tick(at(Delay{0}));
    EXPECT_EQ(observed_.status.get(), boot::BleStatus::NoPassword);

    rig_.store.failLoadWith(ble_maint::StoreError::Corrupt);
    service_.tick(at(ble_maint::kBleRecheck));
    EXPECT_EQ(observed_.status.get(), boot::BleStatus::RecordCorrupt);

    service_.shutdown();
    EXPECT_EQ(observed_.status.get(), boot::BleStatus::Stopped);
}

/// When the advertising does not come back after a wait, the BLE is not
/// shown as running: the failure is published and the link is closed.
// uses-cert: stamp GOLD 7C14-B9CC-47A4-6DC0
TEST_F(ServiceFixture, AFailedRestartAfterAWaitIsReported)
{
    rig_.installPassword(kPassword);
    service_.tick(at(Delay{0}));
    startAWait();
    service_.tick(at(Delay{1}));
    transport_.failToAdvertise();
    rig_.time.clock.setUptime(ble_maint::kBleBaseWait);

    service_.tick(at(ble_maint::kBleBaseWait));

    EXPECT_EQ(service_.state(), BleState::TransportFailed);
    EXPECT_EQ(observed_.status.get(), boot::BleStatus::TransportFailed);
    EXPECT_EQ(transportLog_.stops, 1U);
}

/// An advertise that fails right after the start is visible too.
// uses-cert: stamp GOLD 72E0-CAD6-1467-7F17
TEST_F(ServiceFixture, AFailedAdvertiseIsVisible)
{
    rig_.installPassword(kPassword);
    transport_.failToAdvertise();

    service_.tick(at(Delay{0}));

    EXPECT_EQ(service_.state(), BleState::TransportFailed);
    EXPECT_EQ(observed_.status.get(), boot::BleStatus::TransportFailed);
}

/// A stack that did not start is tried again after the first wait, and a
/// good second attempt brings the BLE back.
// uses-cert: stamp GOLD 3D1B-36F9-1482-1588
TEST_F(ServiceFixture, AFailedStartIsRetriedAndRecovers)
{
    rig_.installPassword(kPassword);
    transport_.failToStart();
    service_.tick(at(Delay{0}));
    transport_.startWorks();

    expectAttemptAfter(Delay{0}, ble_maint_test::kApprovedRetryWaits.front());

    EXPECT_EQ(service_.state(), BleState::Running);
    EXPECT_EQ(observed_.status.get(), boot::BleStatus::Running);
    EXPECT_EQ(transportLog_.advertised.size(), 1U);
}

/// Repeated failures wait longer each time, up to the ceiling.
// uses-cert: stamp GOLD ECB9-E0D8-B650-73C2
TEST_F(ServiceFixture, RepeatedStartFailuresWaitLongerUpToTheCeiling)
{
    rig_.installPassword(kPassword);
    transport_.failToStart();
    service_.tick(at(Delay{0}));
    Delay now{0};
    boot::BleFailureCount failures = 1;

    for (const Delay wait : ble_maint_test::kApprovedRetryWaits) {
        expectAttemptAfter(now, wait);
        now = now + wait;
        EXPECT_EQ(observed_.status.stackFailuresInARow(), ++failures);
    }

    EXPECT_EQ(service_.state(), BleState::TransportFailed);
}

/// A start that works is not enough to reset the waits: as long as the
/// advertising fails, they keep growing.
// uses-cert: stamp GOLD 4BBC-6C8E-4C51-1119
TEST_F(ServiceFixture, RepeatedAdvertiseFailuresWaitLongerToo)
{
    rig_.installPassword(kPassword);
    transport_.failToAdvertise();
    service_.tick(at(Delay{0}));
    Delay now{0};

    for (const Delay wait : ble_maint_test::kApprovedRetryWaits) {
        expectAttemptAfter(now, wait);
        now = now + wait;
    }

    EXPECT_EQ(service_.state(), BleState::TransportFailed);
}

/// Once the BLE advertises again, the next failure waits the first wait.
// uses-cert: stamp GOLD E3B1-A023-1157-6B92
TEST_F(ServiceFixture, ARecoveredBleStartsFromTheFirstWaitAgain)
{
    const Delay first = ble_maint_test::kApprovedRetryWaits.front();
    rig_.installPassword(kPassword);
    link_.bringUp();
    transport_.failToAdvertise();
    service_.tick(at(Delay{0}));
    expectAttemptAfter(Delay{0}, first);
    EXPECT_EQ(observed_.status.stackFailuresInARow(), 2U);
    transport_.advertiseWorks();
    expectAttemptAfter(first, ble_maint_test::kApprovedRetryWaits[1]);
    ASSERT_EQ(service_.state(), BleState::Running);
    EXPECT_EQ(observed_.status.stackFailuresInARow(), 0U);
    transport_.failToAdvertise();
    link_.takeDown();
    const Delay lost = first * 2 * 2;

    service_.tick(at(lost));

    ASSERT_EQ(service_.state(), BleState::TransportFailed);
    expectAttemptAfter(lost, first);
}
