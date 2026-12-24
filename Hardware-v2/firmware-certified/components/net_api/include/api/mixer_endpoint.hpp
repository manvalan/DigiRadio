// uses-cert: stamp-file GOLD 3D2D-C80D-124E-026F
/// @file
/// GET and PUT /api/audio/mixer.
#pragma once

#include "api/command_gate.hpp"
#include "api/level_meters.hpp"
#include "api/mixer.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// What the route reaches.
// uses-cert: stamp GOLD 69B0-1E57-C8D7-519F
struct MixerPorts {
    /// The mixer.
    IMixer& mixer;
    /// The meters of the inputs.
    const ILevelMeters& meters;
};

/// GET answers the mixer and changes nothing: it always answers, with the
/// meters null when they cannot be read. PUT makes all the changes or
/// answers 409 {"error":refusal}.
// uses-cert: stamp GOLD C52B-1D65-C9E2-F082
class MixerEndpoint final : public boot::IEndpoint {
public:
    /// The ports and the gate must outlive the endpoint.
    // uses-cert: stamp GOLD F07B-9C82-08D6-6D71
    MixerEndpoint(const MixerPorts& ports, const ICommandGate& gate) noexcept
        : ports_(ports), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    [[nodiscard]] boot::HttpResponse read(
        const boot::HttpRequest& request) const;
    [[nodiscard]] boot::HttpResponse write(const boot::HttpRequest& request);

    MixerPorts ports_;
    const ICommandGate& gate_;
};

}  // namespace api
