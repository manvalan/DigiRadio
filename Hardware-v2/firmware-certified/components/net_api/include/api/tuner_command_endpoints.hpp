// uses-cert: stamp-file GOLD 898A-1AB6-1A64-4028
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
// uses-cert: stamp GOLD 94FA-9427-8603-3B8C
class TunerTuneEndpoint final : public boot::IEndpoint {
public:
    /// Uses the ports and the gate, which must outlive the endpoint.
    // uses-cert: stamp GOLD 5D2F-B0BB-96B9-2F99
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
// uses-cert: stamp GOLD AEBF-EF7E-3055-F05A
class TunerPlayEndpoint final : public boot::IEndpoint {
public:
    /// Uses the port and the gate, which must outlive the endpoint.
    // uses-cert: stamp GOLD C239-DDCE-DFF9-8FD8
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
// uses-cert: stamp GOLD 198E-DBA1-EF12-2777
class TunerSeekEndpoint final : public ILongEndpoint {
public:
    /// Uses the port and the gate, which must outlive the endpoint.
    // uses-cert: stamp GOLD 1759-E5A0-CF9A-D305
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
