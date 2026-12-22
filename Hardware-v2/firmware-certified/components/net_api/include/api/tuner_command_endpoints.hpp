// uses-cert: stamp-file GOLD 4DA2-7E4E-6CDD-6C1F
/// @file
/// The tuner endpoints that command the radio.
#pragma once

#include <expected>
#include <optional>

#include "api/command_gate.hpp"
#include "api/long_endpoint.hpp"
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

/// POST /api/tuner/seek, a long route: seeks an FM station within
/// kSeekDeadline. No station by then is 409 tune_failed; a second long job
/// is 409 busy.
// uses-cert: stamp GOLD F37D-5268-DFCF-4361
class TunerSeekEndpoint final : public ILongEndpoint {
public:
    /// Uses the port and the gate, which must outlive the endpoint.
    // uses-cert: stamp GOLD D3F0-AC78-BB0A-4CA7
    TunerSeekEndpoint(ITunerControl &tuner,
        const ICommandGate &gate) noexcept
        : tuner_(tuner), gate_(gate)
    {
    }

    /// 404 to another method, 403 to a refused command, 400 to a refused
    /// body.
    [[nodiscard]] std::optional<boot::HttpResponse> refusal(
        const boot::HttpRequest &request) const override;

    /// Seeks and answers the frequency reached.
    [[nodiscard]] boot::HttpResponse complete(
        const boot::HttpRequest &request) override;

private:
    [[nodiscard]] std::expected<SeekDirection, boot::HttpResponse> directionOf(
        const boot::HttpRequest &request) const;

    ITunerControl &tuner_;
    const ICommandGate &gate_;
};

}  // namespace api
