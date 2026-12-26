// uses-cert: stamp-file GOLD A488-6F57-6437-E5E2
/// @file
/// One round of the power monitor given to two observers.
#pragma once

#include "power/power_observers.hpp"

namespace power {

/// Hands each round to two observers, as the status cell and the history
/// keep the same one.
// uses-cert: stamp GOLD 9558-79B8-D0CE-229D
class StatusFanout final : public IPowerStatusObserver {
public:
    /// Both must outlive this object.
    // uses-cert: stamp GOLD FC3E-EB08-CD16-37B6
    StatusFanout(IPowerStatusObserver& first,
                 IPowerStatusObserver& second) noexcept
        : first_(first), second_(second)
    {
    }

    /// Tells the first, then the second.
    void onRound(
        const PowerStatus& status, const ChargeDecision& charge) override;

private:
    IPowerStatusObserver& first_;
    IPowerStatusObserver& second_;
};

}  // namespace power
