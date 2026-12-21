// uses-cert: stamp-file GOLD 5964-FFDF-CF58-A242
/// @file
/// Host tests of the pair and of the throttle of periodic works.

#include <cstdint>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "boot/periodic_compose.hpp"
#include "roam_test_constants.hpp"

namespace {

/// A work that records its name and the time of every tick in a log.
// uses-cert: stamp GOLD B525-0A8B-E4D8-9579
class LoggedWork final : public boot::IPeriodic {
public:
    /// Writes into the log, which outlives the work.
    // uses-cert: stamp GOLD DD58-E22C-53E5-2E26
    LoggedWork(std::vector<std::string>& log, std::string name)
        : log_(log), name_(std::move(name))
    {
    }

    /// Records "name@time".
    // uses-cert: stamp GOLD 5929-70A7-6220-1755
    void tick(std::uint32_t nowMs) override
    {
        log_.push_back(name_ + "@" + std::to_string(nowMs));
    }

private:
    std::vector<std::string>& log_;
    std::string name_;
};

}  // namespace

/// The first work ticks before the second, with the same time.
// uses-cert: stamp GOLD A848-7937-DBCD-A5C1
TEST(PeriodicPair, TicksTheFirstThenTheSecond)
{
    std::vector<std::string> log;
    LoggedWork first(log, "a");
    LoggedWork second(log, "b");
    boot::PeriodicPair pair(first, second);
    pair.tick(roam_test::kStart);
    const std::vector<std::string> expected{"a@100000", "b@100000"};
    EXPECT_EQ(log, expected);
}

/// The first tick goes through.
// uses-cert: stamp GOLD 25CC-4894-EE75-1242
TEST(ThrottledPeriodic, TheFirstTickGoesThrough)
{
    std::vector<std::string> log;
    LoggedWork work(log, "w");
    boot::ThrottledPeriodic throttled(work, roam_test::kStep);
    throttled.tick(roam_test::kStart);
    EXPECT_EQ(log.size(), 1U);
}

/// A tick before the period has passed is dropped, one at the period goes.
// uses-cert: stamp GOLD 75A0-7E5A-A040-4082
TEST(ThrottledPeriodic, TicksInsideThePeriodAreDropped)
{
    std::vector<std::string> log;
    LoggedWork work(log, "w");
    boot::ThrottledPeriodic throttled(work, roam_test::kStep);
    throttled.tick(roam_test::kStart);
    throttled.tick(roam_test::kStart + roam_test::kStep - 1);
    EXPECT_EQ(log.size(), 1U);
    throttled.tick(roam_test::kStart + roam_test::kStep);
    EXPECT_EQ(log.size(), 2U);
}

/// The period is measured correctly when the 32-bit counter wraps.
// uses-cert: stamp GOLD B80E-D3A1-CF99-617E
TEST(ThrottledPeriodic, TheWrapOfTheCounterIsTolerated)
{
    std::vector<std::string> log;
    LoggedWork work(log, "w");
    boot::ThrottledPeriodic throttled(work, roam_test::kStep);
    throttled.tick(roam_test::kBeforeWrap);
    throttled.tick(roam_test::kBeforeWrap + roam_test::kJustUnderPause);
    EXPECT_EQ(log.size(), 2U);
}
