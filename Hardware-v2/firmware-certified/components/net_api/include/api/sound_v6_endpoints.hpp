// uses-cert: stamp-file GOLD 3BA8-8273-4C70-A81A
/// @file
/// The routes of the v6 sound: gate, body, one call of a port, answer.
#pragma once

#include "api/command_gate.hpp"
#include "api/equalizer.hpp"
#include "api/json_builder.hpp"
#include "api/level_meters.hpp"
#include "api/outputs.hpp"
#include "api/scene_mixer.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// What the v6 mixer route reads and changes.
// uses-cert: stamp GOLD E923-C886-5C67-1D4C
struct SceneMixerEndpointPorts {
    /// The mixer.
    IMixerScenes& mixer;
    /// The meters beside it.
    const ILevelMeters& meters;
};

/// GET and PUT /api/audio/mixer on the v6 program. A held sound answers 409
/// {"error":"sound_held","reason":...,"mixer":...}: what closes or lowers was
/// made, and "mixer" is the body of GET as it then is.
// uses-cert: stamp GOLD B81A-4C62-0CCF-F826
class SceneMixerEndpoint final : public boot::IEndpoint {
public:
    /// The ports and the gate must outlive the endpoint.
    // uses-cert: stamp GOLD 0F3E-59D1-E806-FBA7
    SceneMixerEndpoint(const SceneMixerEndpointPorts& ports,
                       const ICommandGate& gate) noexcept
        : ports_(ports), gate_(gate) {}

    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    [[nodiscard]] boot::HttpResponse read() const;
    [[nodiscard]] boot::HttpResponse write(const boot::HttpRequest& request);
    [[nodiscard]] boot::HttpResponse refused(SoundRefusal refusal) const;
    [[nodiscard]] JsonBuilder shown() const;

    SceneMixerEndpointPorts ports_;
    const ICommandGate& gate_;
};

/// GET, POST, PUT and DELETE /api/audio/mixer/scenes.
// uses-cert: stamp GOLD 2E63-52FF-B982-349C
class SceneShelfEndpoint final : public boot::IEndpoint {
public:
    /// Both must outlive the endpoint.
    // uses-cert: stamp GOLD 5B05-F3E3-30F5-989F
    SceneShelfEndpoint(IMixerScenes& mixer, const ICommandGate& gate) noexcept
        : mixer_(mixer), gate_(gate) {}

    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    [[nodiscard]] boot::HttpResponse recall(const boot::HttpRequest& request);
    [[nodiscard]] boot::HttpResponse save(const boot::HttpRequest& request);
    [[nodiscard]] boot::HttpResponse clear(const boot::HttpRequest& request);

    IMixerScenes& mixer_;
    const ICommandGate& gate_;
};

/// GET, PUT, POST and DELETE /api/audio/eq.
// uses-cert: stamp GOLD EA91-88A7-6355-C831
class EqualizerEndpoint final : public boot::IEndpoint {
public:
    /// Both must outlive the endpoint.
    // uses-cert: stamp GOLD 9CDB-AE27-8877-E2DB
    EqualizerEndpoint(IEqualizer& equalizer, const ICommandGate& gate) noexcept
        : equalizer_(equalizer), gate_(gate) {}

    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    [[nodiscard]] boot::HttpResponse play(const boot::HttpRequest& request);
    [[nodiscard]] boot::HttpResponse save(const boot::HttpRequest& request);
    [[nodiscard]] boot::HttpResponse clear(const boot::HttpRequest& request);

    IEqualizer& equalizer_;
    const ICommandGate& gate_;
};

/// GET and PUT /api/audio/output/<id>, one for each output.
// uses-cert: stamp GOLD D7E3-3D2D-5E01-3321
class OutputEndpoint final : public boot::IEndpoint {
public:
    /// Both must outlive the endpoint.
    // uses-cert: stamp GOLD 3D9B-2892-E9F6-1054
    OutputEndpoint(IOutputs& outputs, dsp::MixerOutput output,
                   const ICommandGate& gate) noexcept
        : outputs_(outputs), output_(output), gate_(gate) {}

    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    [[nodiscard]] boot::HttpResponse write(const boot::HttpRequest& request);

    IOutputs& outputs_;
    dsp::MixerOutput output_;
    const ICommandGate& gate_;
};

}  // namespace api
