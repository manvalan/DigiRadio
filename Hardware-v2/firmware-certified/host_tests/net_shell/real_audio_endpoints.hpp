// uses-cert: stamp-file GOLD BCDD-6628-572F-D691
/// @file
/// The real sound and DSP endpoints of net_api over their fake ports.
#pragma once

#include "real_endpoint_ports.hpp"
#include "api/audio_endpoint.hpp"
#include "api/dsp_bridge_endpoint.hpp"
#include "api/dsp_eeprom_endpoint.hpp"
#include "api/dsp_features_endpoint.hpp"
#include "api/dsp_param_endpoint.hpp"
#include "api/enhancement_endpoints.hpp"
#include "api/meter_endpoints.hpp"
#include "api/preset_endpoints.hpp"
#include "bluetooth_endpoint_sides.hpp"
#include "sound_endpoint_sides.hpp"
#include "fake_dsp_features.hpp"
#include "fake_sigma_bridge.hpp"
#include "fake_dsp_params.hpp"
#include "fake_enhancement_control.hpp"
#include "fake_level_meters.hpp"
#include "fake_sound_presets.hpp"
#include "fake_u14_control.hpp"
#include "net_shell/api_server.hpp"

namespace net_shell_test {

/// The real enhancement endpoints over their fake port.
// uses-cert: stamp GOLD AB82-C77B-2628-F75D
struct SoundSide {
    // uses-cert: stamp GOLD A0D7-7C9F-A1EB-AB68
    explicit SoundSide(Ports& ports)
        : stereo(port, ports.gate, api::EnhanceKind::Stereo),
          bass(port, ports.gate, api::EnhanceKind::Bass),
          beep(port, ports.gate), reset(port, ports.gate),
          profile(ports.audio, ports.gate)
    {
    }

    api_test::FakeEnhancementControl port;
    api::EnhanceEndpoint stereo;
    api::EnhanceEndpoint bass;
    api::BeepEndpoint beep;
    api::AudioResetEndpoint reset;
    api::AudioProfileEndpoint profile;

    /// The enhancement endpoints.
    // uses-cert: stamp GOLD 4BC1-DAAF-D99B-D072
    net_shell::EnhancementApiEndpoints effects()
    {
        return {stereo, bass, beep, reset};
    }
};

/// The bridge and EEPROM endpoints over their fakes.
// uses-cert: stamp GOLD 0F23-69F4-AF31-6EE8
struct BridgeSide {
    // uses-cert: stamp GOLD 3C3D-D56A-DB04-BC39
    explicit BridgeSide(const api::ICommandGate& gate)
        : on({dispatcher, service, gate}, api::BridgeSwitch::On),
          off({dispatcher, service, gate}, api::BridgeSwitch::Off),
          eeprom(u14, gate, dispatcher)
    {
    }

    commands::CommandDispatcher dispatcher;
    api_test::FakeSigmaBridge service;
    api::DspBridgeEndpoint on;
    api::DspBridgeEndpoint off;
    api_test::FakeU14Control u14;
    api::DspEepromEndpoint eeprom;
};

/// The real DSP endpoints over their fake ports.
// uses-cert: stamp GOLD 25BB-485C-C12A-9DF2
struct DspSide {
    // uses-cert: stamp GOLD 620A-2D8F-9824-9AD7
    explicit DspSide(Ports& ports)
        : levels(meters, ports.gate), vu(meters, ports.gate),
          params(cells, ports.gate), features(settings, ports.gate)
    {
    }

    api_test::FakeLevelMeters meters;
    api::LevelsEndpoint levels;
    api::VuEndpoint vu;
    api_test::FakeDspParams cells;
    api::DspParamEndpoint params;
    api_test::FakeDspFeatures settings;
    api::DspFeaturesEndpoint features;

    /// The references the server takes.
    // uses-cert: stamp GOLD B626-2DC9-F4AC-4ED5
    net_shell::DspApiEndpoints all(BridgeSide& bridge)
    {
        return {levels, vu, params, features,
                bridge.on, bridge.off, bridge.eeprom};
    }
};

/// The preset endpoints over their fake bank.
// uses-cert: stamp GOLD 6ABD-E785-6FCD-5EFD
struct PresetSide {
    // uses-cert: stamp GOLD 9741-4ACA-0535-1522
    explicit PresetSide(Ports& ports)
        : list(bank, ports.gate), apply(bank, ports.gate),
          save(bank, ports.gate), erase(bank, ports.gate),
          defaults(bank, ports.gate)
    {
    }

    api_test::FakeSoundPresets bank;
    api::PresetListEndpoint list;
    api::PresetApplyEndpoint apply;
    api::PresetSaveEndpoint save;
    api::PresetEraseEndpoint erase;
    api::PresetDefaultsEndpoint defaults;

    /// The references the server takes.
    // uses-cert: stamp GOLD B476-CBE4-46AB-4F31
    net_shell::PresetApiEndpoints all()
    {
        return {list, apply, save, erase, defaults};
    }
};

/// The sides of the sound and of the DSP.
// uses-cert: stamp GOLD DF59-DFBC-14D6-DD3D
struct SoundSides {
    // uses-cert: stamp GOLD C051-6141-C65E-8D15
    explicit SoundSides(Ports& ports)
        : sound(ports), dsp(ports), presets(ports), bridge(ports.gate),
          espI2s(ports.gate), bluetooth(ports.gate),
          mixer(dsp.meters, ports.gate)
    {
    }

    SoundSide sound;
    DspSide dsp;
    PresetSide presets;
    BridgeSide bridge;
    EspI2sSide espI2s;
    BluetoothSide bluetooth;
    MixerSide mixer;

    /// The references the server takes.
    // uses-cert: stamp GOLD E3F5-26AF-B9A1-A8C0
    net_shell::AudioApiEndpoints all()
    {
        return {sound.profile, sound.effects(), dsp.all(bridge),
                presets.all(), espI2s.all(), bluetooth.all(),
                mixer.all()};
    }
};

}  // namespace net_shell_test
