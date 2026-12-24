// uses-cert: stamp-file GOLD 3315-462E-7A85-B1B0
/// @file
/// Host tests of the session gate: failed sessions make the next ones wait.

#include <cstddef>

#include <gtest/gtest.h>

#include "ble_maint/ble_constants.hpp"
#include "ble_maint/brute_force_guard.hpp"
#include "ble_maint/session_gate.hpp"
#include "fake_password_store.hpp"

namespace {

using ble_maint::SessionVerdict;

/// Fixture: a gate over a guard and a clock the test sets.
// uses-cert: stamp GOLD 8B68-1868-3BC2-4FE0
class GateFixture : public ::testing::Test {
protected:
    /// Ends the tolerated number of sessions with a wrong password.
    // uses-cert: stamp GOLD 7907-DF36-5FF8-37A3
    void failTheTolerated()
    {
        for (std::size_t index = 0; index < ble_maint::kBleFailuresBeforeWait;
             ++index) {
            gate_.failed();
        }
    }

    ble_maint::BruteForceGuard guard_;
    ble_maint_test::FakeClock clock_;
    ble_maint::SessionGate gate_{guard_, clock_};
};

}  // namespace

/// Sessions are admitted while the channel is free.
// uses-cert: stamp GOLD 1F91-D7B7-900C-1F31
TEST_F(GateFixture, SessionsAreAdmittedWhileTheChannelIsFree)
{
    EXPECT_EQ(gate_.admit(), SessionVerdict::Admit);
}

/// After the tolerated failed sessions the next ones wait, until the wait
/// is over.
// uses-cert: stamp GOLD 702D-51D9-59F3-3D09
TEST_F(GateFixture, FailedSessionsMakeTheNextOnesWait)
{
    failTheTolerated();

    EXPECT_EQ(gate_.admit(), SessionVerdict::Wait);
    clock_.setUptime(ble_maint::kBleBaseWait);
    EXPECT_EQ(gate_.admit(), SessionVerdict::Admit);
}

/// A session that succeeds forgets the failures.
// uses-cert: stamp GOLD AD6E-0752-E21C-DD77
TEST_F(GateFixture, ASuccessfulSessionClearsTheFailures)
{
    failTheTolerated();
    gate_.succeeded();

    EXPECT_EQ(gate_.admit(), SessionVerdict::Admit);
}
