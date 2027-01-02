// uses-cert: stamp-file GOLD 4413-2015-D51D-913E
/// @file
/// Host tests of the window fed by the station and the session gate: only an
/// authenticated session keeps it open, and the window is published.

#include <cstddef>

#include <gtest/gtest.h>

#include "ble_maint/ble_constants.hpp"
#include "ble_maint/ble_window_constants.hpp"
#include "ble_maint/brute_force_guard.hpp"
#include "ble_maint/sampled_ble_window.hpp"
#include "ble_window_test_constants.hpp"
#include "fake_ble_transport.hpp"
#include "fake_password_store.hpp"
#include "../instant_at.hpp"

namespace {

using ble_maint::BleWindowReason;
using ble_maint::WindowState;
using ble_window_test::Delay;
using test_time::at;

/// A window over a fake station, a real gate and a cell.
// uses-cert: stamp GOLD 9E54-860C-5075-9B0F
class SampledWindowFixture : public ::testing::Test {
protected:
    ble_maint_test::FakeLink station_;
    ble_maint::BruteForceGuard guard_;
    ble_maint_test::FakeClock clock_;
    ble_maint::SessionGate gate_{guard_, clock_};
    ble_maint::BleWindowCell cell_;
    ble_maint::SampledBleWindow window_{
        ble_maint::BleWindowSources{station_, gate_, cell_}, at(Delay{0})};
};

}  // namespace

/// The window reads the station and publishes what it decides.
// uses-cert: stamp GOLD 539D-E23F-8694-06BC
TEST_F(SampledWindowFixture, ItFollowsTheStationAndPublishes)
{
    station_.bringUp();
    window_.sample(at(Delay{0}));
    EXPECT_EQ(window_.decision().state, WindowState::Open);
    EXPECT_EQ(cell_.shown().decision.why, BleWindowReason::AfterBoot);
    EXPECT_EQ(cell_.shown().cycles, 1U);

    window_.sample(at(ble_maint::kBleBootWindow));
    EXPECT_EQ(window_.decision().state, WindowState::Closed);
    EXPECT_EQ(cell_.shown().decision.state, WindowState::Closed);
}

/// An authenticated session read from the gate keeps the window open.
// uses-cert: stamp GOLD E051-662F-67E2-7774
TEST_F(SampledWindowFixture, AnAuthenticatedSessionKeepsItOpen)
{
    station_.bringUp();
    window_.sample(at(Delay{0}));
    gate_.succeeded();
    window_.sample(at(ble_window_test::kHalfHour));
    EXPECT_EQ(window_.decision().why, BleWindowReason::Session);
}

/// A connection that never proves the password, or one whose password was
/// wrong until the gate waits, does not keep the window open past its time.
// uses-cert: stamp GOLD 9CEF-ABD8-8148-DAE2
TEST_F(SampledWindowFixture, AnUnauthenticatedConnectionDoesNotKeepItOpen)
{
    station_.bringUp();
    window_.sample(at(Delay{0}));
    gate_.connectionChanged();
    window_.sample(at(ble_window_test::kSessionStart));
    for (std::size_t index = 0; index < ble_maint::kBleFailuresBeforeWait;
         ++index) {
        gate_.failed();
    }
    window_.sample(at(ble_maint::kBleBootWindow));
    EXPECT_EQ(window_.decision().state, WindowState::Closed);
    window_.sample(at(ble_window_test::kHalfHour));
    EXPECT_EQ(window_.decision().state, WindowState::Closed);
}

/// A session ended by the loss of its connection closes the window after
/// the grace.
// uses-cert: stamp GOLD 91FF-3FB4-ACCD-BAE0
TEST_F(SampledWindowFixture, ALostConnectionEndsTheSession)
{
    station_.bringUp();
    window_.sample(at(Delay{0}));
    gate_.succeeded();
    window_.sample(at(ble_window_test::kSessionStart));
    gate_.connectionChanged();
    const Delay end = ble_window_test::kHalfHour;
    window_.sample(at(end));
    window_.sample(at(end + ble_maint::kBleAfterSessionGrace));
    EXPECT_EQ(window_.decision().state, WindowState::Closed);
}

/// A station that loses its address opens the window after 15 s.
// uses-cert: stamp GOLD 413F-3F2D-3995-6369
TEST_F(SampledWindowFixture, ALostAddressOpensIt)
{
    station_.bringUp();
    window_.sample(at(Delay{0}));
    window_.sample(at(ble_maint::kBleBootWindow));
    station_.takeDown();
    window_.sample(at(ble_window_test::kLateFall));
    window_.sample(
        at(ble_window_test::kLateFall + ble_maint::kBleOpenAfterDown));
    EXPECT_EQ(window_.decision().state, WindowState::Open);
    EXPECT_EQ(cell_.shown().decision.why, BleWindowReason::NoAddress);
}
