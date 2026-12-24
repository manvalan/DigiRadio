// uses-cert: stamp-file GOLD 12ED-A0DF-D93E-AA22
/// @file
/// GET and PUT /api/audio/mixer.
#pragma once

#include "api/command_gate.hpp"
#include "api/level_meters.hpp"
#include "api/mixer.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// What the route reaches.
// uses-cert: stamp GOLD 7B90-908E-994A-7DD0
struct MixerPorts {
    /// The mixer.
    IMixer& mixer;
    /// The meters of the inputs.
    const ILevelMeters& meters;
};

/// GET answers the mixer and changes nothing: it always answers, with the
/// meters null when they cannot be read. PUT makes all the changes or
/// answers 409 {"error":refusal}.
// uses-cert: stamp GOLD 4086-91EB-0759-13EC
class MixerEndpoint final : public boot::IEndpoint {
public:
    /// The ports and the gate must outlive the endpoint.
    // uses-cert: stamp GOLD 3A32-3E59-2A7E-E317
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
