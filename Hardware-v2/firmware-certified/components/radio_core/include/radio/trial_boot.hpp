// uses-cert: stamp-file GOLD 9C9E-1E18-1595-BCF4
/// @file
/// The wrap of the trial image: a TrialPowerUp over the factory source,
/// built when the radio gives it the factory source.
#pragma once

#include <optional>

#include "radio/power_up_wrap.hpp"
#include "radio/trial_power_up.hpp"

namespace radio {

/// Owns the TrialPowerUp of the trial image. Nothing is stored.
// uses-cert: stamp GOLD 9CE5-B479-FC19-96C9
class TrialBoot final : public IPowerUpWrap {
public:
    /// Builds the trial over the factory source; the boot reads it and
    /// asks it to fall back.
    [[nodiscard]] BootSource wrap(
        const IPowerUpSource& factory) noexcept override;

    /// The trial, none before the radio is built.
    [[nodiscard]] TrialPowerUp* trial() noexcept;

private:
    std::optional<TrialPowerUp> trial_;
};

}  // namespace radio
