// uses-cert: stamp-file GOLD F635-25E0-FA55-D42B
/// @file
/// Translation of the registry readings into the views of the API.

#include "diag_api/peripheral_checks.hpp"

#include <algorithm>
#include <cstddef>
#include <string>

namespace diag {

namespace {

/// The API word for an outcome.
// uses-cert: stamp GOLD 2A29-D825-4938-810B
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
// uses-cert: stamp GOLD 5F1A-20F4-1A67-F6F8
api::DiagCheck viewOf(PeripheralCheck check, const Reading& reading)
{
    const auto end = std::ranges::find(reading.detail, '\0');
    return api::DiagCheck{
        .name = kPeripheralCheckNames[static_cast<std::size_t>(check)],
        .outcome = apiOutcomeOf(reading.outcome),
        .detail = std::string{reading.detail.begin(), end}};
}

/// The extra view that says a registration was refused.
// uses-cert: stamp GOLD 54B4-3635-785B-B3B3
api::DiagCheck registryErrorView()
{
    return api::DiagCheck{.name = kRegistryName,
                          .outcome = api::CheckOutcome::MeasuredFailed,
                          .detail = kRegistryErrorDetail};
}

}  // namespace

// uses-cert: stamp GOLD 8577-02E2-AC10-9443
std::vector<api::DiagCheck> peripheralChecks(const DiagRegistry& registry)
{
    std::vector<api::DiagCheck> views;
    views.reserve(kExpectedChecks.size() + 1);
    for (const auto check : kExpectedChecks) {
        if (registry.expects(check)) {
            views.push_back(viewOf(check, registry.reading(check)));
        }
    }
    if (registry.registrations() == Registrations::Refused) {
        views.push_back(registryErrorView());
    }
    return views;
}

}  // namespace diag
