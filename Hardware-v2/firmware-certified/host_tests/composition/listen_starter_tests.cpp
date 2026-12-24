// uses-cert: stamp-file GOLD 71A1-240E-A3AA-3DCC
/// @file
/// Host tests of the switch-on by a listening command: what it asks, what it
/// refuses, what it records and when the preference is written.

#include <gtest/gtest.h>

#include "core/unit_ranges.hpp"
#include "listen_rig.hpp"
#include "power/ota_power_guard.hpp"
#include "power/radio_power.hpp"
#include "svc/station_constants.hpp"

namespace {

using listen_test::kAsked;
using listen_test::kSettled;
using listen_test::ListenRig;
using platform::PlatformError;

/// The station asked first.
const svc::TuneTarget kFirst{svc::kFmMin};
/// The station asked later.
const svc::TuneTarget kSecond{svc::kFmMax};

/// A refused play: its error, and nothing recorded nor stored.
// uses-cert: stamp GOLD 3BE0-6B4B-7759-D291
void expectRefused(ListenRig& rig, PlatformError error)
{
    ASSERT_TRUE(rig.memory.last.remember(kFirst));
    const auto answer = rig.play(kSecond);
    rig.starter.tick(kSettled);

    ASSERT_FALSE(answer.has_value());
    EXPECT_EQ(answer.error(), error);
    EXPECT_EQ(rig.memory.station(), kFirst);
    EXPECT_EQ(rig.preference.writes, 0);
}

/// A play with a restart pending: refused before anything is asked, with
/// nothing recorded nor stored.
// uses-cert: stamp GOLD 2719-4A5B-A9CF-C457
void expectRefusedForRestart(ListenRig& rig, core::Instant<core::ms> now)
{
    ASSERT_TRUE(rig.memory.last.remember(kFirst));
    rig.restart.value = boot::RestartPending::Yes;
    const int ons = rig.control.ons;
    const int reads = rig.control.reads;
    const auto answer =
        rig.starter.start(kSecond, commands::Channel::Http, now);

    ASSERT_FALSE(answer.has_value());
    EXPECT_EQ(answer.error(), PlatformError::RestartPending);
    EXPECT_EQ(rig.control.ons, ons);
    EXPECT_EQ(rig.control.reads, reads);
    EXPECT_EQ(rig.memory.station(), kFirst);
    EXPECT_EQ(rig.preference.writes, 0);
}

/// A radio that accepts every change of power.
// uses-cert: stamp GOLD 96EE-D07F-7715-5AA4
class QuietRadioPower final : public power::IRadioPower {
public:
    /// Succeeds.
    // uses-cert: stamp GOLD 9134-B9F0-7219-1122
    [[nodiscard]] platform::PlatformStatus setReducedTx() override
    {
        return {};
    }

    /// Succeeds.
    // uses-cert: stamp GOLD 00E5-4755-8528-3016
    [[nodiscard]] platform::PlatformStatus setNormalTx() override
    {
        return {};
    }
};

}  // namespace

// uses-cert: stamp GOLD FBF6-1084-C6CD-0ABD
TEST(ListenStarter, AlreadyOnWritesNothing)
{
    ListenRig rig;
    ASSERT_TRUE(rig.play(kFirst));
    rig.preference.writes = 0;
    const auto answer = rig.starter.start(kSecond, commands::Channel::Http,
                                          kSettled);

    EXPECT_EQ(answer, api::ListenStart::AlreadyOn);
    EXPECT_EQ(rig.control.ons, 1);
    EXPECT_EQ(rig.memory.station(), kFirst);
    EXPECT_EQ(rig.preference.writes, 0);
}

// uses-cert: stamp GOLD 4499-9545-3C58-65EC
TEST(ListenStarter, BleDoesNotSwitchOn)
{
    ListenRig rig;
    const auto answer =
        rig.starter.start(kFirst, commands::Channel::Ble, kAsked);

    ASSERT_FALSE(answer.has_value());
    EXPECT_EQ(answer.error(), PlatformError::Denied);
    EXPECT_EQ(rig.control.ons, 0);
    EXPECT_FALSE(rig.memory.station().has_value());
}

// uses-cert: stamp GOLD 6BD3-19B5-F659-308C
TEST(ListenStarter, AnOtaRefusalRecordsNothing)
{
    ListenRig rig;
    rig.domain.power.gate.lockForOta();

    expectRefused(rig, PlatformError::OtaInProgress);
}

// uses-cert: stamp GOLD 4863-E1A0-F078-2574
TEST(ListenStarter, ACriticalBatteryRefusalRecordsNothing)
{
    ListenRig rig;
    rig.domain.battery.note(power::BatteryState::Critical);

    expectRefused(rig, PlatformError::BatteryCritical);
}

// uses-cert: stamp GOLD 87CF-77AB-7CDD-D732
TEST(ListenStarter, AnUnsafeChargeRefusalRecordsNothing)
{
    ListenRig rig{power::ChargeSafety::fromBoot(
        std::unexpected(PlatformError::Nack))};

    expectRefused(rig, PlatformError::NotPowered);
}

// uses-cert: stamp GOLD 02CB-A206-179D-4242
TEST(ListenStarter, AcceptedKeepsTheStationButNotYetThePreference)
{
    ListenRig rig;

    EXPECT_EQ(rig.play(kFirst), api::ListenStart::Starting);
    EXPECT_EQ(rig.memory.station(), kFirst);
    rig.starter.tick(kAsked);
    EXPECT_EQ(rig.preference.writes, 0);
}

// uses-cert: stamp GOLD 8A5C-4551-4411-1511
TEST(ListenStarter, NoTargetKeepsTheLastStation)
{
    ListenRig rig;
    ASSERT_TRUE(rig.memory.last.remember(kFirst));
    const auto answer = rig.starter.start(std::nullopt,
                                          commands::Channel::Http, kAsked);

    EXPECT_EQ(answer, api::ListenStart::Starting);
    EXPECT_EQ(rig.memory.station(), kFirst);
}

// uses-cert: stamp GOLD 4FE0-B363-97FF-EE7E
TEST(ListenStarter, ASecondPlayWhileStartingOnlyMovesTheStation)
{
    ListenRig rig;
    ASSERT_TRUE(rig.play(kFirst));

    EXPECT_EQ(rig.play(kSecond), api::ListenStart::Starting);
    EXPECT_EQ(rig.control.ons, 1);
    EXPECT_EQ(rig.memory.station(), kSecond);
}

// uses-cert: stamp GOLD 0691-2FB5-7BDE-D325
TEST(ListenStarter, TheDomainComingUpStoresThePreferenceOnce)
{
    ListenRig rig;
    ASSERT_TRUE(rig.play(kFirst));
    rig.starter.tick(kSettled);
    rig.starter.tick(kSettled);

    EXPECT_TRUE(rig.listening());
    EXPECT_EQ(rig.preference.writes, 1);
}

// uses-cert: stamp GOLD D272-9A1D-FF50-8693
TEST(ListenStarter, APreferenceAlreadyOnIsNotWritten)
{
    ListenRig rig;
    rig.preference.value = power::AutoPreference::On;
    ASSERT_TRUE(rig.play(kFirst));
    rig.starter.tick(kSettled);

    EXPECT_EQ(rig.preference.writes, 0);
}

// uses-cert: stamp GOLD 790A-BD5F-C355-71E7
TEST(ListenStarter, ADomainThatFailsToComeUpStoresNothing)
{
    ListenRig rig;
    ASSERT_TRUE(rig.play(kFirst));
    ASSERT_TRUE(rig.domain.power.gate.shutDown());
    rig.starter.tick(kSettled);
    ASSERT_TRUE(rig.dispatcher.handleAnalog(
        commands::CommandId::AnalogOn, commands::Channel::Http, rig.control,
        kAsked));
    rig.starter.tick(kSettled);

    EXPECT_EQ(rig.preference.writes, 0);
}

// uses-cert: stamp GOLD 8F70-DA4A-900E-A7C9
TEST(ListenStarter, ListenedOverHttpStoresOnOnce)
{
    ListenRig rig;
    rig.starter.listened(commands::Channel::Http);
    rig.starter.listened(commands::Channel::Http);

    EXPECT_TRUE(rig.listening());
    EXPECT_EQ(rig.preference.writes, 1);
}

// uses-cert: stamp GOLD 1464-D9DE-FF16-1D40
TEST(ListenStarter, ListenedOverBleStoresNothing)
{
    ListenRig rig;
    rig.starter.listened(commands::Channel::Ble);

    EXPECT_EQ(rig.preference.writes, 0);
}

// uses-cert: stamp GOLD 7D24-A973-58F3-DA99
TEST(ListenStarter, ABatteryCutLeavesThePreference)
{
    ListenRig rig;
    rig.preference.value = power::AutoPreference::On;
    ASSERT_TRUE(rig.play(kFirst));
    ASSERT_TRUE(rig.dispatcher.cutAnalogForBattery(rig.control));

    EXPECT_TRUE(rig.listening());
    EXPECT_EQ(rig.preference.writes, 0);
}

// uses-cert: stamp GOLD F432-8D88-36A5-9422
TEST(ListenStarter, AnOtaCutLeavesThePreference)
{
    ListenRig rig;
    rig.preference.value = power::AutoPreference::On;
    ASSERT_TRUE(rig.play(kFirst));
    QuietRadioPower radio;
    power::OtaPowerGuard guard{{radio, rig.domain.power.gate}};
    ASSERT_TRUE(guard.begin());

    EXPECT_TRUE(rig.listening());
    EXPECT_EQ(rig.preference.writes, 0);
}

// uses-cert: stamp GOLD C7E1-720B-75FC-ECC9
TEST(ListenStarter, TheResumeTunesTheStationAskedLast)
{
    ListenRig rig;
    ASSERT_TRUE(rig.play(kFirst));
    ASSERT_TRUE(rig.play(kSecond));
    svc_test::FakeResumeBoard board;
    svc::ResumeRamp ramp{board};
    svc::PlaybackResume resume{{rig.memory.playback, board, board, board,
                                board, ramp}};
    ASSERT_TRUE(resume.step(kSettled));

    const auto frequency = std::get<core::Frequency<core::kHz>>(kSecond);
    EXPECT_EQ(board.script().log.back(),
              "tune " + std::to_string(frequency.value()));
}

// uses-cert: stamp GOLD DE5A-7797-E8B5-C41B
TEST(ListenStarter, APendingRestartRefusesWithTheDomainOff)
{
    ListenRig rig;

    expectRefusedForRestart(rig, kAsked);
}

// uses-cert: stamp GOLD 31EA-D9CD-2F1C-7309
TEST(ListenStarter, APendingRestartRefusesWhileTheDomainSettles)
{
    ListenRig rig;
    ASSERT_TRUE(rig.play(kFirst));

    expectRefusedForRestart(rig, kAsked);
}

// uses-cert: stamp GOLD 1CE1-D94C-949A-953D
TEST(ListenStarter, APendingRestartRefusesWithTheDomainOn)
{
    ListenRig rig;
    ASSERT_TRUE(rig.play(kFirst));

    expectRefusedForRestart(rig, kSettled);
}

// uses-cert: stamp GOLD 81E2-5955-13DF-E005
TEST(ListenStarter, ADomainComingUpBeforeARestartStoresNothing)
{
    ListenRig rig;
    ASSERT_TRUE(rig.play(kFirst));
    rig.restart.value = boot::RestartPending::Yes;
    rig.starter.tick(kSettled);

    EXPECT_EQ(rig.preference.writes, 0);
}

// uses-cert: stamp GOLD EA68-AB89-95A8-BF8D
TEST(ListenStarter, ACommandThatRanBeforeARestartStoresNothing)
{
    ListenRig rig;
    rig.restart.value = boot::RestartPending::Yes;
    rig.starter.listened(commands::Channel::Http);

    EXPECT_EQ(rig.preference.writes, 0);
}
