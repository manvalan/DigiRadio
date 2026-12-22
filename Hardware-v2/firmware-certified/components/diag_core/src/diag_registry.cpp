// uses-cert: stamp-file GOLD 4657-E297-5F89-F45B
/// @file
/// Registration and reading of the peripheral checks.

#include "diag/diag_registry.hpp"

#include <cstddef>
#include <expected>

namespace diag {

/// A refused registration keeps the checks as they were and is remembered.
// uses-cert: stamp GOLD A136-F1A4-6774-A0FF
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

// uses-cert: stamp GOLD 4464-AAD1-5028-CBD2
bool DiagRegistry::expects(PeripheralCheck check) const noexcept
{
    return expected_.contains(check);
}

/// An id outside the list is not expected, so it has no source either.
// uses-cert: stamp GOLD BA4B-B130-EE10-005E
const IDiagCheck* DiagRegistry::sourceOf(PeripheralCheck check) const noexcept
{
    const auto index = static_cast<std::size_t>(check);
    return expects(check) ? checks_[index] : nullptr;
}

// uses-cert: stamp GOLD 5B01-D176-5C69-A3C1
Reading DiagRegistry::reading(PeripheralCheck check) const
{
    const IDiagCheck* source = sourceOf(check);
    if (source == nullptr) {
        const bool listed = static_cast<std::size_t>(check) < checks_.size();
        return makeReading(Outcome::NotRun, listed && !expects(check)
                                                ? kNotExpectedDetail
                                                : kNotRegisteredDetail);
    }
    const Reading read = source->read();
    return read.outcome == Outcome::Passed ? judged(check, read) : read;
}

/// The clock is read after the check, so a reading is never from the future.
// uses-cert: stamp GOLD 00CC-F310-E703-AF86
Reading DiagRegistry::judged(PeripheralCheck check, const Reading& pass) const
{
    if (!pass.takenAtMs.has_value()) {
        return makeReading(Outcome::NotRun, kNoTimeDetail);
    }
    const std::uint32_t age = clock_.nowMs() - *pass.takenAtMs;
    const auto limit = kPeripheralMaxAgesMs[static_cast<std::size_t>(check)];
    if (limit.has_value() && age > *limit) {
        return makeReading(Outcome::NotRun, kStaleDetail, pass.takenAtMs);
    }
    return pass;
}

/// The subtraction is unsigned, so it holds across a wrap of the clock.
// uses-cert: stamp GOLD E0E7-8093-6560-7599
std::optional<std::uint32_t> DiagRegistry::ageMs(PeripheralCheck check) const
{
    const IDiagCheck* source = sourceOf(check);
    if (source == nullptr) {
        return std::nullopt;
    }
    const auto takenAt = source->read().takenAtMs;
    if (!takenAt.has_value()) {
        return std::nullopt;
    }
    return clock_.nowMs() - *takenAt;
}

/// Each check is read once, so one that changes during the walk cannot be
/// seen twice with two outcomes.
// uses-cert: stamp GOLD 8403-2F8A-A89E-1F8D
Outcome DiagRegistry::summary() const
{
    if (registrations_ == Registrations::Refused) {
        return Outcome::Failed;
    }
    Outcome total = Outcome::Passed;
    for (const auto check : kExpectedChecks) {
        if (!expects(check)) {
            continue;
        }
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

// uses-cert: stamp GOLD CED4-8DC1-298C-11EE
Registrations DiagRegistry::registrations() const noexcept
{
    return registrations_;
}

}  // namespace diag
