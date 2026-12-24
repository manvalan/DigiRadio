// uses-cert: stamp-file GOLD 9E1E-8E81-64DA-21D1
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
// uses-cert: stamp GOLD 6DF2-5A39-A108-AC00
struct RecallPorts {
    api_test::FakeStoredAudioProfile profile;
    api_test::FakeLastStation last;
    api_test::ListenWorld listen;
};

/// The fake ports and gate under the real endpoints.
// uses-cert: stamp GOLD 7526-6B9F-DC70-FE9F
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
// uses-cert: stamp GOLD BB53-C754-EEED-0DC2
struct TunerSide {
    // uses-cert: stamp GOLD 27B9-F89D-EC33-F76C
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
// uses-cert: stamp GOLD CD7A-DD57-9887-5DE7
struct StationSide {
    // uses-cert: stamp GOLD 1FB9-33C3-651B-1175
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
// uses-cert: stamp GOLD A47E-EBD5-EDF9-FE17
struct AnalogFakes {
    commands::CommandDispatcher dispatcher;
    api_test::FakeAnalogSwitch control;
    api_test::FakeAutoStore store;
    api_test::FakeClock clock;
};

/// The real analog endpoints of net_api.
// uses-cert: stamp GOLD 88C2-42F7-F1D5-6836
struct AnalogSide {
    // uses-cert: stamp GOLD 0B30-EAA6-E256-EA25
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
// uses-cert: stamp GOLD A7E6-082A-C7DA-FBA6
struct WifiSide {
    // uses-cert: stamp GOLD 6C6B-1E05-E725-5276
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
// uses-cert: stamp GOLD AADE-4758-D15B-D257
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
// uses-cert: stamp GOLD 2873-F259-EAA9-BB85
struct SystemSide {
    // uses-cert: stamp GOLD 836E-2938-135F-AF7C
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
// uses-cert: stamp GOLD E4F9-ABC1-2BC8-3E58
struct BatterySide {
    // uses-cert: stamp GOLD C4F1-E930-077C-EB1C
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
// uses-cert: stamp GOLD E287-A866-7A9E-8A40
struct ClockSide {
    // uses-cert: stamp GOLD C437-713E-B6A9-A4C8
    explicit ClockSide(Ports& ports) : api(view, sink, uptime, ports.gate) {}

    api_test::FakeClockView view;
    api_test::FakeTimeSink sink;
    api_test::FakeClock uptime;
    api::ClockEndpoint api;
};

/// The real timer endpoints over fakes.
// uses-cert: stamp GOLD 101D-15CB-D3D1-D89A
struct TimerSide {
    // uses-cert: stamp GOLD EF76-46A5-695C-915D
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
// uses-cert: stamp GOLD 79E5-28B5-D6E7-2703
struct RadioSide {
    // uses-cert: stamp GOLD A412-1EE2-B8D8-4B1A
    explicit RadioSide(Ports& ports)
        : stationScan(scanner, ports.gate), bandScan(scanner, ports.gate)
    {
    }

    api_test::FakeRadioScan scanner;
    api::StationScanEndpoint stationScan;
    api::BandScanEndpoint bandScan;
};

/// The real follow, signal and sweep endpoints over their fake ports.
// uses-cert: stamp GOLD 19C3-E2C4-FE90-B8FE
struct MeterSide {
    // uses-cert: stamp GOLD F57B-DAFD-E95B-60A6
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
// uses-cert: stamp GOLD 378D-AC9A-52A1-B921
struct CalibrationSide {
    // uses-cert: stamp GOLD 7FB4-C6FB-ACFE-6069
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
// uses-cert: stamp GOLD E7D6-9891-9CCE-77BD
struct SoundSide {
    // uses-cert: stamp GOLD FE26-60F0-D648-D9B4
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
    // uses-cert: stamp GOLD A641-2ACC-28AC-CEC3
    net_shell::EnhancementApiEndpoints effects()
    {
        return {stereo, bass, beep, reset};
    }
};

/// The bridge and EEPROM endpoints over their fakes.
// uses-cert: stamp GOLD 725D-9BF1-C14E-1DCA
struct BridgeSide {
    // uses-cert: stamp GOLD 51B7-390E-0E5F-4734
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
// uses-cert: stamp GOLD C3F4-97A8-2D5B-243C
struct EspI2sSide {
    // uses-cert: stamp GOLD 0E7A-5053-7CEA-B6AF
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
    // uses-cert: stamp GOLD 71E6-0D8A-F733-04D2
    net_shell::EspI2sApiEndpoints all() { return {query, on, off}; }
};

/// The real DSP endpoints over their fake ports.
// uses-cert: stamp GOLD 1203-3D78-0AB8-FEAB
struct DspSide {
    // uses-cert: stamp GOLD FDAC-2CA1-60EF-A24B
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
    // uses-cert: stamp GOLD 366E-8503-EDE5-398F
    net_shell::DspApiEndpoints all(BridgeSide& bridge)
    {
        return {levels, vu, params, features,
                bridge.on, bridge.off, bridge.eeprom};
    }
};

/// The preset endpoints over their fake bank.
// uses-cert: stamp GOLD 9EC7-2774-1175-83AB
struct PresetSide {
    // uses-cert: stamp GOLD 7981-7490-0B7E-8344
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
    // uses-cert: stamp GOLD 3A45-5053-590E-24F2
    net_shell::PresetApiEndpoints all()
    {
        return {list, apply, save, erase, defaults};
    }
};

/// The sides of the sound and of the DSP.
// uses-cert: stamp GOLD 8CDB-4A0B-114E-BDB2
struct SoundSides {
    // uses-cert: stamp GOLD 84F0-AD59-8EAC-11A5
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
    // uses-cert: stamp GOLD E6A1-5B6F-ACDB-28C8
    net_shell::AudioApiEndpoints all()
    {
        return {sound.profile, sound.effects(), dsp.all(bridge),
                presets.all(), espI2s.all(), bluetooth.all()};
    }
};

/// The sides of the extended routes.
// uses-cert: stamp GOLD 9695-DF42-1013-A66B
struct ExtendedSide {
    // uses-cert: stamp GOLD 5A95-4DFA-F14B-1F97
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
// uses-cert: stamp GOLD 01A3-2523-91A3-BDBA
struct LongSide {
    net_shell_test::InlineWorker worker;
    net_shell_test::FakeDeferringApi deferring;

    // uses-cert: stamp GOLD E4E1-98DD-ADFD-BD86
    net_shell::LongApiParts parts(
        api::ILongEndpoint& wifiScan,
        const net_shell::RadioLongEndpoints& radio,
        const net_shell::BluetoothLongEndpoints& bluetooth)
    {
        return {worker, deferring, wifiScan, radio, bluetooth};
    }
};

/// Every real endpoint over its fake port.
// uses-cert: stamp GOLD 369A-B60E-D791-10EC
struct RealEndpoints {
    Ports ports;
    TunerSide tuner{ports};
    SoundSides audio{ports};
    StationSide stations{ports};
    api::DiagEndpoint diag{ports.diag, ports.gate};
    AnalogSide analog{ports};
    ExtendedSide extended{ports};

    /// The long radio endpoints the server takes.
    // uses-cert: stamp GOLD 048C-94F8-032F-1C53
    net_shell::RadioLongEndpoints radioLong()
    {
        return {tuner.seek, extended.radio.stationScan,
                extended.radio.bandScan,
                extended.calibration.measure,
                extended.calibration.apply};
    }

    /// The tuner references the server takes.
    // uses-cert: stamp GOLD BC02-F036-D266-C2E8
    net_shell::TunerApiEndpoints tunerEndpoints()
    {
        return {tuner.status, tuner.services, tuner.tune, tuner.play,
                {extended.meters.af, extended.meters.signal,
                 extended.meters.spectrum,
                 {extended.meters.slides, ports.gate},
                 extended.calibration.antenna}};
    }

    /// The references the server takes, over the given page sources.
    // uses-cert: stamp GOLD C0F3-A55A-9F74-CE87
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
