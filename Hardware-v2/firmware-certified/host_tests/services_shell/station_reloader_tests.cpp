// uses-cert: stamp-file GOLD 9E90-605B-6994-E3E2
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
// uses-cert: stamp GOLD 032A-14B4-9977-1796
class FakeLoad final : public svc::IStationLoad {
public:
    /// The condition the next load leaves.
    // uses-cert: stamp GOLD 4E32-42DC-0369-B196
    void willEndIn(StationListCondition condition) { after_ = condition; }

    /// The loads asked for.
    // uses-cert: stamp GOLD A35F-E52A-FE93-51F0
    [[nodiscard]] std::size_t loads() const { return loads_; }

    /// Counts the call and takes the announced condition.
    // uses-cert: stamp GOLD 729A-6750-17AD-800A
    std::expected<void, svc::StationLoadError> load() override
    {
        ++loads_;
        condition_ = after_;
        return {};
    }

    /// The condition of the list.
    // uses-cert: stamp GOLD 686A-5977-41E5-D677
    StationListCondition condition() const override { return condition_; }

private:
    StationListCondition condition_{StationListCondition::NotLoaded};
    StationListCondition after_{StationListCondition::NotLoaded};
    std::size_t loads_{0};
};

/// A reloader over the fake loader.
// uses-cert: stamp GOLD 9DE1-EECC-BF68-6AE6
class ReloaderFixture : public ::testing::Test {
protected:
    FakeLoad load_;
    svc_shell::StationReloader reloader_{load_};
};

}  // namespace

/// It tries at once, then only after a whole period.
// uses-cert: stamp GOLD D306-420E-8F6B-9F26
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
// uses-cert: stamp GOLD CADB-5904-637A-AA36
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
// uses-cert: stamp GOLD 3BD3-4476-76C6-F76E
TEST_F(ReloaderFixture, MeasuresThePeriodBeyondThe32BitRange)
{
    reloader_.tick(kNearWrapMs);

    reloader_.tick(kWrappedEarlyMs);
    EXPECT_EQ(load_.loads(), 1);

    reloader_.tick(kWrappedDueMs);
    EXPECT_EQ(load_.loads(), 2);
}
