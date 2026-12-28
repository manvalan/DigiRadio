// uses-cert: stamp-file GOLD FF59-116D-D71F-2B75
/// @file
/// The curve of the DAB antenna behind the routes of the calibration jobs.
#pragma once

#include <cstdint>

#include "api/antenna_curve.hpp"
#include "api/calibration_job.hpp"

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

}  // namespace api
