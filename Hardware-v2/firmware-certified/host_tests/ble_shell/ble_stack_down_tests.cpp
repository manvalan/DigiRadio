// uses-cert: stamp-file GOLD 9ABE-96EE-EF6A-0A09
/// @file
/// The maintenance BLE with the network stack down: the service over the
/// real link, router and endpoints, up to the answer of wifi-set.

#include <string>

#include <gtest/gtest.h>

#include "ble_stack_down_fixture.hpp"

namespace {

using ble_maint::BleState;
using ble_shell_test::StackDownFixture;
using commands::CommandId;
using test_time::at;

}  // namespace

/// The network is being retried: the BLE starts, a session opens, status
/// tells the state and wifi-set stores the network.
// uses-cert: stamp GOLD B048-65FF-A882-C09C
TEST_F(StackDownFixture, TheBleWorksUpToTheAnswerOfWifiSet)
{
    tickAt(core::Delay<core::ms>{0});
    ASSERT_EQ(service_.state(), BleState::Running);
    gate_.succeeded();

    const auto status = send("status", {});
    const auto stored = send("wifi-set", ble_shell_test::kWifiSetBody);

    EXPECT_NE(status.body.find(R"("stack":"retrying")"), std::string::npos)
        << status.body;
    EXPECT_EQ(stored.status, boot::HttpStatus::Ok);
    EXPECT_NE(stored.body.find("stored"), std::string::npos) << stored.body;
    EXPECT_EQ(board_.store.sink.savedSsid(), ble_shell_test::kWifiSetSsid);
}

/// Without the event loop the BLE says why, and comes up with the loop.
// uses-cert: stamp GOLD 7B54-B72B-773C-7B71
TEST_F(StackDownFixture, TheBleWaitsForTheEventLoopAndRetries)
{
    seam_.log.refused.insert("register");
    tickAt(core::Delay<core::ms>{0});
    EXPECT_EQ(service_.state(), BleState::NoEventLoop);
    EXPECT_EQ(around_.status.get(), BleState::NoEventLoop);
    EXPECT_EQ(seam_.log.countOf("startBle"), 0);

    seam_.log.refused.clear();
    tickAt(ble_maint::kBleRetryBaseWait);

    EXPECT_EQ(service_.state(), BleState::Running);
    EXPECT_EQ(seam_.log.countOf("startBle"), 1);
}

/// Sessions that must wait right after the start: the stack is stopped only
/// once the host has synchronised, and that is not a failure.
// uses-cert: stamp GOLD E095-2F75-1A35-417B
TEST_F(StackDownFixture, AWaitRightAfterTheStartStopsOnceTheHostSynced)
{
    closeTheGate();
    tickAt(core::Delay<core::ms>{0});
    EXPECT_EQ(service_.state(), BleState::Running);
    EXPECT_EQ(seam_.log.countOf("stopBle"), 0);

    seam_.log.synced = true;
    tickAt(core::Delay<core::ms>{1});

    EXPECT_EQ(seam_.log.countOf("stopBle"), 1);
    EXPECT_EQ(around_.status.get(), BleState::Locked);
    EXPECT_EQ(around_.status.stackFailuresInARow(), 0U);
}

/// A half set up stack whose password is gone is still taken down.
// uses-cert: stamp GOLD 41F9-9100-2534-31C1
TEST_F(StackDownFixture, AHalfStartedStackGoesWithTheRecord)
{
    seam_.log.refused.insert("setSecurity");
    tickAt(core::Delay<core::ms>{0});
    EXPECT_EQ(service_.state(), BleState::TransportFailed);
    seam_.log.synced = true;
    rig_.store.forget();

    tickAt(ble_maint::kBleRetryBaseWait);

    EXPECT_EQ(service_.state(), BleState::NoPassword);
    EXPECT_EQ(seam_.log.countOf("stopBle"), 1);
}

/// The password changes before the host synchronised: the old stack cannot
/// be stopped yet, and after the sync it starts with the new record. The
/// records are told apart by the length of the verifier.
// uses-cert: stamp GOLD E099-1EEA-D911-AB91
TEST_F(StackDownFixture, APasswordChangedBeforeTheSyncStartsWithTheNewRecord)
{
    tickAt(core::Delay<core::ms>{0});
    rig_.crypto.math.giveVerifierOfLength(ble_maint::kSrpVerifierMaxBytes);
    rig_.installPassword("fake-second-password");

    tickAt(ble_maint::kBleRecheck);
    EXPECT_EQ(service_.state(), BleState::TransportFailed);
    EXPECT_EQ(seam_.log.countOf("stopBle"), 0);
    EXPECT_EQ(seam_.log.countOf("setSecurity"), 1);

    seam_.log.synced = true;
    tickAt(ble_maint::kBleRecheck + ble_maint::kBleRetryBaseWait);

    EXPECT_EQ(service_.state(), BleState::Running);
    EXPECT_EQ(seam_.log.countOf("stopBle"), 1);
    EXPECT_EQ(seam_.log.countOf("setSecurity"), 2);
    EXPECT_EQ(seam_.log.verifierBytes, ble_maint::kSrpVerifierMaxBytes);
}
