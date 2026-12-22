// uses-cert: stamp-file GOLD 975D-D512-CB94-82F8
/// @file
/// Registration and reading of the peripheral checks.

#include "diag/diag_registry.hpp"

#include <cstddef>
#include <expected>

namespace diag {

/// A refused registration keeps the checks as they were and is remembered.
// uses-cert: stamp GOLD 9CBE-A373-78E2-9B55
platform::PlatformStatus DiagRegistry::add(PeripheralCheck check,
                                           const IDiagCheck& source)
{
    const auto index = static_cast<std::size_t>(check);
    if (index >= checks_.size() || checks_[index] != nullptr) {
        registrations_ = Registrations::Refused;
        return std::unexpected(platform::PlatformError::BadArgument);
    }
    checks_[index] = &source;
    return {};
}

/// An id outside the list has no check either, so it reads the same way.
// uses-cert: stamp GOLD E0F7-6A0D-23AC-9A04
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
// uses-cert: stamp GOLD 01E1-304D-6263-F152
Outcome DiagRegistry::summary() const
{
    if (registrations_ == Registrations::Refused) {
        return Outcome::Failed;
    }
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

// uses-cert: stamp GOLD D761-FDA1-C022-17E4
Registrations DiagRegistry::registrations() const noexcept
{
    return registrations_;
}

}  // namespace diag
