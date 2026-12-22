// uses-cert: stamp-file GOLD F878-27E5-5054-3B95
/// @file
/// Registration and reading of the peripheral checks.

#include "diag/diag_registry.hpp"

#include <cstddef>
#include <expected>

namespace diag {

/// A refused registration keeps the checks as they were and is remembered.
// uses-cert: stamp GOLD 51A0-D484-5F19-03E5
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
// uses-cert: stamp GOLD 0A8E-20F4-187B-CFEC
Reading DiagRegistry::reading(PeripheralCheck check) const
{
    const auto index = static_cast<std::size_t>(check);
    if (index >= checks_.size() || checks_[index] == nullptr) {
        return makeReading(Outcome::NotRun, kNotRegisteredDetail);
    }
    const Reading read = checks_[index]->read();
    return read.outcome == Outcome::Passed ? judged(check, read) : read;
}

/// The clock is read after the check, so a reading is never from the future.
// uses-cert: stamp GOLD 224F-87C9-CD52-37A9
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
// uses-cert: stamp GOLD A00B-4AFD-4AC1-1258
std::optional<std::uint32_t> DiagRegistry::ageMs(PeripheralCheck check) const
{
    const auto index = static_cast<std::size_t>(check);
    if (index >= checks_.size() || checks_[index] == nullptr) {
        return std::nullopt;
    }
    const auto takenAt = checks_[index]->read().takenAtMs;
    if (!takenAt.has_value()) {
        return std::nullopt;
    }
    return clock_.nowMs() - *takenAt;
}

/// Each check is read once, so one that changes during the walk cannot be
/// seen twice with two outcomes.
// uses-cert: stamp GOLD B459-C1B3-D69C-D89B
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

// uses-cert: stamp GOLD FE59-CBC2-A013-E4E1
Registrations DiagRegistry::registrations() const noexcept
{
    return registrations_;
}

}  // namespace diag
