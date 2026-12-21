// uses-cert: stamp-file GOLD 0FFA-5D6D-9C12-0B11
/// @file
/// Record and queries of the boot self-test outcomes.

#include "boot/self_test_report.hpp"

#include <algorithm>

namespace boot {

// uses-cert: stamp GOLD E3CC-11B1-1330-399C
void SelfTestReport::record(CheckId check, CheckResult outcome) noexcept
{
    results_[indexOf(check)] = outcome;
}

// uses-cert: stamp GOLD 399A-20D6-2C17-66C5
CheckResult SelfTestReport::result(CheckId check) const noexcept
{
    return results_[indexOf(check)];
}

// uses-cert: stamp GOLD 22DD-00A9-36AD-15EA
std::size_t SelfTestReport::countWith(CheckResult outcome) const noexcept
{
    return static_cast<std::size_t>(std::ranges::count(results_, outcome));
}

// uses-cert: stamp GOLD FAD6-8F6C-A106-A997
bool SelfTestReport::allPassed() const noexcept
{
    return countWith(CheckResult::Passed) == kCheckCount;
}

// uses-cert: stamp GOLD 13D5-53D8-E731-3D9E
std::size_t SelfTestReport::indexOf(CheckId check) noexcept
{
    return static_cast<std::size_t>(check);
}

}  // namespace boot
