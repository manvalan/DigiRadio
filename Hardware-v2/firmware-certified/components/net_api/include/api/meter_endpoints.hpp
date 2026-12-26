// uses-cert: stamp-file GOLD E809-5978-F436-795E
/// @file
/// GET /api/audio/levels and /api/dsp/vu, from the cached measures.
#pragma once

#include "api/command_gate.hpp"
#include "api/level_meters.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// The levels. A measure not taken yet is 503 warming, one that cannot be
/// had 500 dsp_failed, as the legacy firmware; with the analog section off
/// 503 analog_off.
// uses-cert: stamp GOLD 0DB8-BB67-0546-B1A9
class LevelsEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route over the port, which, with the gate, must outlive
    /// the endpoint.
    // uses-cert: stamp GOLD C19C-5128-DC45-0ABD
    LevelsEndpoint(const ILevelMeters& port,
                   const ICommandGate& gate) noexcept
        : port_(port), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    const ILevelMeters& port_;
    const ICommandGate& gate_;
};

/// The meters and the analyser. A DSP that cannot be read is 200
/// {"error":"dsp_unavailable"}, as the legacy firmware; with the analog
/// section off 503 analog_off.
// uses-cert: stamp GOLD 4B59-EC39-1E70-E6FD
class VuEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route over the port, which, with the gate, must outlive
    /// the endpoint.
    // uses-cert: stamp GOLD 7EC9-BCE4-ED83-B617
    VuEndpoint(const ILevelMeters& port, const ICommandGate& gate) noexcept
        : port_(port), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    const ILevelMeters& port_;
    const ICommandGate& gate_;
};

}  // namespace api
