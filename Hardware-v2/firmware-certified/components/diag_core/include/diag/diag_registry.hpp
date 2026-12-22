// uses-cert: stamp-file GOLD BBC8-03EF-FDB8-5A63
/// @file
/// Registry of the peripheral checks, one for each expected peripheral.
#pragma once

#include <array>
#include <cstdint>
#include <optional>

#include "boot/clock.hpp"
#include "diag/diag_check.hpp"
#include "diag/diag_checks.hpp"
#include "platform/platform_error.hpp"

namespace diag {

/// Whether the registry took every check it was given.
enum class Registrations { AllAccepted, Refused };

/// Holds the check of each expected peripheral. Every check is added during
/// the start, before any other task reads the registry. A peripheral that
/// nothing registered reads as NotRun, so it is never counted as good. A
/// refused registration is remembered and makes the summary Failed; the
/// boot goes on. add() runs before the tasks start, so the plain fields
/// need no lock.
// uses-cert: stamp GOLD BC39-D909-EF9C-9FF5
class DiagRegistry {
public:
    /// Judges the age of the readings on this clock, which must outlive the
    /// registry.
    // uses-cert: stamp GOLD F34A-97E7-75D1-EC55
    explicit DiagRegistry(const boot::IClock& clock) noexcept
        : clock_(clock)
    {
    }

    /// Milliseconds since the reading of the check was taken; empty without
    /// a check or without an instant.
    [[nodiscard]] std::optional<std::uint32_t> ageMs(
        PeripheralCheck check) const;

    /// Registers the check of a peripheral; it must outlive the registry.
    /// BadArgument for a second check of the same peripheral, or for an id
    /// that is not in the expected list; registrations() keeps the refusal.
    [[nodiscard]] platform::PlatformStatus add(PeripheralCheck check,
                                               const IDiagCheck& source);

    /// Reading of one peripheral; NotRun, "not_registered", without one.
    /// A pass without an instant is NotRun, "no_time", and a pass older
    /// than its maximum age is NotRun, "stale". A failure never expires.
    [[nodiscard]] Reading reading(PeripheralCheck check) const;

    /// Failed if a registration was refused or any check failed, else
    /// NotRun if any did not run, else Passed.
    [[nodiscard]] Outcome summary() const;

    /// Refused once any add() was refused, and from then on.
    [[nodiscard]] Registrations registrations() const noexcept;

private:
    /// What the pass of a registered check is worth now.
    [[nodiscard]] Reading judged(PeripheralCheck check,
                                 const Reading& pass) const;

    const boot::IClock& clock_;
    std::array<const IDiagCheck*, kPeripheralCheckCount> checks_{};
    Registrations registrations_ = Registrations::AllAccepted;
};

}  // namespace diag
