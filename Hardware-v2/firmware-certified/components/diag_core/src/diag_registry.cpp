// uses-cert: stamp-file GOLD 0F59-6E38-6F1A-63C2
/// @file
/// Registration and reading of the peripheral checks.

#include "diag/diag_registry.hpp"

#include <cstddef>
#include <expected>

namespace diag {

/// A refused registration leaves the registry as it was.
// uses-cert: stamp GOLD C494-0B0F-1451-54DA
platform::PlatformStatus DiagRegistry::add(PeripheralCheck check,
                                           const IDiagCheck& source)
{
    const auto index = static_cast<std::size_t>(check);
    if (index >= checks_.size() || checks_[index] != nullptr) {
        return std::unexpected(platform::PlatformError::BadArgument);
    }
    checks_[index] = &source;
    return {};
}

/// An id outside the list has no check either, so it reads the same way.
// uses-cert: stamp GOLD 4DDD-2462-E2D5-7A42
Reading DiagRegistry::reading(PeripheralCheck check) const
{
    const auto index = static_cast<std::size_t>(check);
    if (index >= checks_.size() || checks_[index] == nullptr) {
        return makeReading(Outcome::NotRun, kNotRegisteredDetail);
    }
    return checks_[index]->read();
}

/// Each check is read once, so one that changes during the walk cannot be
/// seen twice with two outcomes.
// uses-cert: stamp GOLD 421F-324E-FB9C-B15D
Outcome DiagRegistry::summary() const
{
    Outcome total = Outcome::Passed;
    for (const auto check : kExpectedChecks) {
        const Outcome outcome = reading(check).outcome;
        if (outcome == Outcome::Failed) {
            return outcome;
        }
        if (outcome == Outcome::NotRun) {
            total = outcome;
        }
    }
    return total;
}

}  // namespace diag
