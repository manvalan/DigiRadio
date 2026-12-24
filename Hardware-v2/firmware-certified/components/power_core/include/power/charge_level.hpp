// uses-cert: stamp-file GOLD E55A-2D91-8878-BBA2
/// @file
/// The level rule of the charge: held at kChargeStopCharge, started again
/// below kChargeResumeCharge, from the charge the gauge reads.
#pragma once

#include <cstdint>
#include <optional>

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

/// The stop with its hysteresis. A missing reading keeps the verdict, so a
/// single failed read does not start the charge again.
// uses-cert: stamp GOLD 4E93-913B-A0C6-BC47
class FullChargeRule {
public:
    /// Takes the charge of one round; nothing keeps the verdict.
    void observe(const std::optional<StateOfCharge>& charge) noexcept;

    /// The verdict of the last reading.
    [[nodiscard]] LevelVerdict verdict() const noexcept;

private:
    LevelVerdict last_{LevelVerdict::Unknown};
};

/// The charge as the app shows it: 0 to 100 over 0 to kChargeStopCharge,
/// never above 100.
[[nodiscard]] core::Ratio<core::percent> shownCharge(
    StateOfCharge charge) noexcept;

}  // namespace power
