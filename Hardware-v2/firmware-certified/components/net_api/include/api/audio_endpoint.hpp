// uses-cert: stamp-file GOLD 823A-0960-70F3-7CD6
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
// uses-cert: stamp GOLD F950-287B-8A28-3CC3
class AudioProfileEndpoint final : public boot::IEndpoint {
public:
    /// Uses the port and the gate, which must outlive the endpoint.
    // uses-cert: stamp GOLD 7F16-78D9-3AD9-24BF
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
