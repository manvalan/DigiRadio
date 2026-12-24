// uses-cert: stamp-file GOLD 96D5-94AD-365D-5F3D
/// @file
/// Record and queries of the boot self-test outcomes.

#include "boot/self_test_report.hpp"

#include <algorithm>

namespace boot {

// uses-cert: stamp GOLD 281F-111F-893F-7704
void SelfTestReport::record(CheckId check, CheckResult outcome) noexcept
{
    results_[indexOf(check)] = outcome;
}

// uses-cert: stamp GOLD F42C-A889-2CE4-87DC
CheckResult SelfTestReport::result(CheckId check) const noexcept
{
    return results_[indexOf(check)];
}

// uses-cert: stamp GOLD 6223-0EB9-E32D-42D6
std::size_t SelfTestReport::countWith(CheckResult outcome) const noexcept
{
    return static_cast<std::size_t>(std::ranges::count(results_, outcome));
}

// uses-cert: stamp GOLD 7DB5-4D53-E724-9AC7
bool SelfTestReport::allPassed() const noexcept
{
    return countWith(CheckResult::Passed) == kCheckCount;
}

// uses-cert: stamp GOLD 83B3-8BCE-A6ED-1EBE
std::size_t SelfTestReport::indexOf(CheckId check) noexcept
{
    return static_cast<std::size_t>(check);
}

}  // namespace boot
