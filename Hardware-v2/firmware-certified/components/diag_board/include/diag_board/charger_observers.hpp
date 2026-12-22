// uses-cert: stamp-file GOLD 1E3B-B1E7-42DA-8966
/// @file
/// One charger reading given to two checks.
#pragma once

#include <cstdint>

#include "power/power_observers.hpp"

namespace diag {

/// Hands each reading of the charger to two observers, as the charger and
/// the battery checks judge the same one.
// uses-cert: stamp GOLD 7EDD-72CB-C470-336D
class ChargerObservers final : public power::IChargerObserver {
public:
    /// Both must outlive this object.
    // uses-cert: stamp GOLD 5BCD-A82E-9D7D-D69F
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
