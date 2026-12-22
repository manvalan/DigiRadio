// uses-cert: stamp-file GOLD A70E-8A95-37C7-3005
/// @file
/// Host tests of the clock and periodic ports, through minimal doubles.

#include <gtest/gtest.h>

#include "core/monotonic_clock.hpp"
#include "core/periodic.hpp"
#include "point_test_constants.hpp"

namespace {

using namespace core;
using namespace core_test;

/// Clock set by hand.
// uses-cert: stamp GOLD E0FF-7050-659F-3386
class FakeClock final : public IMonotonicClock {
public:
    /// Makes the clock read the given instant.
    // uses-cert: stamp GOLD F841-3599-27ED-0895
    void set(Instant<ms> instant) noexcept { now_ = instant; }

    // uses-cert: stamp GOLD 035B-71C0-5E14-D5D7
    [[nodiscard]] Instant<ms> now() const override { return now_; }

private:
    Instant<ms> now_{Delay<ms>{0}};
};

/// Work that keeps the last instant it was given.
// uses-cert: stamp GOLD EB8F-546E-88B8-CE60
class LastTick final : public IPeriodic {
public:
    // uses-cert: stamp GOLD 719C-9FC2-41CF-F60D
    void tick(Instant<ms> now) override { last_ = now; }

    /// Instant of the last tick.
    // uses-cert: stamp GOLD FA3C-7B85-E31D-8EF8
    [[nodiscard]] Instant<ms> last() const noexcept { return last_; }

private:
    Instant<ms> last_{Delay<ms>{0}};
};

// uses-cert: stamp GOLD D6D5-5052-8827-33AB
TEST(ClockPorts, APeriodicWorkGetsTheInstantOfTheClock)
{
    FakeClock clock;
    LastTick work;
    clock.set(Instant<ms>{Delay<ms>{kPastWrapMs}});
    work.tick(clock.now());
    EXPECT_EQ(work.last().fromOrigin().value(), kPastWrapMs);
}

}  // namespace
