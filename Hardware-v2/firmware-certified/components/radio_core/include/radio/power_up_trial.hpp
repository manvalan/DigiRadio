// uses-cert: stamp-file GOLD 6FF5-4167-16A2-4C9A
/// @file
/// POWER_UP values of a trial, kept in RAM only, and the record of a boot
/// that fell back to the factory values.
#pragma once

#include <optional>

#include "radio/crystal_types.hpp"
#include "radio/radio_error.hpp"

namespace radio {

/// The values a trial changes; an empty one keeps the factory value.
// uses-cert: stamp GOLD 85DF-0F90-00AF-E273
struct PowerUpTrial {
    /// IBIAS (ARG3).
    std::optional<CrystalBias> bias;
    /// CTUN (ARG8).
    std::optional<CrystalTrim> trim;
    /// IBIAS_RUN (ARG13).
    std::optional<CrystalRunBias> runBias;
    /// TR_SIZE (ARG2 bits 3:0).
    std::optional<TrSize> trSize;
    /// ARG9.
    std::optional<PowerUpArg9> arg9;

    /// Same five values.
    [[nodiscard]] constexpr bool operator==(
        const PowerUpTrial&) const noexcept = default;

    /// True when the trial changes nothing.
    [[nodiscard]] bool empty() const noexcept;

    /// The factory values with the ones of the trial in their place.
    [[nodiscard]] PowerUpParams over(
        const PowerUpParams& factory) const noexcept;
};

/// A boot with trial values that failed: the trial was dropped and the
/// chip booted again with the factory values.
// uses-cert: stamp GOLD C2A0-F379-2BC7-4D88
struct PowerUpFallback {
    /// The values that were dropped.
    PowerUpTrial discarded;
    /// Why the boot with them failed.
    RadioError error;
};

/// Where the trial of POWER_UP stands.
// uses-cert: stamp GOLD D6C0-4D3E-AB4A-A508
struct PowerUpTrialState {
    /// The values the next boot tries; empty after a fallback.
    PowerUpTrial pending;
    /// Set once a boot with trial values failed, until clear() or adopt().
    std::optional<PowerUpFallback> fallback;
};

}  // namespace radio
