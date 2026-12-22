// uses-cert: stamp-file GOLD 91E4-B1C2-25B9-A4EE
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
// uses-cert: stamp GOLD 9A48-2998-1571-DC7D
class GateFixture : public ::testing::Test {
protected:
    /// Ends the tolerated number of sessions with a wrong password.
    // uses-cert: stamp GOLD 2FD3-9993-E32C-650D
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
// uses-cert: stamp GOLD 075A-1012-E3FB-105B
TEST_F(GateFixture, SessionsAreAdmittedWhileTheChannelIsFree)
{
    EXPECT_EQ(gate_.admit(), SessionVerdict::Admit);
}

/// After the tolerated failed sessions the next ones wait, until the wait
/// is over.
// uses-cert: stamp GOLD 27AA-A58A-568B-F51F
TEST_F(GateFixture, FailedSessionsMakeTheNextOnesWait)
{
    failTheTolerated();

    EXPECT_EQ(gate_.admit(), SessionVerdict::Wait);
    clock_.setUptime(ble_maint::kBleBaseWait);
    EXPECT_EQ(gate_.admit(), SessionVerdict::Admit);
}

/// A session that succeeds forgets the failures.
// uses-cert: stamp GOLD 56D5-5211-E5BC-7D21
TEST_F(GateFixture, ASuccessfulSessionClearsTheFailures)
{
    failTheTolerated();
    gate_.succeeded();

    EXPECT_EQ(gate_.admit(), SessionVerdict::Admit);
}
