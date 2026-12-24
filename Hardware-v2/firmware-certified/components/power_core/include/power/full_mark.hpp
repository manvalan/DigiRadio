// uses-cert: stamp-file GOLD C4FD-B397-6BC5-0DBE
/// @file
/// Records the full charge at the end of each charge of the charger.
#pragma once

#include <optional>

#include "power/charger_status.hpp"
#include "power/full_charge.hpp"

namespace power {

/// Records the charge at the edge of CHRG_STAT to "termination done", only
/// with an input present, a fresh gauge reading and the charge on: a
/// termination while the firmware holds the charge off does not count. It
/// writes the store only when the value changes. It runs in the power task.
// uses-cert: stamp GOLD 88D5-024D-ABBB-AC33
class FullMark {
public:
    /// Uses the store without reading it yet.
    // uses-cert: stamp GOLD F6C0-1CED-0AB1-2ED4
    explicit FullMark(IFullChargeStore& store) noexcept : store_{store} {}

    /// Loads the stored value; call it once, after the storage started.
    void begin();

    /// Takes one round of the charger and the gauge.
    void observe(const FullMarkInputs& inputs);

    /// The full charge in force; nothing until a termination was recorded.
    // uses-cert: stamp GOLD 0160-D290-5769-9277
    [[nodiscard]] std::optional<FullCharge> full() const noexcept
    {
        return full_;
    }

private:
    /// Stores the charge when it is plausible and new.
    void record(StateOfCharge charge);

    IFullChargeStore& store_;
    std::optional<FullCharge> full_{};
    /// CHRG_STAT of the round before; Done at first, so only a change that
    /// was seen counts.
    ChargePhase last_{ChargePhase::Done};
};

}  // namespace power
