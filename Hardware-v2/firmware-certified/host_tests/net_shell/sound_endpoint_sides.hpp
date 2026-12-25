// uses-cert: stamp-file GOLD 6BCA-A154-943E-38E9
/// @file
/// The real endpoints of the board option and of the v6 sound over their
/// fakes.
#pragma once

#include "api/esp_i2s_endpoints.hpp"
#include "api/sound_v6_endpoints.hpp"
#include "commands/command_dispatcher.hpp"
#include "fake_esp_i2s_setting.hpp"
#include "fake_equalizer.hpp"
#include "fake_outputs.hpp"
#include "fake_scene_mixer.hpp"
#include "net_shell/api_server.hpp"

namespace net_shell_test {

/// The fakes of the v6 sound ports.
// uses-cert: stamp GOLD BDAC-E29F-3DB0-7F11
struct SoundV6Fakes {
    /// Mixer and scenes.
    api_test::FakeSceneMixer mixer;
    /// Equalizer.
    api_test::FakeEqualizer equalizer;
    /// Outputs.
    api_test::FakeOutputs outputs;
};

/// The board option endpoints over their fake.
// uses-cert: stamp GOLD 9A29-38AB-EBA3-C6CA
struct EspI2sSide {
    // uses-cert: stamp GOLD 9955-315C-80FD-C14E
    explicit EspI2sSide(const api::ICommandGate& gate)
        : query(option, gate),
          on({dispatcher, option, gate}, dsp::Esp32I2s::On),
          off({dispatcher, option, gate}, dsp::Esp32I2s::Off)
    {
    }

    commands::CommandDispatcher dispatcher;
    api_test::FakeEspI2sSetting option;
    api::EspI2sQueryEndpoint query;
    api::EspI2sSwitchEndpoint on;
    api::EspI2sSwitchEndpoint off;

    /// The references the server takes.
    // uses-cert: stamp GOLD D7B2-63E2-B353-762F
    net_shell::EspI2sApiEndpoints all() { return {query, on, off}; }
};

/// The routes of mixer, equalizer and outputs over their fakes and the
/// meters of the DSP side.
// uses-cert: stamp GOLD 603E-5E2C-B78F-1AFB
struct MixerSide {
    /// The meters and the gate must outlive the side.
    // uses-cert: stamp GOLD 3354-567E-93E8-D41A
    MixerSide(const api::ILevelMeters& meters, const api::ICommandGate& gate)
        : endpoint({ports.mixer, meters}, gate),
          scenes(ports.mixer, gate),
          equalizer(ports.equalizer, gate),
          speaker(ports.outputs, dsp::MixerOutput::BtSpeaker, gate),
          toslink(ports.outputs, dsp::MixerOutput::Toslink, gate),
          esp32(ports.outputs, dsp::MixerOutput::Esp32, gate)
    {
    }

    /// The ports behind the routes.
    SoundV6Fakes ports;
    /// The mixer route.
    api::SceneMixerEndpoint endpoint;
    /// The scenes route.
    api::SceneShelfEndpoint scenes;
    /// The equalizer route.
    api::EqualizerEndpoint equalizer;
    /// The speaker's output route.
    api::OutputEndpoint speaker;
    /// The optical output route.
    api::OutputEndpoint toslink;
    /// The ESP32 output route.
    api::OutputEndpoint esp32;

    /// The references the server takes.
    // uses-cert: stamp GOLD 80ED-5DFC-1B1B-8D63
    net_shell::MixingApiEndpoints all()
    {
        return {endpoint, scenes, equalizer, speaker, toslink, esp32};
    }
};

}  // namespace net_shell_test
