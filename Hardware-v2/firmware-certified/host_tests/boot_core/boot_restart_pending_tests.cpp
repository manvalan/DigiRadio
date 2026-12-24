// uses-cert: stamp-file GOLD 82DF-533D-DADE-2CAA
/// @file
/// Host tests of the pending restart read from the boot control.

#include <gtest/gtest.h>

#include "boot/boot_restart_pending.hpp"
#include "fakes.hpp"
#include "fakes_io.hpp"

namespace {

/// The answer of the adapter with the control in the given state.
// uses-cert: stamp GOLD C816-EBC0-3BFA-C339
boot::RestartPending pendingIn(boot::RestartState state)
{
    fakes::CallLog calls;
    fakes::FakeBootControl control{calls};
    control.setRestartState(state);
    const boot::BootRestartPending view{control};
    return view.pending();
}

}  // namespace

// uses-cert: stamp GOLD C5D1-E670-3E42-31A5
TEST(BootRestartPendingTest, IdleIsNotPending)
{
    EXPECT_EQ(pendingIn(boot::RestartState::Idle), boot::RestartPending::No);
}

// uses-cert: stamp GOLD 263D-85E7-A6E8-4D5F
TEST(BootRestartPendingTest, AScheduledRestartIsPending)
{
    EXPECT_EQ(pendingIn(boot::RestartState::Scheduled),
              boot::RestartPending::Yes);
}

// uses-cert: stamp GOLD 890A-CA6C-0A19-E03A
TEST(BootRestartPendingTest, AnImmediateRestartIsPending)
{
    EXPECT_EQ(pendingIn(boot::RestartState::Immediate),
              boot::RestartPending::Yes);
}

/// The view is read at every call, not copied at construction.
// uses-cert: stamp GOLD 9EE0-1B92-EA8A-BC89
TEST(BootRestartPendingTest, ARestartAskedLaterIsSeen)
{
    fakes::CallLog calls;
    fakes::FakeBootControl control{calls};
    const boot::BootRestartPending view{control};
    control.restart();

    EXPECT_EQ(view.pending(), boot::RestartPending::Yes);
}
