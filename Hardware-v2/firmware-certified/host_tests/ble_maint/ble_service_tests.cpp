// uses-cert: stamp-file GOLD 77C0-2952-CB8D-EC18
/// @file
/// Host tests of the maintenance service: whether the BLE runs depends on the
/// stored password, the advertising follows the Wi-Fi link, and failed
/// sessions make the next ones wait.

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

#include <gtest/gtest.h>

#include "ble_maint/ble_constants.hpp"
#include "ble_maint/ble_service.hpp"
#include "boot/health_render.hpp"
#include "boot/health_sections.hpp"
#include "fake_ble_transport.hpp"
#include "fake_password_store.hpp"
#include "password_endpoint_rig.hpp"
#include "password_test_constants.hpp"

namespace {

using ble_maint::AdvertisingMode;
using ble_maint::BleState;
using ble_maint_test::PasswordRig;

/// The health members of the record, with nothing and with a newer record.
constexpr char kNoRecordNews[] = R"("ble_record":null)";
constexpr char kNewerRecordNews[] = R"("ble_record":"newer_record")";

/// A valid, plainly fake password.
constexpr char kPassword[] = "fake-first-password";

/// What the tests watch besides the transport: how many checks of the record
/// ran, and the state the service published.
// uses-cert: stamp GOLD F787-9929-0C5D-E893
struct Observed {
    /// Checks of the record the test has made due so far.
    std::uint32_t checks = 0;

    /// State the service publishes for the health card.
    boot::BleStatusCell status;

    /// Health member the service writes.
    ble_maint::RecordHealthSection record;
};

/// Fixture: a service over a store that the test fills, a fake transport and
/// a fake link.
// uses-cert: stamp GOLD FDF8-C1B0-B8CC-99E7
class ServiceFixture : public ::testing::Test {
protected:
    PasswordRig rig_;
    ble_maint_test::TransportLog transportLog_;
    ble_maint_test::FakeTransport transport_{transportLog_};
    ble_maint_test::FakeLink link_;
    ble_maint::SessionGate gate_{rig_.guard, rig_.time.clock};
    ble_maint::BleService service_{ble_maint::BleServiceParts{
        rig_.store, transport_, link_, gate_, observed_.status,
        observed_.record}};
    Observed observed_;

    /// Ticks at the time of the next check of the record.
    // uses-cert: stamp GOLD 8945-BAB1-C464-FC47
    void nextCheck()
    {
        service_.tick(++observed_.checks * ble_maint::kBleRecheckMs);
    }

    /// The health card with the member of the record.
    // uses-cert: stamp GOLD 37EA-8422-CFDD-C4E8
    std::string card() const
    {
        const auto list = std::to_array<const boot::IHealthSection*>(
            {&observed_.record});
        const auto sections = boot::HealthSections::create(list);
        return boot::renderHealth(boot::HealthReport{}, boot::BuildInfo{},
                                  sections.value());
    }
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
// uses-cert: stamp GOLD E72F-282C-90A4-C1B4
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
    EXPECT_EQ(observed_.status.get(), boot::BleStatus::Locked);
    rig_.time.clock.setMs(ble_maint::kBleBaseWaitMs);
    service_.tick(2);

    EXPECT_EQ(transportLog_.advertised.back().mode, AdvertisingMode::Slow);
    EXPECT_EQ(observed_.status.get(), boot::BleStatus::Running);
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

/// A record that is gone while the BLE runs closes it, but only at the
/// second check in a row: one miss may be a passing fault.
// uses-cert: stamp GOLD 8A43-1874-4323-42A7
TEST_F(ServiceFixture, ALostRecordClosesTheBleAtTheSecondCheck)
{
    rig_.installPassword(kPassword);
    service_.tick(0);
    rig_.store.forget();

    nextCheck();
    EXPECT_EQ(service_.state(), BleState::Running);
    EXPECT_EQ(transportLog_.stops, 0U);

    nextCheck();
    EXPECT_EQ(service_.state(), BleState::NoPassword);
    EXPECT_EQ(transportLog_.stops, 1U);
}

/// A corrupt record closes the BLE the same way, with its own reason.
// uses-cert: stamp GOLD E349-7566-28A1-2551
TEST_F(ServiceFixture, ACorruptRecordClosesTheBleAtTheSecondCheck)
{
    rig_.installPassword(kPassword);
    service_.tick(0);
    rig_.store.failLoadWith(ble_maint::StoreError::Corrupt);

    nextCheck();
    EXPECT_EQ(service_.state(), BleState::Running);

    nextCheck();
    EXPECT_EQ(service_.state(), BleState::RecordCorrupt);
    EXPECT_EQ(transportLog_.stops, 1U);
}

/// A good read between two misses starts the count again.
// uses-cert: stamp GOLD A37F-D3C2-5A0E-F2EA
TEST_F(ServiceFixture, AGoodReadRestartsTheCountOfMisses)
{
    rig_.installPassword(kPassword);
    service_.tick(0);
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
// uses-cert: stamp GOLD E827-6611-50C3-8A39
TEST_F(ServiceFixture, AnUnreadableStoreNeverClosesTheBle)
{
    rig_.installPassword(kPassword);
    service_.tick(0);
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
// uses-cert: stamp GOLD 4F1B-7C93-A2E7-07FA
TEST_F(ServiceFixture, ANewPasswordOpensTheBleAgainAfterItClosed)
{
    rig_.installPassword(kPassword);
    service_.tick(0);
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
// uses-cert: stamp GOLD 08E1-4A8E-F070-9F17
TEST_F(ServiceFixture, AReadFailureBetweenTwoCorruptReadsKeepsTheBleOpen)
{
    rig_.installPassword(kPassword);
    service_.tick(0);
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
// uses-cert: stamp GOLD 6C7D-F078-BCF9-98B2
TEST_F(ServiceFixture, AReopenedBleNeedsTwoMissesToCloseAgain)
{
    rig_.installPassword(kPassword);
    service_.tick(0);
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
// uses-cert: stamp GOLD F00C-EF44-94DC-5B8C
TEST_F(ServiceFixture, PublishesItsStateForTheHealthCard)
{
    service_.tick(0);
    EXPECT_EQ(observed_.status.get(), boot::BleStatus::NoPassword);

    rig_.store.failLoadWith(ble_maint::StoreError::Corrupt);
    service_.tick(ble_maint::kBleRecheckMs);
    EXPECT_EQ(observed_.status.get(), boot::BleStatus::RecordCorrupt);

    service_.shutdown();
    EXPECT_EQ(observed_.status.get(), boot::BleStatus::Stopped);
}

/// A record of a newer version keeps the BLE off, is shown in health, and is
/// not written over.
// uses-cert: stamp GOLD 7B03-F072-D44C-F454
TEST_F(ServiceFixture, ANewerRecordKeepsTheBleOffAndIsReported)
{
    rig_.store.failLoadWith(ble_maint::StoreError::NewerVersion);
    service_.tick(0);
    nextCheck();
    nextCheck();

    EXPECT_EQ(service_.state(), BleState::StoreUnreadable);
    EXPECT_NE(card().find(kNewerRecordNews), std::string::npos);
    EXPECT_EQ(transportLog_.starts, 0U);
    EXPECT_EQ(rig_.storeLog.saves, 0U);
}

/// A newer record found while the BLE runs closes it at the second check.
// uses-cert: stamp GOLD 7AEE-E13C-2EA7-0F46
TEST_F(ServiceFixture, ANewerRecordClosesTheBleAtTheSecondCheck)
{
    rig_.installPassword(kPassword);
    service_.tick(0);
    EXPECT_NE(card().find(kNoRecordNews), std::string::npos);
    rig_.store.failLoadWith(ble_maint::StoreError::NewerVersion);

    nextCheck();
    EXPECT_EQ(service_.state(), BleState::Running);

    nextCheck();
    EXPECT_EQ(service_.state(), BleState::StoreUnreadable);
    EXPECT_EQ(transportLog_.stops, 1U);
    EXPECT_NE(card().find(kNewerRecordNews), std::string::npos);
}

/// A failed read says nothing about the record; a good one clears the news.
// uses-cert: stamp GOLD B85B-8776-75F9-5266
TEST_F(ServiceFixture, TheNewsOfANewerRecordLastsUntilTheRecordIsRead)
{
    rig_.store.failLoadWith(ble_maint::StoreError::NewerVersion);
    service_.tick(0);
    rig_.store.failLoadWith(ble_maint::StoreError::ReadFailed);
    nextCheck();
    EXPECT_NE(card().find(kNewerRecordNews), std::string::npos);

    rig_.store.loadWorks();
    rig_.installPassword(kPassword);
    nextCheck();

    EXPECT_NE(card().find(kNoRecordNews), std::string::npos);
    EXPECT_EQ(service_.state(), BleState::Running);
}
