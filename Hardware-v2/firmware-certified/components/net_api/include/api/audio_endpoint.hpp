// uses-cert: stamp-file GOLD CB18-40D2-48F9-6BEE
/// @file
/// The endpoint of the audio profile.
#pragma once

#include <string>

#include "api/audio_control.hpp"
#include "api/command_gate.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// GET /api/audio/profile answers the profile and changes nothing; PUT
/// applies and stores a whole one.
// uses-cert: stamp GOLD F870-A97F-F7A5-B94E
class AudioProfileEndpoint final : public boot::IEndpoint {
public:
    /// Uses the port and the gate, which must outlive the endpoint.
    // uses-cert: stamp GOLD ECFB-B535-6881-FF97
    AudioProfileEndpoint(IAudioControl &audio,
        const ICommandGate &gate) noexcept
        : audio_(audio), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest &request) override;

private:
    [[nodiscard]] boot::HttpResponse read(
        const boot::HttpRequest &request) const;
    [[nodiscard]] boot::HttpResponse write(const boot::HttpRequest &request);

    IAudioControl &audio_;
    const ICommandGate &gate_;
};

}  // namespace api
