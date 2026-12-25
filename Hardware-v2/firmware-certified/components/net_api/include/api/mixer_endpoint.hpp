// uses-cert: stamp-file GOLD FBDB-82CF-E7BF-35AC
/// @file
/// GET and PUT /api/audio/mixer.
#pragma once

#include "api/command_gate.hpp"
#include "api/json_builder.hpp"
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
/// meters null when they cannot be read. PUT makes all the changes, or
/// answers 409 {"error":refusal} with none made. A change that would open or
/// raise a held sound answers 409 {"error":"sound_held","reason":...,
/// "mixer":...}: what closes or lowers was made first, and "mixer" is the
/// body of GET as it then is.
// uses-cert: stamp GOLD 78F8-B76C-B1ED-0925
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
    [[nodiscard]] boot::HttpResponse refused(
        const MixerFailure& failure) const;
    [[nodiscard]] JsonBuilder shown() const;

    MixerPorts ports_;
    const ICommandGate& gate_;
};

}  // namespace api
