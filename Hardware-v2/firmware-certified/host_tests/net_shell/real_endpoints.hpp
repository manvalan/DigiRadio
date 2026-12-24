// uses-cert: stamp-file GOLD 72C9-0E71-9A02-E82B
/// @file
/// Every real endpoint of net_api over its fake port, as ApiServer tests use.
#pragma once

#include "api/alarms_endpoints.hpp"
#include "api/analog_endpoints.hpp"
#include "api/audio_endpoint.hpp"
#include "api/battery_endpoint.hpp"
#include "api/battery_reading_endpoint.hpp"
#include "api/calibration_endpoints.hpp"
#include "api/clock_endpoint.hpp"
#include "api/diag_endpoint.hpp"
#include "api/dsp_bridge_endpoint.hpp"
#include "api/dsp_eeprom_endpoint.hpp"
#include "api/dsp_features_endpoint.hpp"
#include "api/dsp_param_endpoint.hpp"
#include "api/esp_i2s_endpoints.hpp"
#include "api/enhancement_endpoints.hpp"
#include "api/meter_endpoints.hpp"
#include "api/follow_endpoints.hpp"
#include "api/legacy_recovery_answer.hpp"
#include "api/power_endpoint.hpp"
#include "api/preset_endpoints.hpp"
#include "api/scan_endpoints.hpp"
#include "api/sleep_endpoint.hpp"
#include "api/spectrum_endpoint.hpp"
#include "api/station_endpoints.hpp"
#include "api/station_reset_endpoint.hpp"
#include "api/station_tune_endpoint.hpp"
#include "api/tuner_command_endpoints.hpp"
#include "api/tuner_query_endpoints.hpp"
#include "api/version_endpoint.hpp"
#include "api/wifi_endpoints.hpp"
#include "endpoint_test_support.hpp"
#include "fake_analog_ports.hpp"
#include "fake_audio_control.hpp"
#include "fake_clock_view.hpp"
#include "fake_time_sink.hpp"
#include "bluetooth_endpoint_sides.hpp"
#include "fake_battery_fitment.hpp"
#include "fake_diag_source.hpp"
#include "fake_dsp_features.hpp"
#include "fake_sigma_bridge.hpp"
#include "fake_dsp_params.hpp"
#include "fake_esp_i2s_setting.hpp"
#include "fake_enhancement_control.hpp"
#include "fake_esp_http_api.hpp"
#include "fake_follow_ports.hpp"
#include "fake_level_meters.hpp"
#include "fake_sound_presets.hpp"
#include "fake_last_station.hpp"
#include "fake_listen_start.hpp"
#include "fake_long_parts.hpp"
#include "fake_radio_calibration.hpp"
#include "fake_radio_scan.hpp"
#include "fake_running_image.hpp"
#include "fake_sleep_control.hpp"
#include "fake_slide_store.hpp"
#include "fake_u14_control.hpp"
#include "fake_spectrum.hpp"
#include "fake_standby_control.hpp"
#include "fake_station_reset.hpp"
#include "fake_station_store.hpp"
#include "fake_stored_audio_profile.hpp"
#include "fake_tuner_control.hpp"
#include "fake_wifi_ports.hpp"
#include "fake_pages.hpp"
#include "net_shell/api_server.hpp"
#include "roaming_fakes.hpp"

namespace net_shell_test {

using boot_shell_test::FakeEndpoint;

/// The ports only the listening commands use.
// uses-cert: stamp GOLD ABC1-81D4-2394-AEED
struct RecallPorts {
    api_test::FakeStoredAudioProfile profile;
    api_test::FakeLastStation last;
    api_test::ListenWorld listen;
};

/// The fake ports and gate under the real endpoints.
// uses-cert: stamp GOLD 24BF-92C1-5D76-D489
struct Ports {
    api_test::FakeTunerControl tuner;
    api_test::FakeAudioControl audio;
    api_test::FakeStationStore stations;
    api_test::FakeStationReset reset;
    api_test::FakeDiagSource diag;
    api_test::FakeCommandGate gate;
    RecallPorts recall;
};

/// The real tuner endpoints of net_api.
// uses-cert: stamp GOLD C9C4-87A0-FC85-0A0E
struct TunerSide {
    // uses-cert: stamp GOLD 9333-D721-7768-8B2B
    explicit TunerSide(Ports& ports)
        : status(ports.tuner, ports.gate),
          services(ports.tuner, ports.gate),
          tune(ports.tuner, ports.gate, ports.recall.listen.ports),
          play(ports.tuner, ports.gate, ports.recall.listen.ports),
          seek(ports.tuner, ports.gate)
    {
    }

    api::TunerStatusEndpoint status;
    api::TunerServicesEndpoint services;
    api::TunerTuneEndpoint tune;
    api::TunerPlayEndpoint play;
    api::TunerSeekEndpoint seek;
};

/// The real station endpoints of net_api.
// uses-cert: stamp GOLD 1299-B70B-C000-AC49
struct StationSide {
    // uses-cert: stamp GOLD 4C91-1E40-D69A-7B0D
    explicit StationSide(Ports& ports)
        : list(ports.stations, ports.gate),
          remove(ports.stations, ports.gate),
          reorder(ports.stations, ports.gate),
          reset(ports.reset, ports.gate),
          recaller(ports.tuner, ports.recall.profile, ports.recall.last),
          tune(ports.stations, recaller, ports.gate, ports.recall.listen.ports)
    {
    }

    api::StationsEndpoint list;
    api::StationRemoveEndpoint remove;
    api::StationReorderEndpoint reorder;
    api::StationsResetEndpoint reset;
    api::StationRecaller recaller;
    api::StationTuneEndpoint tune;
};

/// The fakes behind the analog endpoints.
// uses-cert: stamp GOLD DE54-48A4-E0B7-ECEF
struct AnalogFakes {
    commands::CommandDispatcher dispatcher;
    api_test::FakeAnalogSwitch control;
    api_test::FakeAutoStore store;
    api_test::FakeClock clock;
};

/// The real analog endpoints of net_api.
// uses-cert: stamp GOLD 3172-ACF9-4583-5015
struct AnalogSide {
    // uses-cert: stamp GOLD AD75-5709-CABC-2B6C
    explicit AnalogSide(Ports& ports)
        : power{fakes.dispatcher, fakes.control, fakes.clock, ports.gate},
          autos{fakes.dispatcher, fakes.store, ports.gate}
    {
    }

    AnalogFakes fakes;
    api::AnalogPowerPorts power;
    api::AnalogAutoPorts autos;
    api::AnalogPowerEndpoint on{power, api::AnalogSwitch::On};
    api::AnalogPowerEndpoint off{power, api::AnalogSwitch::Off};
    api::AnalogAutoEndpoint autoOn{autos, api::AnalogSwitch::On};
    api::AnalogAutoEndpoint autoOff{autos, api::AnalogSwitch::Off};
};

/// The real Wi-Fi endpoints of net_api and their fake ports.
// uses-cert: stamp GOLD 64AB-A92A-89F7-C10E
struct WifiSide {
    // uses-cert: stamp GOLD 8E83-5484-1BDB-7DFE
    explicit WifiSide(Ports& ports)
        : provision(setup, ports.gate),
          reset(setup, ports.gate),
          scan(scanner, ports.gate)
    {
    }

    api_test::FakeWifiSetup setup;
    api_test::FakeWifiScan scanner;
    api::WifiProvisionEndpoint provision;
    api::WifiResetEndpoint reset;
    api::WifiScanEndpoint scan;
};

/// The fakes the version route reads.
// uses-cert: stamp GOLD 2969-10CA-3DCF-7084
struct VersionFakes {
    api_test::FakeRunningImage image;
    api_test::FakeStationAddress station;
    api_test::FakeSafeApName safeAp;
    api_test::FakeTrialProgress trial;
    api_test::FakeSiteApprovalStatus site;
    api_test::FakeSafeNetworkStatus safeNetwork;
    api::ComposedFeatures features{api::kRouteGroups};
};

/// The real alias of the recovery over a fake recovery.
// uses-cert: stamp GOLD F027-B39F-C577-E43B
struct SystemSide {
    // uses-cert: stamp GOLD 3109-98B2-B064-4DC9
    explicit SystemSide(Ports& ports)
        : safe(recovery, ports.gate), power(standby, ports.gate),
          version({about.image, about.station, ports.gate, about.safeAp,
                   about.trial, {about.site, about.safeNetwork},
                   about.features})
    {
    }

    FakeEndpoint recovery;
    api::LegacyRecoveryAnswer safe;
    api_test::FakeStandbyControl standby;
    api::PowerEndpoint power;
    VersionFakes about;
    api::VersionEndpoint version;
};

/// The real battery endpoints over a fake declaration.
// uses-cert: stamp GOLD 12AF-C852-7302-1CFE
struct BatterySide {
    // uses-cert: stamp GOLD 8501-2484-7D71-3D6D
    explicit BatterySide(Ports& ports)
        : ports_{dispatcher, fitment, ports.gate},
          reading{{fitment, status, ports.gate}}
    {
    }

    commands::CommandDispatcher dispatcher;
    power_test::FakeBatteryFitment fitment;
    api::BatteryPorts ports_;
    api::BatteryFittedEndpoint yes{ports_, power::BatteryFitted::Yes};
    api::BatteryFittedEndpoint no{ports_, power::BatteryFitted::No};
    power::PowerStatusCell status;
    api::BatteryReadingEndpoint reading;
};

/// The real clock endpoint over its fake view and sink.
// uses-cert: stamp GOLD D100-243D-E32A-E478
struct ClockSide {
    // uses-cert: stamp GOLD 4107-B24C-FD05-F101
    explicit ClockSide(Ports& ports) : api(view, sink, uptime, ports.gate) {}

    api_test::FakeClockView view;
    api_test::FakeTimeSink sink;
    api_test::FakeClock uptime;
    api::ClockEndpoint api;
};

/// The real timer endpoints over fakes.
// uses-cert: stamp GOLD 9C05-7C4B-54D8-FD25
struct TimerSide {
    // uses-cert: stamp GOLD 845B-40F5-163C-44A4
    explicit TimerSide(Ports& ports)
        : sleepTimer(sleep, ports.gate), clock(ports),
          alarms(clock.view, clock.uptime, ports.gate),
          alarmRefusal(ports.gate)
    {
    }

    api_test::FakeSleepMailbox sleep;
    api::SleepTimerEndpoint sleepTimer;
    ClockSide clock;
    api::AlarmsPlaceholderEndpoint alarms;
    api::AlarmsRefusalEndpoint alarmRefusal;
};

/// The real scan endpoints over their fake port.
// uses-cert: stamp GOLD 9B49-F531-1CF9-911A
struct RadioSide {
    // uses-cert: stamp GOLD 3AA1-042C-8F32-72F4
    explicit RadioSide(Ports& ports)
        : stationScan(scanner, ports.gate), bandScan(scanner, ports.gate)
    {
    }

    api_test::FakeRadioScan scanner;
    api::StationScanEndpoint stationScan;
    api::BandScanEndpoint bandScan;
};

/// The real follow, signal and sweep endpoints over their fake ports.
// uses-cert: stamp GOLD 4442-2C3B-20E9-5C60
struct MeterSide {
    // uses-cert: stamp GOLD 5706-BD88-9320-A3ED
    explicit MeterSide(Ports& ports)
        : af(follow, ports.gate), signal(meter, ports.gate),
          spectrum(sweeper, ports.gate)
    {
    }

    api_test::FakeAfFollow follow;
    api_test::FakeSignalMeter meter;
    api_test::FakeSpectrum sweeper;
    net_shell_test::FakeSlideStore slides;
    api::AfFollowEndpoint af;
    api::SignalEndpoint signal;
    api::SpectrumEndpoint spectrum;
};

/// The real calibration endpoints over their fake port.
// uses-cert: stamp GOLD 6EFC-E905-65A5-3662
struct CalibrationSide {
    // uses-cert: stamp GOLD 194B-28EA-9A1D-6A4B
    explicit CalibrationSide(Ports& ports)
        : antenna(port, ports.gate), measure(port, ports.gate),
          apply(port, ports.gate, update)
    {
    }

    api_test::FakeRadioCalibration port;
    api::AntennaCalibrationEndpoint antenna;
    api::CrystalMeasureEndpoint measure;
    roam_test::FakeOta update;
    api::CrystalCalibrationEndpoint apply;
};

/// The real enhancement endpoints over their fake port.
// uses-cert: stamp GOLD 5BB9-AB3A-32A8-CA42
struct SoundSide {
    // uses-cert: stamp GOLD DA68-C989-9170-8ACB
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
    // uses-cert: stamp GOLD 7A6C-C6FE-57FD-5CF2
    net_shell::EnhancementApiEndpoints effects()
    {
        return {stereo, bass, beep, reset};
    }
};

/// The bridge and EEPROM endpoints over their fakes.
// uses-cert: stamp GOLD 556F-EA2D-486F-68CE
struct BridgeSide {
    // uses-cert: stamp GOLD CA30-412D-B800-67FC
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

/// The board option endpoints over their fake.
// uses-cert: stamp GOLD 09D3-15E0-5EB1-7426
struct EspI2sSide {
    // uses-cert: stamp GOLD 31B7-DE69-A00A-10E2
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
    // uses-cert: stamp GOLD 390B-090A-9EE2-1A38
    net_shell::EspI2sApiEndpoints all() { return {query, on, off}; }
};

/// The real DSP endpoints over their fake ports.
// uses-cert: stamp GOLD 320D-FFB0-D053-50DC
struct DspSide {
    // uses-cert: stamp GOLD BA3D-FB62-BD99-BD81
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
    // uses-cert: stamp GOLD 9E72-E3F9-BE35-39FB
    net_shell::DspApiEndpoints all(BridgeSide& bridge)
    {
        return {levels, vu, params, features,
                bridge.on, bridge.off, bridge.eeprom};
    }
};

/// The preset endpoints over their fake bank.
// uses-cert: stamp GOLD E7FB-6D3B-56D1-D20B
struct PresetSide {
    // uses-cert: stamp GOLD 53CF-A6BB-40A4-51C0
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
    // uses-cert: stamp GOLD E08B-DA66-566C-8C70
    net_shell::PresetApiEndpoints all()
    {
        return {list, apply, save, erase, defaults};
    }
};

/// The sides of the sound and of the DSP.
// uses-cert: stamp GOLD 33E3-4A5F-1482-3922
struct SoundSides {
    // uses-cert: stamp GOLD 6120-9EFC-D3D5-17D4
    explicit SoundSides(Ports& ports)
        : sound(ports), dsp(ports), presets(ports), bridge(ports.gate),
          espI2s(ports.gate), bluetooth(ports.gate)
    {
    }

    SoundSide sound;
    DspSide dsp;
    PresetSide presets;
    BridgeSide bridge;
    EspI2sSide espI2s;
    BluetoothSide bluetooth;

    /// The references the server takes.
    // uses-cert: stamp GOLD EAEE-C51B-CBA1-B329
    net_shell::AudioApiEndpoints all()
    {
        return {sound.profile, sound.effects(), dsp.all(bridge),
                presets.all(), espI2s.all(), bluetooth.all()};
    }
};

/// The sides of the extended routes.
// uses-cert: stamp GOLD 4BEF-4BE5-92E6-A955
struct ExtendedSide {
    // uses-cert: stamp GOLD 12CF-AE51-6EE8-C890
    explicit ExtendedSide(Ports& ports)
        : wifi(ports), system(ports), battery(ports), timer(ports),
          radio(ports), meters(ports), calibration(ports)
    {
    }

    WifiSide wifi;
    SystemSide system;
    BatterySide battery;
    TimerSide timer;
    RadioSide radio;
    MeterSide meters;
    CalibrationSide calibration;
};

/// The worker and the holding seam behind the long routes.
// uses-cert: stamp GOLD 7620-B09A-4C05-10EB
struct LongSide {
    net_shell_test::InlineWorker worker;
    net_shell_test::FakeDeferringApi deferring;

    // uses-cert: stamp GOLD F42C-2897-0BBA-D593
    net_shell::LongApiParts parts(
        api::ILongEndpoint& wifiScan,
        const net_shell::RadioLongEndpoints& radio,
        const net_shell::BluetoothLongEndpoints& bluetooth)
    {
        return {worker, deferring, wifiScan, radio, bluetooth};
    }
};

/// Every real endpoint over its fake port.
// uses-cert: stamp GOLD 5F6F-A9B6-90CA-CF7E
struct RealEndpoints {
    Ports ports;
    TunerSide tuner{ports};
    SoundSides audio{ports};
    StationSide stations{ports};
    api::DiagEndpoint diag{ports.diag, ports.gate};
    AnalogSide analog{ports};
    ExtendedSide extended{ports};

    /// The long radio endpoints the server takes.
    // uses-cert: stamp GOLD 7B2D-1584-D160-0140
    net_shell::RadioLongEndpoints radioLong()
    {
        return {tuner.seek, extended.radio.stationScan,
                extended.radio.bandScan,
                extended.calibration.measure,
                extended.calibration.apply};
    }

    /// The tuner references the server takes.
    // uses-cert: stamp GOLD 25CF-391F-1A61-0AC2
    net_shell::TunerApiEndpoints tunerEndpoints()
    {
        return {tuner.status, tuner.services, tuner.tune, tuner.play,
                {extended.meters.af, extended.meters.signal,
                 extended.meters.spectrum,
                 {extended.meters.slides, ports.gate},
                 extended.calibration.antenna}};
    }

    /// The references the server takes, over the given page sources.
    // uses-cert: stamp GOLD DAAF-CADA-7412-2CC3
    net_shell::ApiEndpoints all(
        const net_shell::PageContents& pages = fakePages())
    {
        return {tunerEndpoints(),
                audio.all(),
                {stations.list, stations.remove, stations.reorder,
                 stations.reset, stations.tune},
                diag,
                {analog.on, analog.off, analog.autoOn,
                 analog.autoOff},
                {extended.wifi.provision, extended.wifi.reset,
                 extended.system.safe, extended.system.power,
                 {extended.battery.yes, extended.battery.no,
                  extended.battery.reading},
                 extended.system.version,
                 pages},
                {extended.timer.sleepTimer, extended.timer.alarms,
                 extended.timer.alarmRefusal, extended.timer.clock.api}};
    }
};

}  // namespace net_shell_test
