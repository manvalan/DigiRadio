// uses-cert: stamp-file GOLD 233B-376D-9826-2122
/// @file
/// Registry of the peripheral checks, one for each expected peripheral.
#pragma once

#include <array>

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
// uses-cert: stamp GOLD C7EC-1E71-9D2A-0AA1
class DiagRegistry {
public:
    /// Registers the check of a peripheral; it must outlive the registry.
    /// BadArgument for a second check of the same peripheral, or for an id
    /// that is not in the expected list; registrations() keeps the refusal.
    [[nodiscard]] platform::PlatformStatus add(PeripheralCheck check,
                                               const IDiagCheck& source);

    /// Reading of one peripheral; NotRun, "not_registered", without one.
    [[nodiscard]] Reading reading(PeripheralCheck check) const;

    /// Failed if a registration was refused or any check failed, else
    /// NotRun if any did not run, else Passed.
    [[nodiscard]] Outcome summary() const;

    /// Refused once any add() was refused, and from then on.
    [[nodiscard]] Registrations registrations() const noexcept;

private:
    std::array<const IDiagCheck*, kPeripheralCheckCount> checks_{};
    Registrations registrations_ = Registrations::AllAccepted;
};

}  // namespace diag
