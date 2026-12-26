// uses-cert: stamp-file GOLD B73D-FEB1-BA5B-8C68
/// @file
/// Fakes of one whole board and the fixture that wires the application over
/// them, shared by the host tests of the start order.
#pragma once

#include <cstddef>
#include <cstdint>

#include <gtest/gtest.h>

#include "boot/application.hpp"
#include "boot/boot_constants.hpp"
#include "boot/boot_loop_guard.hpp"
#include "boot/button.hpp"
#include "boot/health_report.hpp"
#include "../instant_at.hpp"
#include "brownout_fakes.hpp"
#include "fake_safe_switch_note.hpp"
#include "fakes.hpp"
#include "fakes_io.hpp"
#include "self_test_fixtures.hpp"
#include "test_constants.hpp"

/// Index of the first OTA slot.
inline constexpr std::uint8_t kFirstSlot = 0;

/// Index of the second OTA slot, where the safe image lives.
inline constexpr std::uint8_t kSecondSlot = 1;

/// Samples taken with no press: the window, and the one that closes it.
inline constexpr std::size_t kWindowSamples =
    boot::kRecoveryWindow.value() / boot::kButtonPoll.value() + 1;

/// Health of a board that is working, with the given uptime.
// uses-cert: stamp GOLD 4447-1FEB-0119-9D34
inline boot::HealthReport healthAt(core::Delay<core::ms> uptime)
{
    boot::HealthReport report{};
    report.snapshot = boot::HealthSnapshot{test_time::at(uptime), true, true,
                                           false,
                                           boot::HistoryHealth::Ok};
    report.reset = boot::ResetKind::PowerOn;
    return report;
}

/// Fakes of the brownout count, on a call log of their own so that they do
/// not enter the order the start tests read.
// uses-cert: stamp GOLD 85AD-F0C2-A954-0109
class BrownoutFakes {
public:
    /// What the start counts a brownout with.
    // uses-cert: stamp GOLD 47BA-2F99-5FFA-29B4
    [[nodiscard]] boot::BrownoutSources sources()
    {
        return boot::BrownoutSources{resets, log, tally};
    }

    /// Calls made to the reset history below.
    fakes::CallLog calls;
    /// Reset cause the count reads.
    fakes::FakeResetHistory resets{calls};
    /// Persistent counter.
    fakes::FakeBrownoutLog log;
    /// Count of this boot.
    boot::BrownoutTally tally;
};

/// What the ways into the safe slot share: the arbiter and the note.
// uses-cert: stamp GOLD 061F-69CB-5958-C10F
struct SafeWayFakes {
    /// The note logs its writes on the shared log.
    // uses-cert: stamp GOLD 0295-AC44-7F64-46F8
    explicit SafeWayFakes(fakes::CallLog& log) noexcept : note(log) {}

    /// Both, as the application and the route take them.
    // uses-cert: stamp GOLD BD34-C2FB-3EB3-0A9C
    [[nodiscard]] boot::SafeSlotWay way() { return {arbiter, note}; }

    /// Who has the safe slot.
    boot::SafeSlotArbiter arbiter;
    /// Note of the last switch to the safe image.
    fakes::FakeSafeSwitchNote note;
};

/// Fakes of the recovery window: the button, the wait, the slots and the
/// boot control.
// uses-cert: stamp GOLD 2B85-815F-435F-55E0
class RecoveryFakes {
public:
    /// Binds the fakes to the log, with a button that reads the given level.
    // uses-cert: stamp GOLD 56D9-6B9C-C61A-4B62
    RecoveryFakes(fakes::CallLog& log, boot::ButtonLevel level)
        : button(log, level),
          delay(log),
          slots(log),
          control(log),
          safeWay(log)
    {
    }

    /// Collaborators of the recovery window, as the application takes them.
    // uses-cert: stamp GOLD 34D3-C61A-E865-F611
    [[nodiscard]] boot::RecoveryServices services()
    {
        return boot::RecoveryServices{button, delay, slots, control,
                                      safeReturn, brownouts.sources(),
                                      safeWay.way()};
    }

    fakes::FakeButton button;
    fakes::FakeDelay delay;
    fakes::FakeSlotTable slots;
    fakes::FakeBootControl control;
    boot::SafeReturnStatusCell safeReturn;
    /// Brownout count of the board.
    BrownoutFakes brownouts;
    /// The arbiter and the note of the ways into the safe slot.
    SafeWayFakes safeWay;
};

/// Where the start publishes, as the health card reads it.
// uses-cert: stamp GOLD 4522-4782-669A-49CB
struct StartCells {
    boot::CredentialPresenceCell presence;
    boot::NetworkStackStatusCell stackStatus;
};

/// Fakes of the network start: the credentials, the station and the server.
// uses-cert: stamp GOLD F986-415B-5511-92A5
class NetworkFakes : public StartCells {
public:
    /// Binds the fakes to the shared log.
    // uses-cert: stamp GOLD 49DF-DA22-73DC-5F71
    explicit NetworkFakes(fakes::CallLog& log)
        : stack(log),
          credentials(log),
          wifi(log),
          http(log),
          wifiTask(log),
          waysIn(log)
    {
    }

    /// Collaborators of the network start, as the application takes them.
    // uses-cert: stamp GOLD A6B7-55C7-7B69-525D
    [[nodiscard]] boot::NetworkServices services()
    {
        return boot::NetworkServices{stack,    credentials, wifi,    http,
                                     presence, stackStatus, wifiTask};
    }

    fakes::FakeNetworkStack stack;
    fakes::FakeCredentialSource credentials;
    fakes::FakeWifi wifi;
    fakes::FakeHttpListener http;
    fakes::FakeNetworkUpStart wifiTask;
    fakes::FakeWaysIn waysIn;
};

/// Every fake of one board, with the application built over them.
// uses-cert: stamp GOLD C62B-179F-348D-A426
class ApplicationTest : public ::testing::Test {
protected:
    /// Board whose recovery button reads the given level.
    // uses-cert: stamp GOLD 4FB7-A0A7-9D2B-27D1
    explicit ApplicationTest(
        boot::ButtonLevel level = boot::ButtonLevel::Released)
        : recovery_(log_, level)
    {
        fakes::arrangeProductionRunningBesideSafe(recovery_.slots);
        health_.setReport(healthAt(boot_test::kOneHourMs));
        selfTest_.setReport(fixtures::passedReport());
        conditions_.arrange(test_time::at(core::Delay<core::ms>{0}));
    }

    /// Application over the board's fakes.
    // uses-cert: stamp GOLD D620-1AC6-B761-BACE
    boot::Application application()
    {
        return boot::Application(services());
    }

    /// Services that wire the fakes of this board.
    // uses-cert: stamp GOLD 9CFD-A9EB-7D1A-AFFE
    boot::Services services()
    {
        return boot::Services{guarding_.guard, recovery_.services(),
                              network_.services(), health_, selfTest_,
                              conditions_.conditions(), network_.waysIn};
    }

    fakes::CallLog log_;
    fakes::FakeGuarding guarding_{log_};
    RecoveryFakes recovery_;
    NetworkFakes network_{log_};
    fakes::FakeHealthSource health_;
    fakes::FakeSelfTestSource selfTest_;
    fakes::FakeConfirmation conditions_;
};
