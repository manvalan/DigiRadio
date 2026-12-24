// uses-cert: stamp-file GOLD 4479-18AC-559A-93E4
/// @file
/// Which checks an image needs at this start.
#pragma once

#include <bitset>
#include <cstddef>

#include "diag/diag_checks.hpp"
#include "power/i_battery_fitment.hpp"

namespace diag {

/// The set of checks expected at this start. Only expectedChecks() builds
/// one, so it is the only place that can leave a check out.
// uses-cert: stamp GOLD 8B1E-5F01-C33B-DEF0
class ExpectedChecks {
public:
    /// True when the check is expected; false for an id outside the list.
    [[nodiscard]] bool contains(PeripheralCheck check) const noexcept;

    /// What the check weighs on the confirm; an id outside the list is
    /// Required, the strict answer.
    [[nodiscard]] CheckRole roleOf(PeripheralCheck check) const noexcept;

    /// True when the check is expected and Required: the confirm waits for
    /// its pass.
    [[nodiscard]] bool blocksConfirm(PeripheralCheck check) const noexcept;

    /// Number of expected checks.
    [[nodiscard]] std::size_t count() const noexcept;

private:
    // uses-cert: stamp GOLD E0DB-0C65-76BA-5D82
    explicit ExpectedChecks(
        const std::bitset<kPeripheralCheckCount>& set) noexcept
        : set_(set)
    {
    }

    friend ExpectedChecks expectedChecks(power::BatteryFitted fitted) noexcept;

    std::bitset<kPeripheralCheckCount> set_;
};

/// Every check with a battery declared. Without one, the checks of the
/// battery parts are not expected; nothing else can leave the list. The
/// composition calls it once at the start, so a new declaration counts from
/// the next start.
[[nodiscard]] ExpectedChecks expectedChecks(
    power::BatteryFitted fitted) noexcept;

}  // namespace diag
