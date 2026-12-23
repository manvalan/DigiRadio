// uses-cert: stamp-file GOLD EC9B-DE53-16F5-4C7B
/// @file
/// The one rule that says which checks an image needs.

#include "diag/expected_checks.hpp"

namespace diag {

// uses-cert: stamp GOLD CBA7-5A56-9613-9D5D
bool ExpectedChecks::contains(PeripheralCheck check) const noexcept
{
    const auto index = static_cast<std::size_t>(check);
    return index < set_.size() && set_[index];
}

// uses-cert: stamp GOLD 5A89-4423-B261-5B35
CheckRole ExpectedChecks::roleOf(PeripheralCheck check) const noexcept
{
    const auto index = static_cast<std::size_t>(check);
    return index < kPeripheralCheckRoles.size() ? kPeripheralCheckRoles[index]
                                                : CheckRole::Required;
}

// uses-cert: stamp GOLD 5AB6-7D1E-8212-633D
bool ExpectedChecks::blocksConfirm(PeripheralCheck check) const noexcept
{
    return contains(check) && roleOf(check) == CheckRole::Required;
}

// uses-cert: stamp GOLD AAD5-4F62-F1DD-939F
std::size_t ExpectedChecks::count() const noexcept
{
    return set_.count();
}

// uses-cert: stamp GOLD 356B-4077-F614-68C3
ExpectedChecks expectedChecks(power::BatteryFitted fitted,
                              FilesystemPart filesystem) noexcept
{
    std::bitset<kPeripheralCheckCount> set;
    set.set();
    if (fitted == power::BatteryFitted::No) {
        set.reset(static_cast<std::size_t>(PeripheralCheck::Gauge));
        set.reset(static_cast<std::size_t>(PeripheralCheck::Battery));
    }
    if (filesystem == FilesystemPart::NotComposed) {
        set.reset(static_cast<std::size_t>(PeripheralCheck::Filesystem));
    }
    return ExpectedChecks{set};
}

}  // namespace diag
