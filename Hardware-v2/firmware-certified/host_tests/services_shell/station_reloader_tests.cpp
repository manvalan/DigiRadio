// uses-cert: stamp-file GOLD B1D6-98E1-F462-7FAA
/// @file
/// Tests of the retry of a station list that could not be loaded.
#include <gtest/gtest.h>

#include <cstddef>
#include <expected>

#include "reloader_test_constants.hpp"
#include "services_shell_test_constants.hpp"
#include "svc_shell/station_reloader.hpp"

namespace {

using namespace services_shell_test;
using svc::StationListCondition;

/// A loader that counts the calls and ends in the condition it is told.
// uses-cert: stamp GOLD 7B28-8A54-00F8-08B0
class FakeLoad final : public svc::IStationLoad {
public:
    /// The condition the next load leaves.
    // uses-cert: stamp GOLD E866-8E43-E16A-7EB0
    void willEndIn(StationListCondition condition) { after_ = condition; }

    /// The loads asked for.
    // uses-cert: stamp GOLD 9D4C-427D-2DC2-FF3C
    [[nodiscard]] std::size_t loads() const { return loads_; }

    /// Counts the call and takes the announced condition.
    // uses-cert: stamp GOLD 8E8D-E38F-3DC7-2903
    std::expected<void, svc::StationLoadError> load() override
    {
        ++loads_;
        condition_ = after_;
        return {};
    }

    /// The condition of the list.
    // uses-cert: stamp GOLD E460-CE25-8563-3C1D
    StationListCondition condition() const override { return condition_; }

private:
    StationListCondition condition_{StationListCondition::NotLoaded};
    StationListCondition after_{StationListCondition::NotLoaded};
    std::size_t loads_{0};
};

/// A reloader over the fake loader.
// uses-cert: stamp GOLD C325-D03C-1D11-3B79
class ReloaderFixture : public ::testing::Test {
protected:
    FakeLoad load_;
    svc_shell::StationReloader reloader_{load_};
};

}  // namespace

/// It tries at once, then only after a whole period.
// uses-cert: stamp GOLD EE98-59E1-ED9B-465C
TEST_F(ReloaderFixture, RetriesOncePerPeriod)
{
    reloader_.tick(kStartMs);
    EXPECT_EQ(load_.loads(), 1);

    reloader_.tick(kBeforeRetryMs);
    EXPECT_EQ(load_.loads(), 1);

    reloader_.tick(kRetryMs);
    EXPECT_EQ(load_.loads(), 2);
}

/// A loaded or an unreadable list is left alone.
// uses-cert: stamp GOLD B5DA-9448-1E49-A841
TEST_F(ReloaderFixture, StopsOnceTheListIsKnown)
{
    for (const auto known : {StationListCondition::Loaded,
                             StationListCondition::Unreadable}) {
        FakeLoad load;
        svc_shell::StationReloader reloader{load};
        load.willEndIn(known);
        reloader.tick(kStartMs);

        reloader.tick(kLaterMs);

        EXPECT_EQ(load.loads(), 1);
    }
}

/// The period is measured beyond the range of a 32-bit millisecond counter.
// uses-cert: stamp GOLD 117A-4917-5E31-40E9
TEST_F(ReloaderFixture, MeasuresThePeriodBeyondThe32BitRange)
{
    reloader_.tick(kNearWrapMs);

    reloader_.tick(kWrappedEarlyMs);
    EXPECT_EQ(load_.loads(), 1);

    reloader_.tick(kWrappedDueMs);
    EXPECT_EQ(load_.loads(), 2);
}
