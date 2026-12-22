// uses-cert: stamp-file GOLD 4150-11A3-3A14-F28D
/// @file
/// GET /api/audio/levels and /api/dsp/vu, from the cached measures.
#pragma once

#include "api/command_gate.hpp"
#include "api/level_meters.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// The levels. A measure that is not there is 500 dsp_failed, as the legacy
/// firmware; with the analog section off 503 analog_off.
// uses-cert: stamp GOLD 982F-7E0C-D328-9119
class LevelsEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route over the port, which, with the gate, must outlive
    /// the endpoint.
    // uses-cert: stamp GOLD EA1E-00DE-8ED3-6B16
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
// uses-cert: stamp GOLD 71C4-2E51-7360-528E
class VuEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route over the port, which, with the gate, must outlive
    /// the endpoint.
    // uses-cert: stamp GOLD 5B87-6F30-6A1C-6FAA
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
