// uses-cert: stamp-file GOLD 18D6-9936-86A3-3FDD
/// @file
/// The tuner endpoints that only read.
#pragma once

#include "api/command_gate.hpp"
#include "api/tuner_control.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// GET /api/tuner/status: the state of the tuner. Changes nothing.
// uses-cert: stamp GOLD 7348-37F7-289F-3A83
class TunerStatusEndpoint final : public boot::IEndpoint {
public:
    /// Uses the port and the gate, which must outlive the endpoint.
    // uses-cert: stamp GOLD 0968-A69B-86F1-C08C
    TunerStatusEndpoint(const ITunerControl &tuner,
        const ICommandGate &gate) noexcept
        : tuner_(tuner), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest &request) override;

private:
    const ITunerControl &tuner_;
    const ICommandGate &gate_;
};

/// GET /api/tuner/services: the DAB programmes. Changes nothing.
// uses-cert: stamp GOLD 8CCC-5A41-91D5-72CD
class TunerServicesEndpoint final : public boot::IEndpoint {
public:
    /// Uses the port and the gate, which must outlive the endpoint.
    // uses-cert: stamp GOLD 3344-A6D5-FDA1-3703
    TunerServicesEndpoint(const ITunerControl &tuner,
        const ICommandGate &gate) noexcept
        : tuner_(tuner), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest &request) override;

private:
    const ITunerControl &tuner_;
    const ICommandGate &gate_;
};

}  // namespace api
