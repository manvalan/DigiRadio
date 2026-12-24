// uses-cert: stamp-file GOLD C3C0-35BA-C78D-3314
/// @file
/// The real endpoints of the board option and of the mixer over their fakes.
#pragma once

#include "api/esp_i2s_endpoints.hpp"
#include "api/mixer_endpoint.hpp"
#include "commands/command_dispatcher.hpp"
#include "fake_esp_i2s_setting.hpp"
#include "fake_mixer.hpp"
#include "net_shell/api_server.hpp"

namespace net_shell_test {

/// The board option endpoints over their fake.
// uses-cert: stamp GOLD 28A9-C598-C651-AE18
struct EspI2sSide {
    // uses-cert: stamp GOLD 4A23-5A05-57AE-EE82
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
    // uses-cert: stamp GOLD 5EB3-1FB8-0146-4FD3
    net_shell::EspI2sApiEndpoints all() { return {query, on, off}; }
};

/// The mixer route over its fake and the meters of the DSP side.
// uses-cert: stamp GOLD AE95-AEEF-DB32-CD10
struct MixerSide {
    /// The meters and the gate must outlive the side.
    // uses-cert: stamp GOLD BBF6-7EE9-8E51-FC6D
    MixerSide(const api::ILevelMeters& meters, const api::ICommandGate& gate)
        : endpoint({mixer, meters}, gate)
    {
    }

    /// The mixer behind the route.
    api_test::FakeMixer mixer;
    /// The route.
    api::MixerEndpoint endpoint;
};

}  // namespace net_shell_test
