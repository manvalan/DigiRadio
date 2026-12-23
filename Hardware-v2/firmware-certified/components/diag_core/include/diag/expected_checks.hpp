// uses-cert: stamp-file GOLD 5BA3-5163-4590-8965
/// @file
/// Which checks an image needs at this start.
#pragma once

#include <bitset>
#include <cstddef>

#include "diag/diag_checks.hpp"
#include "power/i_battery_fitment.hpp"

namespace diag {

/// Whether the image composes the filesystem.
enum class FilesystemPart { NotComposed, Composed };

/// The set of checks expected at this start. Only expectedChecks() builds
/// one, so it is the only place that can leave a check out.
// uses-cert: stamp GOLD 729B-6961-13DE-48D2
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
    // uses-cert: stamp GOLD ACB9-C7BC-BCA2-E876
    explicit ExpectedChecks(
        const std::bitset<kPeripheralCheckCount>& set) noexcept
        : set_(set)
    {
    }

    friend ExpectedChecks expectedChecks(power::BatteryFitted fitted,
                                         FilesystemPart filesystem) noexcept;

    std::bitset<kPeripheralCheckCount> set_;
};

/// Every check with a battery declared and the filesystem composed. Without
/// a battery, the checks of the battery parts are not expected; without the
/// filesystem, its check is not; nothing else can leave the list. The
/// composition calls it once at the start, so a new declaration counts from
/// the next start.
[[nodiscard]] ExpectedChecks expectedChecks(
    power::BatteryFitted fitted, FilesystemPart filesystem) noexcept;

}  // namespace diag
