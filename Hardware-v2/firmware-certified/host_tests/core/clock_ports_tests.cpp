// uses-cert: stamp-file GOLD 20A5-27CA-596B-6A91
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
// uses-cert: stamp GOLD 0390-C08E-5D02-7535
class FakeClock final : public IMonotonicClock {
public:
    /// Makes the clock read the given instant.
    // uses-cert: stamp GOLD EF20-29C4-219A-752E
    void set(Instant<ms> instant) noexcept { now_ = instant; }

    // uses-cert: stamp GOLD 5CA4-D024-636D-15B6
    [[nodiscard]] Instant<ms> now() const override { return now_; }

private:
    Instant<ms> now_{Delay<ms>{0}};
};

/// Work that keeps the last instant it was given.
// uses-cert: stamp GOLD 7173-BFCD-C53D-3DFC
class LastTick final : public IPeriodic {
public:
    // uses-cert: stamp GOLD B8DA-8B78-CC8E-4E25
    void tick(Instant<ms> now) override { last_ = now; }

    /// Instant of the last tick.
    // uses-cert: stamp GOLD B494-8152-E4A3-F5A8
    [[nodiscard]] Instant<ms> last() const noexcept { return last_; }

private:
    Instant<ms> last_{Delay<ms>{0}};
};

// uses-cert: stamp GOLD 2435-7871-9EFC-D2DF
TEST(ClockPorts, APeriodicWorkGetsTheInstantOfTheClock)
{
    FakeClock clock;
    LastTick work;
    clock.set(Instant<ms>{Delay<ms>{kPastWrapMs}});
    work.tick(clock.now());
    EXPECT_EQ(work.last().fromOrigin().value(), kPastWrapMs);
}

}  // namespace
