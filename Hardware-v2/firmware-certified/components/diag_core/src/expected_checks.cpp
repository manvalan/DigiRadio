// uses-cert: stamp-file GOLD AF45-8CF7-A715-4EB5
/// @file
/// The one rule that says which checks an image needs.

#include "diag/expected_checks.hpp"

namespace diag {

// uses-cert: stamp GOLD FFBB-CC58-448B-8F18
bool ExpectedChecks::contains(PeripheralCheck check) const noexcept
{
    const auto index = static_cast<std::size_t>(check);
    return index < set_.size() && set_[index];
}

// uses-cert: stamp GOLD 4066-7125-9A77-215F
CheckRole ExpectedChecks::roleOf(PeripheralCheck check) const noexcept
{
    const auto index = static_cast<std::size_t>(check);
    return index < kPeripheralCheckRoles.size() ? kPeripheralCheckRoles[index]
                                                : CheckRole::Required;
}

// uses-cert: stamp GOLD DD82-BB6E-5D98-46C4
bool ExpectedChecks::blocksConfirm(PeripheralCheck check) const noexcept
{
    return contains(check) && roleOf(check) == CheckRole::Required;
}

// uses-cert: stamp GOLD 6B3A-ECA4-A938-5285
std::size_t ExpectedChecks::count() const noexcept
{
    return set_.count();
}

// uses-cert: stamp GOLD 712E-7179-4B4E-850B
ExpectedChecks expectedChecks(power::BatteryFitted fitted) noexcept
{
    std::bitset<kPeripheralCheckCount> set;
    set.set();
    if (fitted == power::BatteryFitted::No) {
        set.reset(static_cast<std::size_t>(PeripheralCheck::Gauge));
        set.reset(static_cast<std::size_t>(PeripheralCheck::Battery));
    }
    return ExpectedChecks{set};
}

}  // namespace diag
