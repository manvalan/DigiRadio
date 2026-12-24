// uses-cert: stamp-file GOLD E25E-6404-5DFE-80FD
/// @file
/// Host tests of the pair and of the throttle of periodic works.

#include <cstdint>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "boot/periodic_compose.hpp"
#include "roam_test_constants.hpp"
#include "../instant_at.hpp"

namespace {

using test_time::at;

/// A work that records its name and the time of every tick in a log.
// uses-cert: stamp GOLD DD41-74DE-27F1-7AF3
class LoggedWork final : public core::IPeriodic {
public:
    /// Writes into the log, which outlives the work.
    // uses-cert: stamp GOLD D9B9-67E9-86D4-D848
    LoggedWork(std::vector<std::string>& log, std::string name)
        : log_(log), name_(std::move(name))
    {
    }

    /// Records "name@time".
    // uses-cert: stamp GOLD 643E-F90E-7291-9E33
    void tick(core::Instant<core::ms> now) override
    {
        log_.push_back(
            name_ + "@" + std::to_string(now.fromOrigin().value()));
    }

private:
    std::vector<std::string>& log_;
    std::string name_;
};

}  // namespace

/// The first work ticks before the second, with the same time.
// uses-cert: stamp GOLD AEBC-DCA0-037A-1570
TEST(PeriodicPair, TicksTheFirstThenTheSecond)
{
    std::vector<std::string> log;
    LoggedWork first(log, "a");
    LoggedWork second(log, "b");
    boot::PeriodicPair pair(first, second);
    pair.tick(at(roam_test::kStart));
    const std::vector<std::string> expected{"a@100000", "b@100000"};
    EXPECT_EQ(log, expected);
}

/// The first tick goes through.
// uses-cert: stamp GOLD 3394-FE91-99D8-4520
TEST(ThrottledPeriodic, TheFirstTickGoesThrough)
{
    std::vector<std::string> log;
    LoggedWork work(log, "w");
    boot::ThrottledPeriodic throttled(work, roam_test::kStep);
    throttled.tick(at(roam_test::kStart));
    EXPECT_EQ(log.size(), 1U);
}

/// A tick before the period has passed is dropped, one at the period goes.
// uses-cert: stamp GOLD D81F-C813-12E3-F71E
TEST(ThrottledPeriodic, TicksInsideThePeriodAreDropped)
{
    std::vector<std::string> log;
    LoggedWork work(log, "w");
    boot::ThrottledPeriodic throttled(work, roam_test::kStep);
    throttled.tick(at(roam_test::kStart));
    throttled.tick(at(roam_test::kStart + roam_test::kStep -
                      core::Delay<core::ms>{1}));
    EXPECT_EQ(log.size(), 1U);
    throttled.tick(at(roam_test::kStart + roam_test::kStep));
    EXPECT_EQ(log.size(), 2U);
}

/// The period is measured across 2^32 ms, where a 32-bit uptime would wrap.
// uses-cert: stamp GOLD 4690-9668-C24C-AEF6
TEST(ThrottledPeriodic, ThePeriodHoldsPastThirtyTwoBits)
{
    std::vector<std::string> log;
    LoggedWork work(log, "w");
    boot::ThrottledPeriodic throttled(work, roam_test::kStep);
    const auto before = at(roam_test::kBeforeWrap);
    const auto after = before + roam_test::kJustUnderPause;
    ASSERT_GT(after.fromOrigin().value(), roam_test::kThirtyTwoBitRange);
    throttled.tick(before);
    throttled.tick(after);
    EXPECT_EQ(log.size(), 2U);
}
