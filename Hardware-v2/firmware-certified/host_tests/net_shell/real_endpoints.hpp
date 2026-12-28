// uses-cert: stamp-file GOLD C5FE-ECB2-1406-4312
/// @file
/// Every real endpoint of net_api over its fake port, as ApiServer tests use.
#pragma once

#include "api/alarms_endpoints.hpp"
#include "api/analog_endpoints.hpp"
#include "api/battery_endpoint.hpp"
#include "api/battery_reading_endpoint.hpp"
#include "api/clock_endpoint.hpp"
#include "api/diag_endpoint.hpp"
#include "api/fs_format_endpoint.hpp"
#include "api/legacy_recovery_answer.hpp"
#include "api/power_endpoint.hpp"
#include "api/sleep_endpoint.hpp"
#include "api/version_endpoint.hpp"
#include "api/wifi_endpoints.hpp"
#include "endpoint_test_support.hpp"
#include "real_analog_endpoints.hpp"
#include "real_audio_endpoints.hpp"
#include "real_endpoint_ports.hpp"
#include "real_radio_endpoints.hpp"
#include "fake_clock_view.hpp"
#include "fake_time_sink.hpp"
#include "fake_battery_fitment.hpp"
#include "fake_fs_control.hpp"
#include "real_electrical.hpp"
#include "fake_esp_http_api.hpp"
#include "fake_long_parts.hpp"
#include "fake_running_image.hpp"
#include "fake_sleep_control.hpp"
#include "fake_slide_store.hpp"
#include "fake_standby_control.hpp"
#include "fake_wifi_ports.hpp"
#include "fake_pages.hpp"
#include "net_shell/api_server.hpp"
#include "roaming_fakes.hpp"

namespace net_shell_test {

using boot_shell_test::FakeEndpoint;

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

/// The real format of the filesystem over a fake port.
// uses-cert: stamp GOLD 15DB-2A79-5C07-28B0
struct FsFormatSide {
    /// Asks the gate of the given ports.
    // uses-cert: stamp GOLD F2EB-EECA-758F-0896
    explicit FsFormatSide(Ports& ports)
        : endpoint(files, ports.gate, dispatcher)
    {
    }

    /// The port, which records the command it got.
    api_test::FakeFsControl files;
    /// Gives the token of an HTTP command.
    commands::CommandDispatcher dispatcher;
    /// POST /api/fs/format.
    api::FsFormatEndpoint endpoint;
};

/// The real alias of the recovery over a fake recovery.
// uses-cert: stamp GOLD 6BCD-B5CD-3865-52DE
struct SystemSide {
    // uses-cert: stamp GOLD BC2D-12ED-36C2-6059
    explicit SystemSide(Ports& ports)
        : safe(recovery, ports.gate), power(standby, ports.gate),
          version({about.image, about.station, ports.gate, about.safeAp,
                   about.trial, {about.site, about.safeNetwork},
                   about.features}),
          fs(ports)
    {
    }

    FakeEndpoint recovery;
    api::LegacyRecoveryAnswer safe;
    api_test::FakeStandbyControl standby;
    api::PowerEndpoint power;
    VersionFakes about;
    api::VersionEndpoint version;
    FsFormatSide fs;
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

/// The battery and the electrical readings over one status cell.
// uses-cert: stamp GOLD 89B7-2F4A-2B70-CEAD
struct PoweredSide {
    /// Builds both over the ports.
    // uses-cert: stamp GOLD FD6B-03A3-0A6C-9318
    explicit PoweredSide(Ports& ports)
        : battery(ports), electrical(ports.gate, battery.status)
    {
    }

    /// The declaration and the battery reading.
    BatterySide battery;
    /// The electrical reading.
    ElectricalSide electrical;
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

/// The sides of the extended routes.
// uses-cert: stamp GOLD 834F-E600-AD69-F6DE
struct ExtendedSide {
    // uses-cert: stamp GOLD 5A52-455C-3863-A166
    explicit ExtendedSide(Ports& ports)
        : wifi(ports), system(ports), powered(ports), timer(ports),
          radio(ports), meters(ports), calibration(ports)
    {
    }

    WifiSide wifi;
    SystemSide system;
    PoweredSide powered;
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
// uses-cert: stamp GOLD 3E56-B3EC-C2D7-3E3D
struct RealEndpoints {
    Ports ports;
    TunerSide tuner{ports};
    SoundSides audio{ports};
    StationSide stations{ports};
    api::DiagEndpoint diag{ports.diag, ports.gate};
    AnalogSide analog{ports.gate};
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
    // uses-cert: stamp GOLD C794-CD09-3825-0497
    net_shell::TunerApiEndpoints tunerEndpoints()
    {
        return {tuner.status, tuner.services, tuner.tune, tuner.play,
                {extended.meters.af, extended.meters.signal,
                 extended.meters.spectrum,
                 {extended.meters.slides, ports.gate},
                 extended.calibration.antenna,
                 {extended.calibration.jobs.curve.job,
                  extended.calibration.jobs.curve.cancel,
                  extended.calibration.jobs.curve.apply,
                  extended.calibration.jobs.curve.factory},
                 {extended.calibration.jobs.crystal.job,
                  extended.calibration.jobs.crystal.cancel,
                  extended.calibration.jobs.crystal.factory}}};
    }

    /// The references the server takes, over the given page sources.
    // uses-cert: stamp GOLD EBD1-2A23-4F0B-0150
    net_shell::ApiEndpoints all(
        const net_shell::PageContents& pages = fakePages())
    {
        return {tunerEndpoints(),
                audio.all(),
                {stations.list, stations.remove, stations.reorder,
                 stations.reset, stations.tune},
                diag,
                {analog.on, analog.off, analog.autoOn,
                 analog.autoOff, analog.stop},
                {{extended.wifi.provision, extended.wifi.reset},
                 extended.system.safe, extended.system.power,
                 {extended.powered.battery.yes, extended.powered.battery.no,
                  extended.powered.battery.reading,
                  extended.powered.electrical.reading},
                 extended.system.version,
                 extended.system.fs.endpoint,
                 pages},
                {extended.timer.sleepTimer, extended.timer.alarms,
                 extended.timer.alarmRefusal, extended.timer.clock.api}};
    }
};

}  // namespace net_shell_test
