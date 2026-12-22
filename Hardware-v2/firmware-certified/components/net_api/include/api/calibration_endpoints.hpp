// uses-cert: stamp-file GOLD 7A12-9602-843A-29F3
/// @file
/// The calibration routes of the tuner.
#pragma once

#include "api/command_gate.hpp"
#include "api/radio_calibration.hpp"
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

}  // namespace api
