// uses-cert: stamp-file GOLD 6F32-98DE-6D34-90DE
/// @file
/// The curve of the DAB antenna behind the routes of the calibration jobs.
#pragma once

#include <cstdint>

#include "api/antenna_curve.hpp"
#include "api/calibration_job.hpp"
#include "api/calibration_job_endpoints.hpp"

namespace api {

/// GET and POST /api/tuner/antenna-curve over the port of the curve.
// uses-cert: stamp GOLD 3D8D-9C70-9146-D4C6
class AntennaCurveJob final : public ICalibrationJob {
public:
    /// Over the port, which must outlive the job.
    // uses-cert: stamp GOLD A91A-517B-88BB-688E
    explicit AntennaCurveJob(IAntennaCurve& port) noexcept : port_(port) {}

    /// The curve and the line in use.
    [[nodiscard]] std::expected<std::string, JobFailure> read()
        const override;

    /// Starts a curve on the channels of the body.
    [[nodiscard]] std::expected<void, JobFailure> start(
        std::string_view body) override;

private:
    IAntennaCurve& port_;
};

/// The commands of the curve, one route each.
enum class CurveAction : std::uint8_t {
    /// POST /api/tuner/antenna-curve/cancel.
    Cancel,
    /// POST /api/tuner/antenna-curve/apply.
    Apply,
    /// POST /api/tuner/antenna-curve/factory.
    Factory
};

/// One command of the curve over its port.
// uses-cert: stamp GOLD A3C8-E939-415D-DB2B
class CurveCommand final : public IJobCommand {
public:
    /// The action over the port, which must outlive the command.
    // uses-cert: stamp GOLD 023B-F364-1FF0-8E82
    CurveCommand(IAntennaCurve& port, CurveAction action) noexcept
        : port_(port), action_(action)
    {
    }

    /// Cancel answers {"status":"cancelled"}; apply and factory the line in
    /// use from the next start of the chip.
    [[nodiscard]] std::expected<std::string, JobFailure> run() override;

private:
    IAntennaCurve& port_;
    CurveAction action_;
};

/// The job and the three commands of the curve over its port.
// uses-cert: stamp GOLD BB8D-C442-5D3F-E81E
struct CurveJobs {
    /// Over the port, which must outlive them.
    // uses-cert: stamp GOLD A3EF-CFFA-F4BA-8FAB
    explicit CurveJobs(IAntennaCurve& port) noexcept
        : job(port),
          cancel(port, CurveAction::Cancel),
          apply(port, CurveAction::Apply),
          factory(port, CurveAction::Factory)
    {
    }

    /// GET and POST of the curve.
    AntennaCurveJob job;
    /// The cancel.
    CurveCommand cancel;
    /// The apply of the proposal.
    CurveCommand apply;
    /// The return to the factory line.
    CurveCommand factory;
};

/// The four endpoints of the curve, as the composition builds them.
// uses-cert: stamp GOLD 0BC6-8619-23C2-068B
struct AntennaCurveEndpoints {
    /// Over the port, the gate and the update state, which must outlive
    /// the endpoints.
    // uses-cert: stamp GOLD 711B-5A81-C444-39F4
    AntennaCurveEndpoints(IAntennaCurve& port,
                          const JobRouteParts& parts) noexcept
        : jobs(port),
          job(jobs.job, parts),
          cancel(jobs.cancel, parts),
          apply(jobs.apply, parts),
          factory(jobs.factory, parts)
    {
    }

    /// What the endpoints serve.
    CurveJobs jobs;
    /// GET and POST /api/tuner/antenna-curve.
    CalibrationJobEndpoint job;
    /// POST /api/tuner/antenna-curve/cancel.
    JobCommandEndpoint cancel;
    /// POST /api/tuner/antenna-curve/apply.
    JobCommandEndpoint apply;
    /// POST /api/tuner/antenna-curve/factory.
    JobCommandEndpoint factory;
};

}  // namespace api
