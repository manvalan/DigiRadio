// uses-cert: stamp-file GOLD DD84-FFA8-57FA-6B83
/// @file
/// Registry of the peripheral checks, one for each expected peripheral.
#pragma once

#include <array>
#include <cstdint>
#include <optional>

#include "core/monotonic_clock.hpp"
#include "diag/diag_check.hpp"
#include "diag/diag_checks.hpp"
#include "diag/expected_checks.hpp"
#include "platform/platform_error.hpp"

namespace diag {

/// Whether the registry took every check it was given.
enum class Registrations { AllAccepted, Refused };

/// Whether every expected Required check has been registered.
enum class Coverage { Complete, Missing };

/// Holds the check of each peripheral and judges the expected ones. Every
/// check is added during the start, before any other task reads the
/// registry. An expected peripheral that nothing registered reads as NotRun,
/// so it is never counted as good, and coverage() tells it as Missing. A
/// refused registration is remembered and makes the summary Failed; the boot
/// goes on. add() runs before the tasks start, so the plain fields need no
/// lock.
// uses-cert: stamp GOLD E197-437D-3D7D-87BE
class DiagRegistry {
public:
    /// Judges the age of the readings on this clock, which must outlive the
    /// registry, and only the expected checks.
    // uses-cert: stamp GOLD 3B23-BEF0-2EFE-D2A7
    DiagRegistry(const core::IMonotonicClock& clock,
                 const ExpectedChecks& expected) noexcept
        : clock_(clock), expected_(expected)
    {
    }

    /// True when the check counts at this start. A check that does not is
    /// taken by add() and then never read.
    [[nodiscard]] bool expects(PeripheralCheck check) const noexcept;

    /// Milliseconds since the reading of the check was taken; empty without
    /// a check or without an instant.
    [[nodiscard]] std::optional<std::uint32_t> ageMs(
        PeripheralCheck check) const;

    /// Registers the check of a peripheral; it must outlive the registry.
    /// BadArgument for a second check of the same peripheral, or for an id
    /// outside the list of checks; registrations() keeps the refusal. A check
    /// that is not expected at this start is accepted.
    [[nodiscard]] platform::PlatformStatus add(PeripheralCheck check,
                                               const IDiagCheck& source);

    /// Reading of one peripheral; NotRun, "not_registered", without one.
    /// A pass without an instant is NotRun, "no_time", and a pass older
    /// than its maximum age is NotRun, "stale". A failure never expires.
    [[nodiscard]] Reading reading(PeripheralCheck check) const;

    /// Failed if a registration was refused or any Required check failed,
    /// else NotRun if any Required one did not run, else Passed. An
    /// Informative check is left to reading().
    [[nodiscard]] Outcome summary() const;

    /// Refused once any add() was refused, and from then on.
    [[nodiscard]] Registrations registrations() const noexcept;

    /// Missing while an expected Required check has no registration. An
    /// Informative or not expected check does not count.
    [[nodiscard]] Coverage coverage() const noexcept;

private:
    /// What the pass of a registered check is worth now.
    [[nodiscard]] Reading judged(PeripheralCheck check,
                                 const Reading& pass) const;

    /// The clock in the 32 bits of the reading instants; it wraps with them.
    [[nodiscard]] std::uint32_t nowMs() const;

    /// The source of a check to read: null without one or when the check is
    /// not expected.
    [[nodiscard]] const IDiagCheck* sourceOf(
        PeripheralCheck check) const noexcept;

    const core::IMonotonicClock& clock_;
    ExpectedChecks expected_;
    std::array<const IDiagCheck*, kPeripheralCheckCount> checks_{};
    Registrations registrations_ = Registrations::AllAccepted;
};

}  // namespace diag
