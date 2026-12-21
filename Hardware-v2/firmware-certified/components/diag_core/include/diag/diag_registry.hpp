// uses-cert: stamp-file GOLD B408-E8FA-141E-CAEF
/// @file
/// Registry of the peripheral checks, one for each expected peripheral.
#pragma once

#include <array>

#include "diag/diag_check.hpp"
#include "diag/diag_checks.hpp"
#include "platform/platform_error.hpp"

namespace diag {

/// Holds the check of each expected peripheral. Every check is added during
/// the start, before any other task reads the registry. A peripheral that
/// nothing registered reads as NotRun, so it is never counted as good.
// uses-cert: stamp GOLD AEB8-F526-061C-5744
class DiagRegistry {
public:
    /// Registers the check of a peripheral; it must outlive the registry.
    /// BadArgument for a second check of the same peripheral, or for an id
    /// that is not in the expected list.
    [[nodiscard]] platform::PlatformStatus add(PeripheralCheck check,
                                               const IDiagCheck& source);

    /// Reading of one peripheral; NotRun, "not_registered", without one.
    [[nodiscard]] Reading reading(PeripheralCheck check) const;

    /// Failed if any check failed, else NotRun if any did not run, else
    /// Passed.
    [[nodiscard]] Outcome summary() const;

private:
    std::array<const IDiagCheck*, kPeripheralCheckCount> checks_{};
};

}  // namespace diag
