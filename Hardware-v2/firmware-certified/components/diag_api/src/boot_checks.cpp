// uses-cert: stamp-file GOLD 9AFF-9E2E-6D1D-EADD
/// @file
/// Translation of the boot self-test report into the views of the API.

#include "diag_api/boot_checks.hpp"

#include <cstddef>

#include "diag/diag_checks.hpp"

namespace diag {

namespace {

/// The API word for a result of the boot self-test.
// uses-cert: stamp GOLD 9F67-43D5-D970-4A58
api::CheckOutcome apiResultOf(boot::CheckResult result) noexcept
{
    switch (result) {
    case boot::CheckResult::Passed:
        return api::CheckOutcome::MeasuredOk;
    case boot::CheckResult::Failed:
        return api::CheckOutcome::MeasuredFailed;
    case boot::CheckResult::NotRun:
        break;
    }
    return api::CheckOutcome::NotRun;
}

}  // namespace

// uses-cert: stamp GOLD BACE-E8F7-AEDE-FAC8
std::vector<api::DiagCheck> bootChecks(const boot::SelfTestReport& report)
{
    std::vector<api::DiagCheck> views;
    views.reserve(kBootCheckNames.size());
    for (std::size_t at = 0; at < kBootCheckNames.size(); ++at) {
        const auto check = static_cast<boot::CheckId>(at);
        views.push_back(api::DiagCheck{
            .name = kBootCheckNames[at],
            .outcome = apiResultOf(report.result(check)),
            .detail = {}});
    }
    return views;
}

}  // namespace diag
