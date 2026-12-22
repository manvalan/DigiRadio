// uses-cert: stamp-file GOLD 4CBF-1189-D7FC-DEE6
/// @file
/// The calibration routes of the tuner.
#pragma once

#include "api/command_gate.hpp"
#include "api/radio_calibration.hpp"
#include "api/long_endpoint.hpp"
#include "boot/endpoint.hpp"
#include "boot/wifi_roaming.hpp"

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

/// POST /api/tuner/xtal-calibrate, completed by the long worker. It is
/// refused with "busy" while a firmware update is being received.
// uses-cert: stamp GOLD 8C20-DC95-FC17-5A5C
class CrystalCalibrationEndpoint final : public ILongEndpoint {
public:
    /// Serves the route over the port; all three must outlive the endpoint.
    // uses-cert: stamp GOLD DDFB-DA8F-B752-89B3
    CrystalCalibrationEndpoint(IRadioCalibration& port,
                               const ICommandGate& gate,
                               const boot::IOtaState& update) noexcept
        : port_(port), gate_(gate), update_(update)
    {
    }

    /// The refusal of the method, the command, the update or the body.
    [[nodiscard]] std::optional<boot::HttpResponse> refusal(
        const boot::HttpRequest& request) const override;

    /// Applies the values and answers what is in use.
    [[nodiscard]] boot::HttpResponse complete(
        const boot::HttpRequest& request) override;

private:
    [[nodiscard]] std::expected<CrystalChange, boot::HttpResponse>
    changeOf(const boot::HttpRequest& request) const;

    IRadioCalibration& port_;
    const ICommandGate& gate_;
    const boot::IOtaState& update_;
};

}  // namespace api
