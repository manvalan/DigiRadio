// uses-cert: stamp-file GOLD 1F77-6E66-3A99-6B85
/// @file
/// The one rule that says which checks an image needs.

#include "diag/expected_checks.hpp"

namespace diag {

// uses-cert: stamp GOLD 7D4D-D047-FDD2-FFF5
bool ExpectedChecks::contains(PeripheralCheck check) const noexcept
{
    const auto index = static_cast<std::size_t>(check);
    return index < set_.size() && set_[index];
}

// uses-cert: stamp GOLD 07FD-B975-98D8-744E
CheckRole ExpectedChecks::roleOf(PeripheralCheck check) const noexcept
{
    const auto index = static_cast<std::size_t>(check);
    return index < kPeripheralCheckRoles.size() ? kPeripheralCheckRoles[index]
                                                : CheckRole::Required;
}

// uses-cert: stamp GOLD A112-1D14-C722-0825
bool ExpectedChecks::blocksConfirm(PeripheralCheck check) const noexcept
{
    return contains(check) && roleOf(check) == CheckRole::Required;
}

// uses-cert: stamp GOLD 6974-B9CB-1544-2AA7
std::size_t ExpectedChecks::count() const noexcept
{
    return set_.count();
}

// uses-cert: stamp GOLD 7C7E-8FF7-900F-5E14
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
