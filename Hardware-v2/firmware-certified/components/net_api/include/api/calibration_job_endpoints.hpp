// uses-cert: stamp-file GOLD 1E0C-4BBE-2DD3-C97D
/// @file
/// The routes of the calibration jobs, the same shape for every job.
#pragma once

#include "api/calibration_job.hpp"
#include "api/command_gate.hpp"
#include "boot/endpoint.hpp"
#include "boot/wifi_roaming.hpp"

namespace api {

/// What a job route is served over; all must outlive the endpoint.
// uses-cert: stamp GOLD E97B-6E4E-0874-C4E2
struct JobRouteParts {
    /// Decides whether the command is admitted.
    const ICommandGate& gate;
    /// A write is refused, 403, while a firmware update is received.
    const boot::IOtaState& update;
};

/// GET reads the job with the gate of the reads (RadioRead); POST starts it
/// with the gate of the calibrations (RadioCalibrate) and answers 202.
// uses-cert: stamp GOLD 962A-ABD2-2AE7-AE51
class CalibrationJobEndpoint final : public boot::IEndpoint {
public:
    /// Serves the job, which must outlive the endpoint.
    // uses-cert: stamp GOLD B7A3-5857-8560-E749
    CalibrationJobEndpoint(ICalibrationJob& job,
                           const JobRouteParts& parts) noexcept
        : job_(job), parts_(parts)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    [[nodiscard]] boot::HttpResponse read(
        const boot::HttpRequest& request) const;
    [[nodiscard]] boot::HttpResponse start(const boot::HttpRequest& request);

    ICalibrationJob& job_;
    JobRouteParts parts_;
};

/// POST of one command about a job, with the gate of the calibrations.
// uses-cert: stamp GOLD C01B-DBA8-ED7F-0982
class JobCommandEndpoint final : public boot::IEndpoint {
public:
    /// Serves the command, which must outlive the endpoint.
    // uses-cert: stamp GOLD E2A3-A5C5-3467-2B11
    JobCommandEndpoint(IJobCommand& command,
                       const JobRouteParts& parts) noexcept
        : command_(command), parts_(parts)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    IJobCommand& command_;
    JobRouteParts parts_;
};

}  // namespace api
