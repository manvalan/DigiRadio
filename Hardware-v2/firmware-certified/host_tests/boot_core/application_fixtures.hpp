// uses-cert: stamp-file GOLD DD30-C75A-04F2-8738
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
// uses-cert: stamp GOLD 2365-B3CA-CE95-B28F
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
// uses-cert: stamp GOLD BD1F-6341-AF19-F7E6
class BrownoutFakes {
public:
    /// What the start counts a brownout with.
    // uses-cert: stamp GOLD 2097-1F51-2E7B-E2F5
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

/// Fakes of the recovery window: the button, the wait, the slots and the
/// boot control.
// uses-cert: stamp GOLD BEBA-1783-FB55-8B1A
class RecoveryFakes {
public:
    /// Binds the fakes to the log, with a button that reads the given level.
    // uses-cert: stamp GOLD 0C9C-81EE-FD98-5A97
    RecoveryFakes(fakes::CallLog& log, boot::ButtonLevel level)
        : button(log, level), delay(log), slots(log), control(log)
    {
    }

    /// Collaborators of the recovery window, as the application takes them.
    // uses-cert: stamp GOLD 8C42-3E33-7C61-9364
    [[nodiscard]] boot::RecoveryServices services()
    {
        return boot::RecoveryServices{button, delay, slots, control,
                                      safeReturn, brownouts.sources()};
    }

    fakes::FakeButton button;
    fakes::FakeDelay delay;
    fakes::FakeSlotTable slots;
    fakes::FakeBootControl control;
    boot::SafeReturnStatusCell safeReturn;
    /// Brownout count of the board.
    BrownoutFakes brownouts;
};

/// Fakes of the network start: the credentials, the station and the server.
// uses-cert: stamp GOLD 54C7-ECF3-5E71-4450
class NetworkFakes {
public:
    /// Binds the fakes to the shared log.
    // uses-cert: stamp GOLD ACBF-935A-0A5B-D03A
    explicit NetworkFakes(fakes::CallLog& log)
        : stack(log), credentials(log), wifi(log), http(log), waysIn(log)
    {
    }

    /// Collaborators of the network start, as the application takes them.
    // uses-cert: stamp GOLD B174-343C-FBE9-458A
    [[nodiscard]] boot::NetworkServices services()
    {
        return boot::NetworkServices{stack, credentials, wifi, http, presence,
                                     stackStatus};
    }

    fakes::FakeNetworkStack stack;
    fakes::FakeCredentialSource credentials;
    fakes::FakeWifi wifi;
    fakes::FakeHttpListener http;
    boot::CredentialPresenceCell presence;
    boot::NetworkStackStatusCell stackStatus;
    fakes::FakeWaysIn waysIn;
};

/// Every fake of one board, with the application built over them.
// uses-cert: stamp GOLD C4CD-6A6D-EC34-19A0
class ApplicationTest : public ::testing::Test {
protected:
    /// Board whose recovery button reads the given level.
    // uses-cert: stamp GOLD 0BFD-2420-EBE0-7DB4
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
    // uses-cert: stamp GOLD 8400-7766-168A-CEFF
    boot::Application application()
    {
        return boot::Application(services());
    }

    /// Services that wire the fakes of this board.
    // uses-cert: stamp GOLD 5308-52FF-E420-3023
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
