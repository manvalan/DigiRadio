// uses-cert: stamp-file GOLD 866C-8F49-FEF9-712D
/// @file
/// The level rule of the charge: held at kChargeStopCharge, started again
/// below kChargeResumeCharge, from the charge the gauge reads.
#pragma once

#include <cstdint>
#include <optional>

#include "core/point.hpp"
#include "power/full_charge.hpp"
#include "power/max17048.hpp"

namespace power {

/// What the charge of the cell says about charging.
enum class LevelVerdict : std::uint8_t {
    /// No reading yet: the charge is not held for it.
    Unknown,
    /// Below the stop, or not yet back below the resume after one.
    Room,
    /// At the stop, or above the resume since then: the charge is held.
    Full,
};

/// The stop with its hysteresis. A missing reading keeps the verdict until
/// readings have been missing for kChargeLevelSettle; then the rule holds
/// nothing (Unknown), as with no gauge. So a read that comes and goes never
/// beats the charge enable. A clock that went back counts as settled.
// uses-cert: stamp GOLD F6E9-6334-A4C0-8FAC
class FullChargeRule {
public:
    /// Takes the charge of one round at the time.
    void observe(const std::optional<StateOfCharge>& charge,
                 core::Instant<core::ms> now) noexcept;

    /// The verdict the rule holds now.
    [[nodiscard]] LevelVerdict verdict() const noexcept;

private:
    /// The verdict a reading asks for, given the one before.
    [[nodiscard]] LevelVerdict wanted(StateOfCharge charge) const noexcept;

    /// The verdict after a round without a reading.
    [[nodiscard]] LevelVerdict withoutReading(
        core::Instant<core::ms> now) const noexcept;

    LevelVerdict last_{LevelVerdict::Unknown};
    std::optional<core::Instant<core::ms>> missingSince_{};
};

/// The charge as the app shows it: 0 to 100 over 0 to the full charge, or
/// over 0 to kChargeStopCharge while none is recorded; never above 100.
[[nodiscard]] core::Ratio<core::percent> shownCharge(
    StateOfCharge charge,
    const std::optional<FullCharge>& full = std::nullopt) noexcept;

}  // namespace power
