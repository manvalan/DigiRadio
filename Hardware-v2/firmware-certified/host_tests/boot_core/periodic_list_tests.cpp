// uses-cert: stamp-file GOLD 1866-4D99-5546-544D
/// @file
/// Host tests of the list of periodic works.

#include <array>
#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "boot/periodic_compose.hpp"
#include "boot/periodic_constants.hpp"
#include "periodic_list_test_constants.hpp"
#include "../instant_at.hpp"

namespace {

using boot::PeriodicListError;
using test_time::at;

/// A work that records its name and the time of every tick in a log.
// uses-cert: stamp GOLD D45D-4F10-A5FB-32C9
class LoggedJob final : public core::IPeriodic {
public:
    /// Writes into the log, which outlives the job.
    // uses-cert: stamp GOLD F6E3-DE42-BCC8-59D5
    LoggedJob(std::vector<std::string>& log, std::string name)
        : log_(log), name_(std::move(name))
    {
    }

    /// Records "name@time".
    // uses-cert: stamp GOLD 9C06-FF56-C94F-391E
    void tick(core::Instant<core::ms> now) override
    {
        log_.push_back(
            name_ + "@" + std::to_string(now.fromOrigin().value()));
    }

private:
    std::vector<std::string>& log_;
    std::string name_;
};

/// Why the list of these jobs is refused; nullopt when it is accepted.
// uses-cert: stamp GOLD A22C-0F17-1F68-943F
std::optional<PeriodicListError> refusal(
    std::span<core::IPeriodic* const> jobs)
{
    const auto list = boot::PeriodicList::make(jobs);
    if (list.has_value()) {
        return std::nullopt;
    }
    return list.error();
}

}  // namespace

// uses-cert: stamp GOLD E550-AA4C-63BE-5C26
TEST(PeriodicList, TicksTheJobsInOrderWithTheSameInstant)
{
    std::vector<std::string> log;
    LoggedJob one(log, "1");
    LoggedJob two(log, "2");
    LoggedJob three(log, "3");
    const std::vector<core::IPeriodic*> jobs{&one, &two, &three};
    auto list = boot::PeriodicList::make(jobs);
    ASSERT_TRUE(list.has_value());
    list->tick(at(boot_test::kListTick));
    const std::vector<std::string> expected{"1@100000", "2@100000",
                                            "3@100000"};
    EXPECT_EQ(log, expected);
}

// uses-cert: stamp GOLD D2B1-AC7A-8944-65BC
TEST(PeriodicList, TakesElevenJobsAndRefusesTwelve)
{
    std::vector<std::string> log;
    LoggedJob job(log, "j");
    std::vector<core::IPeriodic*> jobs(boot::kMaxPeriodicJobs, &job);
    auto list = boot::PeriodicList::make(jobs);
    ASSERT_TRUE(list.has_value());
    list->tick(at(boot_test::kListTick));
    EXPECT_EQ(log.size(), boot_test::kFullListTicks);
    jobs.resize(boot_test::kOneJobTooMany, &job);
    EXPECT_EQ(refusal(jobs), PeriodicListError::TooMany);
}

// uses-cert: stamp GOLD A512-0A1F-52AF-ECCB
TEST(PeriodicList, RefusesAMissingJob)
{
    std::vector<std::string> log;
    LoggedJob job(log, "j");
    const std::array<core::IPeriodic*, 2> jobs{&job, nullptr};
    EXPECT_EQ(refusal(jobs), PeriodicListError::MissingJob);
}

// uses-cert: stamp GOLD FA2D-0BC5-94DC-2A03
TEST(PeriodicList, WithoutJobsIsValidAndDoesNothing)
{
    auto list = boot::PeriodicList::make({});
    ASSERT_TRUE(list.has_value());
    list->tick(at(boot_test::kListTick));
}
