// uses-cert: stamp-file GOLD 0220-C613-D076-910C
/// @file
/// Every real endpoint of net_api over its fake port, as the ApiServer tests
/// compose them.
#pragma once

#include "api/alarms_endpoints.hpp"
#include "api/analog_endpoints.hpp"
#include "api/audio_endpoint.hpp"
#include "api/battery_endpoint.hpp"
#include "api/clock_endpoint.hpp"
#include "api/diag_endpoint.hpp"
#include "api/follow_endpoints.hpp"
#include "api/legacy_recovery_answer.hpp"
#include "api/power_endpoint.hpp"
#include "api/scan_endpoints.hpp"
#include "api/sleep_endpoint.hpp"
#include "api/station_endpoints.hpp"
#include "api/station_reset_endpoint.hpp"
#include "api/station_tune_endpoint.hpp"
#include "api/tuner_command_endpoints.hpp"
#include "api/tuner_query_endpoints.hpp"
#include "api/wifi_endpoints.hpp"
#include "endpoint_test_support.hpp"
#include "fake_analog_ports.hpp"
#include "fake_audio_control.hpp"
#include "fake_clock_view.hpp"
#include "fake_time_sink.hpp"
#include "fake_battery_fitment.hpp"
#include "fake_diag_source.hpp"
#include "fake_esp_http_api.hpp"
#include "fake_follow_ports.hpp"
#include "fake_last_station.hpp"
#include "fake_long_parts.hpp"
#include "fake_radio_scan.hpp"
#include "fake_sleep_control.hpp"
#include "fake_standby_control.hpp"
#include "fake_station_reset.hpp"
#include "fake_station_store.hpp"
#include "fake_stored_audio_profile.hpp"
#include "fake_tuner_control.hpp"
#include "fake_wifi_ports.hpp"
#include "net_shell/api_server.hpp"

namespace net_shell_test {

using boot_shell_test::FakeEndpoint;

/// The two ports only the station recall uses.
// uses-cert: stamp GOLD 3015-E2FB-31D5-E9BF
struct RecallPorts {
    api_test::FakeStoredAudioProfile profile;
    api_test::FakeLastStation last;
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
// uses-cert: stamp GOLD 0A13-3DA7-8707-0172
struct TunerSide {
    // uses-cert: stamp GOLD E5AD-7849-0E07-5601
    explicit TunerSide(Ports& ports)
        : status(ports.tuner, ports.gate),
          services(ports.tuner, ports.gate),
          tune(ports.tuner, ports.gate),
          play(ports.tuner, ports.gate),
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
// uses-cert: stamp GOLD B1E0-D86E-838C-D881
struct StationSide {
    // uses-cert: stamp GOLD 8ACF-F07E-9D7F-0DC0
    explicit StationSide(Ports& ports)
        : list(ports.stations, ports.gate),
          remove(ports.stations, ports.gate),
          reorder(ports.stations, ports.gate),
          reset(ports.reset, ports.gate),
          recaller(ports.tuner, ports.recall.profile, ports.recall.last),
          tune(ports.stations, recaller, ports.gate)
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
// uses-cert: stamp GOLD ABEA-0B03-03E9-2FCB
struct WifiSide {
    // uses-cert: stamp GOLD B8F6-6834-136B-6DDC
    explicit WifiSide(Ports& ports)
        : provision(setup, restart, ports.gate),
          reset(setup, restart, ports.gate),
          scan(scanner, ports.gate)
    {
    }

    api_test::FakeWifiSetup setup;
    api_test::FakeWifiScan scanner;
    api_test::FakeRestartScheduler restart;
    api::WifiProvisionEndpoint provision;
    api::WifiResetEndpoint reset;
    api::WifiScanEndpoint scan;
};

/// The real alias of the recovery over a fake recovery.
// uses-cert: stamp GOLD F6E7-86E7-C3BD-04BB
struct SystemSide {
    // uses-cert: stamp GOLD BF5C-DFD0-FBDF-2C54
    explicit SystemSide(Ports& ports)
        : safe(recovery, ports.gate), power(standby, ports.gate)
    {
    }

    FakeEndpoint recovery;
    api::LegacyRecoveryAnswer safe;
    api_test::FakeStandbyControl standby;
    api::PowerEndpoint power;
};

/// The real battery endpoints over a fake declaration.
// uses-cert: stamp GOLD 2048-58A7-7680-1053
struct BatterySide {
    // uses-cert: stamp GOLD A587-DCBD-0AC2-F896
    explicit BatterySide(Ports& ports) : ports_{dispatcher, fitment,
                                                ports.gate}
    {
    }

    commands::CommandDispatcher dispatcher;
    power_test::FakeBatteryFitment fitment;
    api::BatteryPorts ports_;
    api::BatteryFittedEndpoint yes{ports_, power::BatteryFitted::Yes};
    api::BatteryFittedEndpoint no{ports_, power::BatteryFitted::No};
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

/// The real radio endpoints over their fake ports.
// uses-cert: stamp GOLD 1D87-7EBF-44BE-468E
struct RadioSide {
    // uses-cert: stamp GOLD 95F0-31CB-0300-E868
    explicit RadioSide(Ports& ports)
        : stationScan(scanner, ports.gate), bandScan(scanner, ports.gate),
          af(follow, ports.gate), signal(meter, ports.gate)
    {
    }

    api_test::FakeRadioScan scanner;
    api_test::FakeAfFollow follow;
    api_test::FakeSignalMeter meter;
    api::StationScanEndpoint stationScan;
    api::BandScanEndpoint bandScan;
    api::AfFollowEndpoint af;
    api::SignalEndpoint signal;
};

/// The sides of the extended routes.
// uses-cert: stamp GOLD C1FB-888C-1433-78DA
struct ExtendedSide {
    // uses-cert: stamp GOLD 3ED7-A25D-EF7E-43D5
    explicit ExtendedSide(Ports& ports)
        : wifi(ports), system(ports), battery(ports), timer(ports),
          radio(ports)
    {
    }

    WifiSide wifi;
    SystemSide system;
    BatterySide battery;
    TimerSide timer;
    RadioSide radio;
};

/// The worker and the holding seam behind the long routes.
// uses-cert: stamp GOLD 7198-E3B1-DD91-68CD
struct LongSide {
    net_shell_test::InlineWorker worker;
    net_shell_test::FakeDeferringApi deferring;

    // uses-cert: stamp GOLD C479-4EF3-73F9-3778
    net_shell::LongApiParts parts(
        api::ILongEndpoint& wifiScan,
        const net_shell::RadioLongEndpoints& radio)
    {
        return {worker, deferring, wifiScan, radio};
    }
};

/// Every real endpoint over its fake port.
// uses-cert: stamp GOLD EBD3-AE90-DFC4-2EFD
struct RealEndpoints {
    Ports ports;
    TunerSide tuner{ports};
    api::AudioProfileEndpoint profile{ports.audio, ports.gate};
    StationSide stations{ports};
    api::DiagEndpoint diag{ports.diag, ports.gate};
    AnalogSide analog{ports};
    ExtendedSide extended{ports};

    /// The long radio endpoints the server takes.
    // uses-cert: stamp GOLD D0EB-5E23-BA94-2F27
    net_shell::RadioLongEndpoints radioLong()
    {
        return {tuner.seek, extended.radio.stationScan,
                extended.radio.bandScan};
    }

    /// The references the server takes.
    // uses-cert: stamp GOLD BB19-09B7-01E5-C2CE
    net_shell::ApiEndpoints all()
    {
        return {{tuner.status, tuner.services, tuner.tune, tuner.play,
                 {extended.radio.af, extended.radio.signal}},
                profile,
                {stations.list, stations.remove, stations.reorder,
                 stations.reset, stations.tune},
                diag,
                {analog.on, analog.off, analog.autoOn,
                 analog.autoOff},
                {extended.wifi.provision, extended.wifi.reset,
                 extended.system.safe, extended.system.power,
                 extended.battery.yes, extended.battery.no},
                {extended.timer.sleepTimer, extended.timer.alarms,
                 extended.timer.alarmRefusal, extended.timer.clock.api}};
    }
};

}  // namespace net_shell_test
