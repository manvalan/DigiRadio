// uses-cert: stamp-file GOLD 1700-8BD5-FFF4-EAA1
/// @file
/// The tuner endpoints that command the radio.
#pragma once

#include <expected>
#include <optional>

#include "api/command_gate.hpp"
#include "api/listen_answers.hpp"
#include "api/long_endpoint.hpp"
#include "api/tuner_control.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// POST /api/tuner/tune: tunes and answers the state after it. With the
/// analog side off it powers it on instead and answers 202 starting: the
/// radio then resumes the frequency or the ensemble asked for.
// uses-cert: stamp GOLD 4288-CB80-FA54-6A62
class TunerTuneEndpoint final : public boot::IEndpoint {
public:
    /// Uses the ports and the gate, which must outlive the endpoint.
    // uses-cert: stamp GOLD 6ED4-D28D-D9BB-D2FD
    TunerTuneEndpoint(ITunerControl &tuner, const ICommandGate &gate,
        const ListenPorts &listen) noexcept
        : tuner_(tuner), gate_(gate), listen_(listen)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest &request) override;

private:
    [[nodiscard]] boot::HttpResponse tuneTo(const TuneRequest &tune);

    ITunerControl &tuner_;
    const ICommandGate &gate_;
    ListenPorts listen_;
};

/// POST /api/tuner/play: plays a DAB service. With the analog side off it
/// powers it on instead and answers 202 starting: the radio then resumes
/// the last station.
// uses-cert: stamp GOLD B9D9-E6FF-1D8E-106D
class TunerPlayEndpoint final : public boot::IEndpoint {
public:
    /// Uses the port and the gate, which must outlive the endpoint.
    // uses-cert: stamp GOLD 50B9-AD1B-9E4D-22D3
    TunerPlayEndpoint(ITunerControl &tuner, const ICommandGate &gate,
        const ListenPorts &listen) noexcept
        : tuner_(tuner), gate_(gate), listen_(listen)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest &request) override;

private:
    [[nodiscard]] boot::HttpResponse playOn(const PlayRequest &play);

    ITunerControl &tuner_;
    const ICommandGate &gate_;
    ListenPorts listen_;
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
