// uses-cert: stamp-file GOLD 9CA5-CD1D-71F9-779F
/// @file
/// Record and queries of the boot self-test outcomes.

#include "boot/self_test_report.hpp"

#include <algorithm>

namespace boot {

// uses-cert: stamp GOLD C147-327C-3D0B-E255
void SelfTestReport::record(CheckId check, CheckResult outcome) noexcept
{
    results_[indexOf(check)] = outcome;
}

// uses-cert: stamp GOLD 302C-B5E4-8499-24EB
CheckResult SelfTestReport::result(CheckId check) const noexcept
{
    return results_[indexOf(check)];
}

// uses-cert: stamp GOLD B087-7782-1344-9DF5
std::size_t SelfTestReport::countWith(CheckResult outcome) const noexcept
{
    return static_cast<std::size_t>(std::ranges::count(results_, outcome));
}

// uses-cert: stamp GOLD 6D8B-A009-F9AC-686C
bool SelfTestReport::allPassed() const noexcept
{
    return countWith(CheckResult::Passed) == kCheckCount;
}

// uses-cert: stamp GOLD D390-0997-47CF-B6A1
void SelfTestReport::holdConfirm() noexcept
{
    hold_ = ConfirmHold::ForBoot;
}

// uses-cert: stamp GOLD 8D00-209A-64E0-EF46
ConfirmHold SelfTestReport::confirmHold() const noexcept
{
    return hold_;
}

// uses-cert: stamp GOLD BFA0-E5C9-F901-000B
std::size_t SelfTestReport::indexOf(CheckId check) noexcept
{
    return static_cast<std::size_t>(check);
}

}  // namespace boot
