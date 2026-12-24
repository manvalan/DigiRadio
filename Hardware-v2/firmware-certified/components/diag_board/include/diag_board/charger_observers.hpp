// uses-cert: stamp-file GOLD 80AA-FCAA-278D-608B
/// @file
/// One charger reading given to two checks.
#pragma once

#include <cstdint>

#include "power/power_observers.hpp"

namespace diag {

/// Hands each reading of the charger to two observers, as the charger and
/// the battery checks judge the same one.
// uses-cert: stamp GOLD F255-61D4-CC67-8F50
class ChargerObservers final : public power::IChargerObserver {
public:
    /// Both must outlive this object.
    // uses-cert: stamp GOLD 4CFB-3251-E14B-D44F
    ChargerObservers(power::IChargerObserver& first,
                     power::IChargerObserver& second) noexcept
        : first_(first), second_(second)
    {
    }

    /// Passes the reading to the first, then to the second.
    void onStatus(
        const platform::PlatformResult<power::ChargerStatus>& status,
        std::uint32_t nowMs) override;

private:
    power::IChargerObserver& first_;
    power::IChargerObserver& second_;
};

}  // namespace diag
