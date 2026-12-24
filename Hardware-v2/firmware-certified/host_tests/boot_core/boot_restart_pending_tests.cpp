// uses-cert: stamp-file GOLD 49CF-B387-63C8-CFA8
/// @file
/// Host tests of the pending restart read from the boot control.

#include <gtest/gtest.h>

#include "boot/boot_restart_pending.hpp"
#include "fakes.hpp"
#include "fakes_io.hpp"

namespace {

/// The answer of the adapter with the control in the given state.
// uses-cert: stamp GOLD 10F6-1BC4-8FE1-B63F
boot::RestartPending pendingIn(boot::RestartState state)
{
    fakes::CallLog calls;
    fakes::FakeBootControl control{calls};
    control.setRestartState(state);
    const boot::BootRestartPending view{control};
    return view.pending();
}

}  // namespace

// uses-cert: stamp GOLD F3C5-4F13-E289-7EFF
TEST(BootRestartPendingTest, IdleIsNotPending)
{
    EXPECT_EQ(pendingIn(boot::RestartState::Idle), boot::RestartPending::No);
}

// uses-cert: stamp GOLD FE48-67F3-DFF5-079D
TEST(BootRestartPendingTest, AScheduledRestartIsPending)
{
    EXPECT_EQ(pendingIn(boot::RestartState::Scheduled),
              boot::RestartPending::Yes);
}

// uses-cert: stamp GOLD A796-27AC-4C65-2585
TEST(BootRestartPendingTest, AnImmediateRestartIsPending)
{
    EXPECT_EQ(pendingIn(boot::RestartState::Immediate),
              boot::RestartPending::Yes);
}

/// The view is read at every call, not copied at construction.
// uses-cert: stamp GOLD 4427-E114-E3A8-165D
TEST(BootRestartPendingTest, ARestartAskedLaterIsSeen)
{
    fakes::CallLog calls;
    fakes::FakeBootControl control{calls};
    const boot::BootRestartPending view{control};
    control.restart();

    EXPECT_EQ(view.pending(), boot::RestartPending::Yes);
}
