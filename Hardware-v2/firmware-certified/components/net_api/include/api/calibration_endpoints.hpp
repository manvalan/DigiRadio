// uses-cert: stamp-file GOLD 02A6-3B28-8F8F-9871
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
// uses-cert: stamp GOLD A120-8056-49CD-0964
class AntennaCalibrationEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route over the port, which must outlive the endpoint.
    // uses-cert: stamp GOLD C3F8-0EBB-1254-3F6C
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
// uses-cert: stamp GOLD 74A5-48FA-32C9-9E15
class CrystalMeasureEndpoint final : public ILongEndpoint {
public:
    /// Serves the route over the port, which must outlive the endpoint.
    // uses-cert: stamp GOLD B85B-174B-FB76-5A61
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
/// refused as the writes of the crystal job are: 403 forbidden while a
/// firmware update is being received, a body refused with the reasons of
/// bodyFailureOf.
// uses-cert: stamp GOLD 3E5B-BB38-1BE6-56F5
class CrystalCalibrationEndpoint final : public ILongEndpoint {
public:
    /// Serves the route over the port; all three must outlive the endpoint.
    // uses-cert: stamp GOLD F914-15AC-F490-F297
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
