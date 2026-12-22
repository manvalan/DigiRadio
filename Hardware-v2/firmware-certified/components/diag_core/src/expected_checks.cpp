// uses-cert: stamp-file GOLD 2DCA-55F4-3AAA-3E8C
/// @file
/// The one rule that says which checks an image needs.

#include "diag/expected_checks.hpp"

namespace diag {

// uses-cert: stamp GOLD 0F43-D8CB-3FA7-E6C4
bool ExpectedChecks::contains(PeripheralCheck check) const noexcept
{
    const auto index = static_cast<std::size_t>(check);
    return index < set_.size() && set_[index];
}

// uses-cert: stamp GOLD 9963-9556-163B-36D2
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
