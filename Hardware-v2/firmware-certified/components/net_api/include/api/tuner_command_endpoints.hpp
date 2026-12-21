// uses-cert: stamp-file GOLD 57CF-70B8-E1D4-5B98
/// @file
/// The tuner endpoints that command the radio.
#pragma once

#include "api/command_gate.hpp"
#include "api/tuner_control.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// POST /api/tuner/tune: tunes and answers the state after it.
// uses-cert: stamp GOLD B4FC-3BEF-7B66-6EFA
class TunerTuneEndpoint final : public boot::IEndpoint {
public:
    /// Uses the port and the gate, which must outlive the endpoint.
    // uses-cert: stamp GOLD C1AC-7803-3A6C-BA03
    TunerTuneEndpoint(ITunerControl &tuner,
        const ICommandGate &gate) noexcept
        : tuner_(tuner), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest &request) override;

private:
    ITunerControl &tuner_;
    const ICommandGate &gate_;
};

/// POST /api/tuner/play: plays a DAB service.
// uses-cert: stamp GOLD F0CE-DC6F-1214-926D
class TunerPlayEndpoint final : public boot::IEndpoint {
public:
    /// Uses the port and the gate, which must outlive the endpoint.
    // uses-cert: stamp GOLD 46D0-A97D-12D7-F9DB
    TunerPlayEndpoint(ITunerControl &tuner,
        const ICommandGate &gate) noexcept
        : tuner_(tuner), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest &request) override;

private:
    ITunerControl &tuner_;
    const ICommandGate &gate_;
};

/// POST /api/tuner/seek: seeks an FM station.
// uses-cert: stamp GOLD 4B56-BB3A-422D-A2F4
class TunerSeekEndpoint final : public boot::IEndpoint {
public:
    /// Uses the port and the gate, which must outlive the endpoint.
    // uses-cert: stamp GOLD D3F0-AC78-BB0A-4CA7
    TunerSeekEndpoint(ITunerControl &tuner,
        const ICommandGate &gate) noexcept
        : tuner_(tuner), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest &request) override;

private:
    ITunerControl &tuner_;
    const ICommandGate &gate_;
};

}  // namespace api
