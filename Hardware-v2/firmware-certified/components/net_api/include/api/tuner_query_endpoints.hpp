// uses-cert: stamp-file GOLD 727D-E8FE-FD09-81BF
/// @file
/// The tuner endpoints that only read.
#pragma once

#include "api/command_gate.hpp"
#include "api/tuner_control.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// GET /api/tuner/status: the state of the tuner. Changes nothing.
// uses-cert: stamp GOLD 1A43-78A6-6B07-D041
class TunerStatusEndpoint final : public boot::IEndpoint {
public:
    /// Uses the port and the gate, which must outlive the endpoint.
    // uses-cert: stamp GOLD 0A11-60E0-DE3E-0261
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
// uses-cert: stamp GOLD 05D8-E22B-2E2E-801D
class TunerServicesEndpoint final : public boot::IEndpoint {
public:
    /// Uses the port and the gate, which must outlive the endpoint.
    // uses-cert: stamp GOLD 00EF-5F30-F799-9823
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
