// uses-cert: stamp-file GOLD FCAD-7EE4-9D4F-0B14
/// @file
/// The calibration routes of the tuner.
#pragma once

#include "api/command_gate.hpp"
#include "api/radio_calibration.hpp"
#include "api/long_endpoint.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// POST /api/tuner/calibrate-antenna.
// uses-cert: stamp GOLD 31BC-1D1C-E2CF-DC99
class AntennaCalibrationEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route over the port, which must outlive the endpoint.
    // uses-cert: stamp GOLD 2365-B31D-A553-3814
    AntennaCalibrationEndpoint(IRadioCalibration& port,
                               const ICommandGate& gate) noexcept
        : port_(port), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    IRadioCalibration& port_;
    const ICommandGate& gate_;
};

/// POST /api/tuner/xtal-measure, completed by the long worker.
// uses-cert: stamp GOLD AE4D-D5FD-1525-AA32
class CrystalMeasureEndpoint final : public ILongEndpoint {
public:
    /// Serves the route over the port, which must outlive the endpoint.
    // uses-cert: stamp GOLD 42A6-DCDF-B22B-37CA
    CrystalMeasureEndpoint(IRadioCalibration& port,
                           const ICommandGate& gate) noexcept
        : port_(port), gate_(gate)
    {
    }

    /// The refusal of the method, the command or the body.
    [[nodiscard]] std::optional<boot::HttpResponse> refusal(
        const boot::HttpRequest& request) const override;

    /// Measures and answers the proposal.
    [[nodiscard]] boot::HttpResponse complete(
        const boot::HttpRequest& request) override;

private:
    [[nodiscard]] std::expected<CrystalMeasureRequest, boot::HttpResponse>
    requestOf(const boot::HttpRequest& request) const;

    IRadioCalibration& port_;
    const ICommandGate& gate_;
};

}  // namespace api
