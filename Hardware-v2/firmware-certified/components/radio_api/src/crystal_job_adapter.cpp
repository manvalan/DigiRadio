// uses-cert: stamp-file GOLD E40B-0453-54C5-4D22
/// @file
/// The crystal job port over the queue of the radio task.

#include "radio_api/crystal_job_adapter.hpp"

#include <variant>

#include "radio_api/crystal_job_view_map.hpp"
#include "radio_api/curve_view_map.hpp"
#include "radio_api/scan_limit_constants.hpp"

namespace radio_api {

namespace {

/// Whether the last report is a crystal job under way.
// uses-cert: stamp GOLD 0726-0A4E-8E5B-3822
bool crystalRuns(const radio::ScanReport& report) noexcept
{
    return report.kind == radio::ScanKind::Crystal &&
           report.state == radio::ScanState::Running;
}

/// Why the radio task did not erase the record.
// uses-cert: stamp GOLD 48AE-2FD0-F5AB-33F1
api::JobFailure forgetFailureOf(radio::XtalError error) noexcept
{
    switch (error) {
        case radio::XtalError::Listening:
            return api::JobFailure::Busy;
        case radio::XtalError::SaveFailed:
            return api::JobFailure::StoreFailed;
        case radio::XtalError::AnalogOff:
            // The audio off: the person can act on it (Verifica 1, PR 368).
            return api::JobFailure::AnalogOff;
        default:
            return api::JobFailure::Rejected;
    }
}

/// The failure of a queue that gave no answer.
// uses-cert: stamp GOLD 2D00-A163-71BF-5CC9
api::JobFailure queueFailureOf(QueueFailure failure) noexcept
{
    return failure == QueueFailure::Timeout ? api::JobFailure::Timeout
                                            : api::JobFailure::Unavailable;
}

}  // namespace

std::expected<api::CrystalJobView, api::JobFailure>
// uses-cert: stamp GOLD E427-5FC4-73FF-7D7C
CrystalJobAdapter::snapshot() const
{
    return crystalJobViewOf(ports_.scans.source().report(),
                            ports_.findings.findings(),
                            ports_.settings.current());
}

// uses-cert: stamp GOLD AB64-E8F3-085E-3BE0
std::expected<void, api::JobFailure> CrystalJobAdapter::start(
    const api::CrystalJobRequest& request)
{
    if (!ports_.analog.analogOn()) {
        return std::unexpected(api::JobFailure::AnalogOff);
    }
    return crystalRequestOf(request).and_then(
        [this](const radio::CrystalJobRequest& asked) {
            return ports_.scans
                .launch({.kind = radio::ScanKind::Crystal,
                         .band = radio::Band::Fm,
                         .budget = kCrystalJobLimits.budget,
                         .targets = {.crystal = asked}},
                        kCrystalJobLimits.route)
                .transform_error(jobFailureOf);
        });
}

// uses-cert: stamp GOLD E6B9-DCA6-87BC-757E
std::expected<void, api::JobFailure> CrystalJobAdapter::cancel()
{
    if (!crystalRuns(ports_.scans.source().report())) {
        return {};
    }
    return ports_.scans.cancel(kCrystalJobLimits.route)
        .transform_error(jobFailureOf);
}

std::expected<api::CrystalInUseView, api::JobFailure>
// uses-cert: stamp GOLD 0385-3393-0152-7300
CrystalJobAdapter::factory()
{
    const core::Instant<core::ms> deadline =
        ports_.clock.now() + kCrystalJobLimits.route;
    const auto answer = ports_.queue.submit(
        radio::command::Calibration{radio::command::ForgetCrystal{}},
        deadline);
    if (!answer) {
        return std::unexpected(queueFailureOf(answer.error()));
    }
    if (!answer->calibration) {
        return std::unexpected(api::JobFailure::Unavailable);
    }
    return answer->calibration->transform_error(forgetFailureOf)
        .transform([](const auto& outcome) {
            return crystalInUseOf(std::get<radio::ResolvedCrystal>(outcome));
        });
}

}  // namespace radio_api
