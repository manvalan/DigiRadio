// uses-cert: stamp-file GOLD AF4B-C20D-B918-1231
/// @file
/// Translation of the registry readings into the views of the API.

#include "diag_api/peripheral_checks.hpp"

#include <algorithm>
#include <cstddef>
#include <string>

namespace diag {

namespace {

/// The API word for an outcome.
// uses-cert: stamp GOLD 85ED-CE2E-2DCD-68CA
api::CheckOutcome apiOutcomeOf(Outcome outcome) noexcept
{
    switch (outcome) {
    case Outcome::Passed:
        return api::CheckOutcome::MeasuredOk;
    case Outcome::Failed:
        return api::CheckOutcome::MeasuredFailed;
    case Outcome::NotRun:
        break;
    }
    return api::CheckOutcome::NotRun;
}

/// The view of one reading. The detail stops at its first NUL, or at the
/// end of the buffer when a check left it unterminated.
// uses-cert: stamp GOLD 9A0A-7CAD-040A-0E8E
api::DiagCheck viewOf(PeripheralCheck check, const Reading& reading)
{
    const auto end = std::ranges::find(reading.detail, '\0');
    return api::DiagCheck{
        .name = kPeripheralCheckNames[static_cast<std::size_t>(check)],
        .outcome = apiOutcomeOf(reading.outcome),
        .detail = std::string{reading.detail.begin(), end}};
}

}  // namespace

// uses-cert: stamp GOLD 9C24-103C-1BF3-F819
std::vector<api::DiagCheck> peripheralChecks(const DiagRegistry& registry)
{
    std::vector<api::DiagCheck> views;
    views.reserve(kExpectedChecks.size());
    for (const auto check : kExpectedChecks) {
        views.push_back(viewOf(check, registry.reading(check)));
    }
    return views;
}

}  // namespace diag
