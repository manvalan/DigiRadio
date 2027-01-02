// uses-cert: stamp-file GOLD 5A09-2B39-D341-B35E
/// @file
/// Host tests of the confirmation with the maintenance BLE closed: no check
/// of the confirmation, nor the health it reads, depends on the BLE running.

#include <array>
#include <cstddef>

#include <gtest/gtest.h>

#include "boot/ble_status.hpp"
#include "boot/boot_constants.hpp"
#include "boot/confirm_cycle.hpp"
#include "boot/health_report.hpp"
#include "fake_confirmation.hpp"
#include "fakes.hpp"
#include "fakes_io.hpp"
#include "self_test_fixtures.hpp"
#include "test_constants.hpp"
#include "../instant_at.hpp"

namespace {

using test_time::at;

/// Health of a working board after an hour, with the BLE in `ble`.
// uses-cert: stamp GOLD 0105-9682-CA4B-6EA0
boot::HealthReport healthWithBle(boot::BleStatus ble)
{
    boot::HealthReport report{};
    report.snapshot = boot::HealthSnapshot{at(boot_test::kOneHourMs), true,
                                           true, false,
                                           boot::HistoryHealth::Ok};
    report.reset = boot::ResetKind::PowerOn;
    report.slot.index = boot::SlotNumber{0};
    report.slot.content = boot::SlotContent::Production;
    report.radio.ble = ble;
    return report;
}

/// Every state of a BLE that does not run.
constexpr auto kClosedBle = std::to_array<boot::BleStatus>(
    {boot::BleStatus::Locked, boot::BleStatus::NoPassword,
     boot::BleStatus::NotStarted, boot::BleStatus::Stopped,
     boot::BleStatus::TransportFailed, boot::BleStatus::NoEventLoop});

}  // namespace

/// At the window, with every check passed, the image is confirmed whatever
/// state the closed BLE is in.
// uses-cert: stamp GOLD 93D1-19CE-E289-5D5E
TEST(ConfirmWithBleClosed, TheImageIsConfirmed)
{
    for (const boot::BleStatus ble : kClosedBle) {
        fakes::CallLog log;
        fakes::FakeHealthSource health;
        fakes::FakeSelfTestSource selfTest;
        fakes::FakeBootControl control{log};
        fakes::FakeConfirmation conditions;
        conditions.stability.record(boot::StableWrite::Recorded);
        conditions.arrange(at(core::Delay<core::ms>{0}));
        health.setReport(healthWithBle(ble));
        selfTest.setReport(fixtures::passedReport());
        boot::ConfirmCycle cycle{
            boot::ConfirmSources{health, selfTest, control,
                                 conditions.conditions(),
                                 conditions.switchNote},
            boot::kConfirmAnalogWindow};
        static_cast<void>(cycle.step(at(boot_test::kOneHourMs)));
        EXPECT_EQ(log.countOf("control.confirm"), 1U)
            << static_cast<int>(ble);
    }
}
