// uses-cert: stamp-file GOLD 6F23-0916-AB2F-689D
/// @file
/// Host tests of the physical presence: someone has just plugged the board
/// in, which is the only way to recover a corrupt password record.

#include <array>

#include <gtest/gtest.h>

#include "ble_maint/ble_constants.hpp"
#include "ble_maint/physical_presence.hpp"
#include "fake_password_store.hpp"

namespace {

using ble_maint_test::FakeResets;

/// Every reset kind but the power-on.
constexpr std::array kOtherResets = {
    boot::ResetKind::Software, boot::ResetKind::External,
    boot::ResetKind::DeepSleep, boot::ResetKind::Panic,
    boot::ResetKind::Watchdog, boot::ResetKind::Brownout,
    boot::ResetKind::Other};

}  // namespace

/// Right after a power-on the presence is accepted.
// uses-cert: stamp GOLD 91CE-B256-2D9B-4436
TEST(PhysicalPresence, AcceptedRightAfterPowerOn)
{
    const FakeResets resets;
    const ble_maint::PhysicalPresence presence(resets);

    EXPECT_TRUE(presence.isPresent(0));
}

/// The window closes at its limit: the last millisecond is in, the next out.
// uses-cert: stamp GOLD 65CA-4F45-A05C-C8DA
TEST(PhysicalPresence, TheWindowEnds)
{
    const FakeResets resets;
    const ble_maint::PhysicalPresence presence(resets);

    EXPECT_TRUE(presence.isPresent(ble_maint::kRecoveryWindowMs - 1));
    EXPECT_FALSE(presence.isPresent(ble_maint::kRecoveryWindowMs));
}

/// No other reset counts: a software restart, the button, a panic, a
/// brown-out can all be caused from the network or by a fault.
// uses-cert: stamp GOLD 3F52-D167-86B9-37C5
TEST(PhysicalPresence, OtherResetsAreNeverAccepted)
{
    for (const boot::ResetKind kind : kOtherResets) {
        FakeResets resets;
        resets.setKind(kind);
        const ble_maint::PhysicalPresence presence(resets);

        EXPECT_FALSE(presence.isPresent(0));
    }
}
