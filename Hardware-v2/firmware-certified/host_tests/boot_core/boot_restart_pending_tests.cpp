// uses-cert: stamp-file GOLD 30D1-ED43-2741-B9C7
/// @file
/// Host tests of the pending restart read from the boot control.

#include <gtest/gtest.h>

#include "boot/boot_restart_pending.hpp"
#include "fakes.hpp"
#include "fakes_io.hpp"

namespace {

/// The answer of the adapter with the control in the given state.
// uses-cert: stamp GOLD 5F65-1432-42D5-8238
core::RestartPending pendingIn(boot::RestartState state)
{
    fakes::CallLog calls;
    fakes::FakeBootControl control{calls};
    control.setRestartState(state);
    const boot::BootRestartPending view{control};
    return view.pending();
}

}  // namespace

// uses-cert: stamp GOLD 2308-E61D-9BCB-3041
TEST(BootRestartPendingTest, IdleIsNotPending)
{
    EXPECT_EQ(pendingIn(boot::RestartState::Idle), core::RestartPending::No);
}

// uses-cert: stamp GOLD EE59-2004-E7E1-1D0E
TEST(BootRestartPendingTest, AScheduledRestartIsPending)
{
    EXPECT_EQ(pendingIn(boot::RestartState::Scheduled),
              core::RestartPending::Yes);
}

// uses-cert: stamp GOLD 0048-B046-AD4B-4F66
TEST(BootRestartPendingTest, AnImmediateRestartIsPending)
{
    EXPECT_EQ(pendingIn(boot::RestartState::Immediate),
              core::RestartPending::Yes);
}

/// The view is read at every call, not copied at construction.
// uses-cert: stamp GOLD 7000-6428-737D-264B
TEST(BootRestartPendingTest, ARestartAskedLaterIsSeen)
{
    fakes::CallLog calls;
    fakes::FakeBootControl control{calls};
    const boot::BootRestartPending view{control};
    control.restart();

    EXPECT_EQ(view.pending(), core::RestartPending::Yes);
}
