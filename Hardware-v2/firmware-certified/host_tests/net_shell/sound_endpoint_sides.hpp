// uses-cert: stamp-file GOLD DBA0-69ED-A4C3-854F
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

/// The mixer route over its fake and the meters of the DSP side.
// uses-cert: stamp GOLD 4F23-A5AF-A41E-CEE7
struct MixerSide {
    /// The meters and the gate must outlive the side.
    // uses-cert: stamp GOLD 9E1E-F17B-C361-92B5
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
