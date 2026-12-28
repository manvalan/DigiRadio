// uses-cert: stamp-file GOLD CA1F-D746-BCA2-C5A3
/// @file
/// The crystal job behind the routes of the calibration jobs.
#pragma once

#include <cstdint>

#include "api/calibration_job.hpp"
#include "api/calibration_job_endpoints.hpp"
#include "api/crystal_job.hpp"

namespace api {

/// GET and POST /api/tuner/xtal-job over the port of the crystal job.
// uses-cert: stamp GOLD 1B3B-AD53-EC95-B60C
class CrystalJobRoute final : public ICalibrationJob {
public:
    /// Over the port, which must outlive the route.
    // uses-cert: stamp GOLD 2075-5E80-FD1D-DCDB
    explicit CrystalJobRoute(ICrystalJob& port) noexcept : port_(port) {}

    /// The job and the values in use.
    [[nodiscard]] std::expected<std::string, JobFailure> read()
        const override;

    /// Starts a job on the stations of the body.
    [[nodiscard]] std::expected<void, JobFailure> start(
        std::string_view body) override;

private:
    ICrystalJob& port_;
};

/// The commands of the crystal job, one route each.
enum class CrystalAction : std::uint8_t {
    /// POST /api/tuner/xtal-job/cancel.
    Cancel,
    /// POST /api/tuner/xtal-job/factory.
    Factory
};

/// One command of the crystal job over its port.
// uses-cert: stamp GOLD 096E-300C-4EB2-9C17
class CrystalCommand final : public IJobCommand {
public:
    /// The action over the port, which must outlive the command.
    // uses-cert: stamp GOLD D5B8-4D90-3A40-BA5A
    CrystalCommand(ICrystalJob& port, CrystalAction action) noexcept
        : port_(port), action_(action)
    {
    }

    /// Cancel answers {"status":"cancelled"}; factory the values in use
    /// from the next start of the chip.
    [[nodiscard]] std::expected<std::string, JobFailure> run() override;

private:
    ICrystalJob& port_;
    CrystalAction action_;
};

/// The route and the two commands of the crystal job over its port.
// uses-cert: stamp GOLD 7C0E-B60F-1AF9-61E5
struct CrystalJobs {
    /// Over the port, which must outlive them.
    // uses-cert: stamp GOLD 0A5F-F68E-66F9-523F
    explicit CrystalJobs(ICrystalJob& port) noexcept
        : job(port),
          cancel(port, CrystalAction::Cancel),
          factory(port, CrystalAction::Factory)
    {
    }

    /// GET and POST of the job.
    CrystalJobRoute job;
    /// The cancel.
    CrystalCommand cancel;
    /// The erase of the NVS record.
    CrystalCommand factory;
};

/// The three endpoints of the crystal job, as the composition builds them.
// uses-cert: stamp GOLD 5409-2C82-3A10-B798
struct CrystalJobEndpoints {
    /// Over the port, the gate and the update state, which must outlive
    /// the endpoints.
    // uses-cert: stamp GOLD CB0A-32B3-86A1-0BE7
    CrystalJobEndpoints(ICrystalJob& port,
                        const JobRouteParts& parts) noexcept
        : jobs(port),
          job(jobs.job, parts),
          cancel(jobs.cancel, parts),
          factory(jobs.factory, parts)
    {
    }

    /// What the endpoints serve.
    CrystalJobs jobs;
    /// GET and POST /api/tuner/xtal-job.
    CalibrationJobEndpoint job;
    /// POST /api/tuner/xtal-job/cancel.
    JobCommandEndpoint cancel;
    /// POST /api/tuner/xtal-job/factory.
    JobCommandEndpoint factory;
};

}  // namespace api
