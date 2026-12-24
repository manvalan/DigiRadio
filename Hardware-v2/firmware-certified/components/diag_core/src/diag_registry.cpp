// uses-cert: stamp-file GOLD E90E-3410-FB0D-27B4
/// @file
/// Registration and reading of the peripheral checks.

#include "diag/diag_registry.hpp"

#include <algorithm>
#include <cstddef>
#include <expected>

namespace diag {

/// A refused registration keeps the checks as they were and is remembered.
// uses-cert: stamp GOLD 6359-AEFE-3B37-6219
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

// uses-cert: stamp GOLD 4226-DFA0-0CB2-2780
bool DiagRegistry::expects(PeripheralCheck check) const noexcept
{
    return expected_.contains(check);
}

// uses-cert: stamp GOLD 0A57-116C-BE05-3225
std::uint32_t DiagRegistry::nowMs() const
{
    return static_cast<std::uint32_t>(clock_.now().fromOrigin().value());
}

/// An id outside the list is not expected, so it has no source either.
// uses-cert: stamp GOLD 9D19-C69A-B6C0-0956
const IDiagCheck* DiagRegistry::sourceOf(PeripheralCheck check) const noexcept
{
    const auto index = static_cast<std::size_t>(check);
    return expects(check) ? checks_[index] : nullptr;
}

// uses-cert: stamp GOLD 04D9-6062-7042-B484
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
// uses-cert: stamp GOLD 501D-DA83-03D0-F4F7
Reading DiagRegistry::judged(PeripheralCheck check, const Reading& pass) const
{
    if (!pass.takenAtMs.has_value()) {
        return makeReading(Outcome::NotRun, kNoTimeDetail);
    }
    const std::uint32_t age = nowMs() - *pass.takenAtMs;
    const auto limit = kPeripheralMaxAgesMs[static_cast<std::size_t>(check)];
    if (limit.has_value() && age > *limit) {
        return makeReading(Outcome::NotRun, kStaleDetail, pass.takenAtMs);
    }
    return pass;
}

/// The subtraction is unsigned, so it holds across a wrap of the clock.
// uses-cert: stamp GOLD 5CB9-4C21-F1BA-F7A0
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
    return nowMs() - *takenAt;
}

/// Each check is read once, so one that changes during the walk cannot be
/// seen twice with two outcomes.
// uses-cert: stamp GOLD 8D8F-176B-602E-264B
Outcome DiagRegistry::summary() const
{
    if (registrations_ == Registrations::Refused) {
        return Outcome::Failed;
    }
    Outcome total = Outcome::Passed;
    for (const auto check : kExpectedChecks) {
        if (!expected_.blocksConfirm(check)) {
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

// uses-cert: stamp GOLD 8C86-8E2C-EB22-2DF5
Registrations DiagRegistry::registrations() const noexcept
{
    return registrations_;
}

/// A check nothing registered is a part the image left out, not a broken
/// part: waiting cannot fix it.
// uses-cert: stamp GOLD 07F8-5C62-B8A7-7565
Coverage DiagRegistry::coverage() const noexcept
{
    const bool missing =
        std::ranges::any_of(kExpectedChecks, [this](PeripheralCheck check) {
            return expected_.blocksConfirm(check)
                   && sourceOf(check) == nullptr;
        });
    return missing ? Coverage::Missing : Coverage::Complete;
}

}  // namespace diag
