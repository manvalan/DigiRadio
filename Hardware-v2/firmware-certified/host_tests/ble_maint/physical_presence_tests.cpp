// uses-cert: stamp-file GOLD 0412-2D8C-6DBD-8427
/// @file
/// Host tests of the physical presence: someone has just plugged the board
/// in, which is the only way to recover a corrupt password record.

#include <array>

#include <gtest/gtest.h>

#include "ble_maint/ble_constants.hpp"
#include "ble_maint/physical_presence.hpp"
#include "fake_password_store.hpp"
#include "../instant_at.hpp"

namespace {

using test_time::at;

using ble_maint_test::FakeResets;

/// Every reset kind but the power-on.
constexpr std::array kOtherResets = {
    boot::ResetKind::Software, boot::ResetKind::External,
    boot::ResetKind::DeepSleep, boot::ResetKind::Panic,
    boot::ResetKind::Watchdog, boot::ResetKind::Brownout,
    boot::ResetKind::Other};

}  // namespace

/// Right after a power-on the presence is accepted.
// uses-cert: stamp GOLD 3E51-03C0-2714-F654
TEST(PhysicalPresence, AcceptedRightAfterPowerOn)
{
    const FakeResets resets;
    const ble_maint::PhysicalPresence presence(resets);

    EXPECT_TRUE(presence.isPresent(at(core::Delay<core::ms>{0})));
}

/// The window closes at its limit: the last millisecond is in, the next out.
// uses-cert: stamp GOLD BC89-72AA-A7F0-A53A
TEST(PhysicalPresence, TheWindowEnds)
{
    const FakeResets resets;
    const ble_maint::PhysicalPresence presence(resets);

    EXPECT_TRUE(presence.isPresent(
        at(ble_maint::kRecoveryWindow - core::Delay<core::ms>{1})));
    EXPECT_FALSE(presence.isPresent(at(ble_maint::kRecoveryWindow)));
}

/// No other reset counts: a software restart, the button, a panic, a
/// brown-out can all be caused from the network or by a fault.
// uses-cert: stamp GOLD 1B5C-6F81-D6F5-25EF
TEST(PhysicalPresence, OtherResetsAreNeverAccepted)
{
    for (const boot::ResetKind kind : kOtherResets) {
        FakeResets resets;
        resets.setKind(kind);
        const ble_maint::PhysicalPresence presence(resets);

        EXPECT_FALSE(presence.isPresent(at(core::Delay<core::ms>{0})));
    }
}
