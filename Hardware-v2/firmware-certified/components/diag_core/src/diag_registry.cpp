// uses-cert: stamp-file GOLD AB2B-E3B6-B2E4-9E0B
/// @file
/// Registration and reading of the peripheral checks.

#include "diag/diag_registry.hpp"

#include <cstddef>
#include <expected>

namespace diag {

/// A refused registration keeps the checks as they were and is remembered.
// uses-cert: stamp GOLD 85EE-D345-40B6-5601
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

// uses-cert: stamp GOLD 3014-5678-49F3-0E51
bool DiagRegistry::expects(PeripheralCheck check) const noexcept
{
    return expected_.contains(check);
}

// uses-cert: stamp GOLD 44F3-2102-C87B-CD02
std::uint32_t DiagRegistry::nowMs() const
{
    return static_cast<std::uint32_t>(clock_.now().fromOrigin().value());
}

/// An id outside the list is not expected, so it has no source either.
// uses-cert: stamp GOLD 4F6C-9B48-73C3-EBA4
const IDiagCheck* DiagRegistry::sourceOf(PeripheralCheck check) const noexcept
{
    const auto index = static_cast<std::size_t>(check);
    return expects(check) ? checks_[index] : nullptr;
}

// uses-cert: stamp GOLD E635-8463-B9F9-98BC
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
// uses-cert: stamp GOLD 8A9C-7843-BE7C-9671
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
// uses-cert: stamp GOLD F75C-B769-F0DD-BD70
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
// uses-cert: stamp GOLD BB76-321D-0E17-C7C2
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

// uses-cert: stamp GOLD 04F2-FFEA-2E0A-E001
Registrations DiagRegistry::registrations() const noexcept
{
    return registrations_;
}

}  // namespace diag
