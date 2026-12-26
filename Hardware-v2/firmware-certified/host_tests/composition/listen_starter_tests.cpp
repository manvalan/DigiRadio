// uses-cert: stamp-file GOLD 72E8-DD85-50A5-0B48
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
// uses-cert: stamp GOLD F625-6E8B-ED6A-B431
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
// uses-cert: stamp GOLD 4365-8F9F-6E34-1BF4
void expectRefusedForRestart(ListenRig& rig, core::Instant<core::ms> now)
{
    ASSERT_TRUE(rig.memory.last.remember(kFirst));
    rig.restart.value = core::RestartPending::Yes;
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
// uses-cert: stamp GOLD 57C3-547D-E6DF-786A
class QuietRadioPower final : public power::IRadioPower {
public:
    /// Succeeds.
    // uses-cert: stamp GOLD 6E1A-AFA4-A1A0-E1C4
    [[nodiscard]] platform::PlatformStatus setReducedTx() override
    {
        return {};
    }

    /// Succeeds.
    // uses-cert: stamp GOLD A9CF-7430-85F0-57BE
    [[nodiscard]] platform::PlatformStatus setNormalTx() override
    {
        return {};
    }
};

}  // namespace

// uses-cert: stamp GOLD 415B-8585-03A2-A325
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

// uses-cert: stamp GOLD 0626-4AFB-A4C1-ABC0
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

// uses-cert: stamp GOLD 3337-EE29-2171-B59B
TEST(ListenStarter, AnOtaRefusalRecordsNothing)
{
    ListenRig rig;
    rig.domain.power.gate.lockForOta();

    expectRefused(rig, PlatformError::OtaInProgress);
}

// uses-cert: stamp GOLD D0ED-DE46-7295-976E
TEST(ListenStarter, ACriticalBatteryRefusalRecordsNothing)
{
    ListenRig rig;
    rig.domain.battery.note(power::BatteryState::Critical);

    expectRefused(rig, PlatformError::BatteryCritical);
}

/// A cut that failed leaves the domain on: a play must not lift the holds
/// of the sound nor answer AlreadyOn.
// uses-cert: stamp GOLD 9415-6AD6-5200-491C
TEST(ListenStarter, RefusesAPlayOnACriticalBatteryWithTheDomainOn)
{
    ListenRig rig;
    ASSERT_TRUE(rig.play(kFirst));
    rig.asleep.hold();
    rig.domain.battery.note(power::BatteryState::Critical);
    const auto answer =
        rig.starter.start(kSecond, commands::Channel::Http, kSettled);

    ASSERT_FALSE(answer.has_value());
    EXPECT_EQ(answer.error(), PlatformError::BatteryCritical);
    EXPECT_TRUE(rig.asleep.held);
    EXPECT_EQ(rig.memory.station(), kFirst);
}

// uses-cert: stamp GOLD 672B-7363-C56A-3D13
TEST(ListenStarter, AnUnsafeChargeRefusalRecordsNothing)
{
    ListenRig rig{power::ChargeSafety::fromBoot(
        std::unexpected(PlatformError::Nack))};

    expectRefused(rig, PlatformError::NotPowered);
}

// uses-cert: stamp GOLD 05EC-A8B4-3369-3EF9
TEST(ListenStarter, AcceptedKeepsTheStationButNotYetThePreference)
{
    ListenRig rig;

    EXPECT_EQ(rig.play(kFirst), api::ListenStart::Starting);
    EXPECT_EQ(rig.memory.station(), kFirst);
    rig.starter.tick(kAsked);
    EXPECT_EQ(rig.preference.writes, 0);
}

// uses-cert: stamp GOLD FA11-A454-8E26-DDE8
TEST(ListenStarter, NoTargetKeepsTheLastStation)
{
    ListenRig rig;
    ASSERT_TRUE(rig.memory.last.remember(kFirst));
    const auto answer = rig.starter.start(std::nullopt,
                                          commands::Channel::Http, kAsked);

    EXPECT_EQ(answer, api::ListenStart::Starting);
    EXPECT_EQ(rig.memory.station(), kFirst);
}

// uses-cert: stamp GOLD BE47-8E24-21E8-82A5
TEST(ListenStarter, ASecondPlayWhileStartingOnlyMovesTheStation)
{
    ListenRig rig;
    ASSERT_TRUE(rig.play(kFirst));

    EXPECT_EQ(rig.play(kSecond), api::ListenStart::Starting);
    EXPECT_EQ(rig.control.ons, 1);
    EXPECT_EQ(rig.memory.station(), kSecond);
}

// uses-cert: stamp GOLD 1015-4394-5FEF-D74D
TEST(ListenStarter, TheDomainComingUpStoresThePreferenceOnce)
{
    ListenRig rig;
    ASSERT_TRUE(rig.play(kFirst));
    rig.starter.tick(kSettled);
    rig.starter.tick(kSettled);

    EXPECT_TRUE(rig.listening());
    EXPECT_EQ(rig.preference.writes, 1);
}

// uses-cert: stamp GOLD 28FC-2308-D370-AAD3
TEST(ListenStarter, APreferenceAlreadyOnIsNotWritten)
{
    ListenRig rig;
    rig.preference.value = power::AutoPreference::On;
    ASSERT_TRUE(rig.play(kFirst));
    rig.starter.tick(kSettled);

    EXPECT_EQ(rig.preference.writes, 0);
}

// uses-cert: stamp GOLD 3758-BF3D-9425-320E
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

// uses-cert: stamp GOLD F4E0-7E0E-E2BF-C710
TEST(ListenStarter, ListenedOverHttpStoresOnOnce)
{
    ListenRig rig;
    rig.starter.listened(commands::Channel::Http);
    rig.starter.listened(commands::Channel::Http);

    EXPECT_TRUE(rig.listening());
    EXPECT_EQ(rig.preference.writes, 1);
}

// uses-cert: stamp GOLD 0662-38D6-5ABF-3353
TEST(ListenStarter, ListenedOverBleStoresNothing)
{
    ListenRig rig;
    rig.starter.listened(commands::Channel::Ble);

    EXPECT_EQ(rig.preference.writes, 0);
}

// uses-cert: stamp GOLD BDC0-2F03-3B0D-1762
TEST(ListenStarter, ABatteryCutLeavesThePreference)
{
    ListenRig rig;
    rig.preference.value = power::AutoPreference::On;
    ASSERT_TRUE(rig.play(kFirst));
    ASSERT_TRUE(rig.dispatcher.cutAnalogForBattery(rig.control));

    EXPECT_TRUE(rig.listening());
    EXPECT_EQ(rig.preference.writes, 0);
}

// uses-cert: stamp GOLD 1693-7910-F0FD-6D00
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

// uses-cert: stamp GOLD C7B9-DAAE-48C8-232C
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

// uses-cert: stamp GOLD 0EBD-1995-F5FF-12DB
TEST(ListenStarter, APendingRestartRefusesWithTheDomainOff)
{
    ListenRig rig;

    expectRefusedForRestart(rig, kAsked);
}

// uses-cert: stamp GOLD 641E-3F33-B951-26A4
TEST(ListenStarter, APendingRestartRefusesWhileTheDomainSettles)
{
    ListenRig rig;
    ASSERT_TRUE(rig.play(kFirst));

    expectRefusedForRestart(rig, kAsked);
}

// uses-cert: stamp GOLD 40B9-9D91-E613-1EF7
TEST(ListenStarter, APendingRestartRefusesWithTheDomainOn)
{
    ListenRig rig;
    ASSERT_TRUE(rig.play(kFirst));

    expectRefusedForRestart(rig, kSettled);
}

// uses-cert: stamp GOLD 862D-8527-E7B9-4263
TEST(ListenStarter, ADomainComingUpBeforeARestartStoresNothing)
{
    ListenRig rig;
    ASSERT_TRUE(rig.play(kFirst));
    rig.restart.value = core::RestartPending::Yes;
    rig.starter.tick(kSettled);

    EXPECT_EQ(rig.preference.writes, 0);
}

// uses-cert: stamp GOLD 904B-D251-0587-3D53
TEST(ListenStarter, ACommandThatRanBeforeARestartStoresNothing)
{
    ListenRig rig;
    rig.restart.value = core::RestartPending::Yes;
    rig.starter.listened(commands::Channel::Http);

    EXPECT_EQ(rig.preference.writes, 0);
}

// uses-cert: stamp GOLD 3811-B111-349D-A198
TEST(ListenStarter, TheButtonSwitchesOnAndItsPreferenceIsKept)
{
    ListenRig rig;

    const auto answer = rig.starter.start(std::nullopt,
                                          commands::Channel::Button, kAsked);
    rig.starter.tick(kSettled);

    EXPECT_EQ(answer, api::ListenStart::Starting);
    EXPECT_EQ(rig.control.ons, 1);
    EXPECT_TRUE(rig.listening());
    EXPECT_EQ(rig.preference.source, platform::CommandSource::Button);
}

// uses-cert: stamp GOLD 64E1-686C-3782-A451
TEST(ListenStarter, ACommandListenedFromTheButtonIsKept)
{
    ListenRig rig;

    rig.starter.listened(commands::Channel::Button);

    EXPECT_TRUE(rig.listening());
    EXPECT_EQ(rig.preference.source, platform::CommandSource::Button);
}

// uses-cert: stamp GOLD 627F-338B-445C-990A
TEST(ListenStarter, TheButtonStopsAsAPerson)
{
    ListenRig rig;
    ASSERT_TRUE(rig.play(kFirst));

    const auto stopped =
        rig.stopper.stop(commands::Channel::Button, kSettled);

    EXPECT_EQ(stopped, api::ListenStopped::Stopping);
}
