// uses-cert: stamp-file GOLD 81D9-9784-9DA4-F1A8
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
// uses-cert: stamp GOLD BD72-6C55-472F-2E5D
TEST(PhysicalPresence, AcceptedRightAfterPowerOn)
{
    const FakeResets resets;
    const ble_maint::PhysicalPresence presence(resets);

    EXPECT_TRUE(presence.isPresent(at(core::Delay<core::ms>{0})));
}

/// The window closes at its limit: the last millisecond is in, the next out.
// uses-cert: stamp GOLD 7ED3-464F-3BCF-F46D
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
// uses-cert: stamp GOLD D64E-77C3-93DD-DBB8
TEST(PhysicalPresence, OtherResetsAreNeverAccepted)
{
    for (const boot::ResetKind kind : kOtherResets) {
        FakeResets resets;
        resets.setKind(kind);
        const ble_maint::PhysicalPresence presence(resets);

        EXPECT_FALSE(presence.isPresent(at(core::Delay<core::ms>{0})));
    }
}
