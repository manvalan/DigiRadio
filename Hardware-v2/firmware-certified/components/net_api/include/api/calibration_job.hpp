// uses-cert: stamp-file GOLD D91A-D8C7-47C5-5F2F
/// @file
/// What the routes of a calibration job serve, whatever the job.
#pragma once

#include <expected>
#include <string>
#include <string_view>

#include "api/job_failure.hpp"

namespace api {

/// A job that goes on by itself: its read and its start, as bodies.
// uses-cert: stamp GOLD 3D91-DAF3-4D58-50D3
class ICalibrationJob {
public:
    /// Lets the concrete job release its resources.
    virtual ~ICalibrationJob() = default;

    /// The answer of the read: where the job is and what it found.
    [[nodiscard]] virtual std::expected<std::string, JobFailure> read()
        const = 0;

    /// Starts the job the body asks; InvalidBody for a body it cannot
    /// read.
    [[nodiscard]] virtual std::expected<void, JobFailure> start(
        std::string_view body) = 0;
};

/// One write about a job without a body: cancel, apply, factory.
// uses-cert: stamp GOLD 6086-E222-978F-3EEC
class IJobCommand {
public:
    /// Lets the concrete command release its resources.
    virtual ~IJobCommand() = default;

    /// Does it and gives the answer.
    [[nodiscard]] virtual std::expected<std::string, JobFailure> run() = 0;
};

}  // namespace api
