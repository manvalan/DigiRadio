// uses-cert: stamp-file GOLD 91E2-0908-873B-E8FF
/// @file
/// Parts of the board that the start steps feed: the members of the health
/// route the web side owns, and the self-test with the platform steps.
#pragma once

#include <optional>

#include "ble_maint/record_health_section.hpp"
#include "boot/network_stack_status.hpp"
#include "boot/periodic_compose.hpp"
#include "boot/run_condition.hpp"
#include "boot/analog_view.hpp"
#include "boot/recovery_section.hpp"
#include "core/restart_pending.hpp"
#include "boot_shell/idf_nvs_api.hpp"
#include "boot_shell/periodic_task.hpp"
#include "boot_shell/self_test_runner.hpp"
#include "commands/command_dispatcher.hpp"
#include "api/analog_endpoints.hpp"
#include "api/antenna_curve_routes.hpp"
#include "api/calibration_endpoints.hpp"
#include "api/crystal_job_routes.hpp"
#include "api/command_gate.hpp"
#include "api/diag_endpoint.hpp"
#include "api/fs_format_endpoint.hpp"
#include "api/follow_endpoints.hpp"
#include "api/scan_endpoints.hpp"
#include "composition/chip_identity_source.hpp"
#include "meter_routes.hpp"
#include "diag_board/analog_gate_check.hpp"
#include "composition/mdns_periodic.hpp"
#include "composition/site_read_periodic.hpp"
#include "composition/sta_mac.hpp"
#include "composition/radio_ports.hpp"
#include "api/listen_answers.hpp"
#include "button/button_health.hpp"
#include "api/sleep_endpoint.hpp"
#include "listen_controls.hpp"
#include "api/tuner_command_endpoints.hpp"
#include "api/tuner_query_endpoints.hpp"
#include "radio_health/radio_health_bridge.hpp"
#include "radio_health/radio_health_section.hpp"
#include "setup_ap/setup_ap_section.hpp"
#include "svc/speaker_listening.hpp"
#include "composition/board_diag_source.hpp"
#include "composition/not_composed_endpoint.hpp"
#include "composition/peripheral_diagnostics.hpp"
#include "composition/platform_steps.hpp"
#include "composition/power_side.hpp"
#include "net_shell/api_server.hpp"
#include "net_shell/idf_work_signal.hpp"
#include "net_shell/long_worker_task.hpp"
#include "upkeep_side.hpp"
#include "boot_shell/idf_deferring_api.hpp"
#include "net_shell/idf_mdns_api.hpp"
#include "api/audio_endpoint.hpp"
#include "diag_board/battery_check.hpp"
#include "diag_board/charger_check.hpp"
#include "diag_board/charger_observers.hpp"
#include "diag_board/gauge_check.hpp"
#include "audio_wiring.hpp"
#include "battery_routes.hpp"
#include "electrical_route.hpp"
#include "bt_speaker_side.hpp"
#include "fs_wiring.hpp"
#include "radio_side.hpp"
#include "health_members.hpp"
#include "power_stores.hpp"
#include "services_views.hpp"
#include "station_routes.hpp"
#include "system_routes.hpp"
#include "platform_side.hpp"
#include "power_shell/nvs_analog_preference.hpp"
#include "power_shell/nvs_battery_fitment.hpp"

namespace firmware {

struct Foundations;
struct ApiStart;
struct Link;
struct StorageSeams;

/// What the self-test and the platform steps are built over.
// uses-cert: stamp GOLD D2FF-0B5E-4DC8-DD8A
struct DiagnosticsParts {
    /// NVS seam, read by the self-test.
    StorageSeams& storage;
    /// Persistence, link and platform.
    Foundations& base;
    /// Identity cache of the web side, where the EEPROM identifier goes.
    composition::AppIdentityCache& identity;
};

/// The checks of the charger, the battery and the gauge, fed by the power
/// monitor. Built once the start has read the declared battery.
// uses-cert: stamp GOLD 1327-A7C6-13AD-07E5
struct PowerChecks {
    /// Builds the checks for the declaration of this start.
    explicit PowerChecks(power::BatteryFitted fitted) noexcept;

    /// The charger: safe configuration of this start and last reading.
    diag::ChargerCheck charger;
    /// The faults of the battery and of its thermistor.
    diag::BatteryCheck battery;
    /// Gives each charger reading to the charger and the battery.
    diag::ChargerObservers observers;
    /// The fuel gauge.
    diag::GaugeCheck gauge;
};

/// Self-test of the board and the platform steps of the start.
// uses-cert: stamp GOLD A66A-B672-A7B7-099F
struct Diagnostics {
    /// Builds the self-test, the peripherals and the platform steps.
    explicit Diagnostics(const DiagnosticsParts& parts);

    /// Self-test runner of chapter 1.
    boot_shell::SelfTestRunner checks;
    /// Peripheral registry, built once the start reads the declared battery,
    /// and the self-test with the peripheral summary the confirm reads. A
    /// peripheral no step registered reads NotRun, so nothing confirms
    /// without it.
    composition::PeripheralDiagnostics peripherals;
    /// Checks the platform steps record.
    composition::PlatformChecks platformChecks;
    /// The platform steps of the start.
    composition::PlatformSteps platformSteps;
    /// Whether the start left the analog domain off.
    diag::AnalogGateCheck analogGate;
    /// The power checks, from the reading of the declared battery on.
    std::optional<PowerChecks> power;
};

/// What the services task is built over.
// uses-cert: stamp GOLD 5D71-0AC7-76B5-73C7
struct ServicesParts {
    /// The platform: charger, gauge, alert line and gate.
    PlatformSide& platform;
    /// NVS seam of the power stores.
    StorageSeams& storage;
    /// Heartbeats, clock, delay and task seam of the task.
    Link& link;
    /// Stop condition of the loop; the board never stops it.
    const boot::IRunCondition& run;
    /// HTTP seam of the server the API routes are added to.
    boot_shell::IEspHttpApi& http;
    /// Self-test and peripherals, read by the diagnostics route.
    const Diagnostics& diagnostics;
    /// Identity with the identifier the start read.
    const composition::AppIdentityCache& identity;
};

/// The four tuner routes: state, DAB programmes, tune and play.
// uses-cert: stamp GOLD 122C-D542-B81B-9FB9
struct TunerRoutes {
    /// Builds the routes over the tuner port, the command gate and the start
    /// of listening.
    TunerRoutes(api::ITunerControl& tuner, const api::ICommandGate& gate,
                const api::ListenPorts& listen) noexcept;

    /// GET /api/tuner/status.
    api::TunerStatusEndpoint status;
    /// GET /api/tuner/services.
    api::TunerServicesEndpoint services;
    /// POST /api/tuner/tune.
    api::TunerTuneEndpoint tune;
    /// POST /api/tuner/play.
    api::TunerPlayEndpoint play;
};

/// The radio ports of the routes besides the tuner.
// uses-cert: stamp GOLD 3411-D6D2-48DD-272F
struct RadioReadPorts {
    /// The scans.
    api::IRadioScan& scan;
    /// The quality of the signal.
    const api::ISignalMeter& signal;
    /// The curve of the DAB antenna.
    api::IAntennaCurve& curve;
    /// The crystal job.
    api::ICrystalJob& crystal;
    /// The calibrations: xtal-calibrate applies the proposal of the job.
    api::IRadioCalibration& calibration;
    /// An update under way, which refuses the writes of the jobs.
    const boot::IOtaState& update;
};

/// The ports the playing routes reach: the tuner and the DSP.
// uses-cert: stamp GOLD FAE7-BFAC-D93E-54F0
struct PlayPorts {
    /// The tuner; Unavailable until the radio exists.
    api::ITunerControl& tuner;
    /// The audio processing, through the mailbox of the DSP task.
    api::IAudioControl& audio;
    /// The scans and the signal; Unavailable until the radio exists.
    RadioReadPorts radio;
    /// Mixer, equalizer, outputs and the meters of the DSP from the sweep
    /// of its task.
    SoundPortsV6 sound;
    /// The saved stations, kept by the services.
    StationPorts stations;
    /// The Bluetooth speaker.
    BtPorts bluetooth;
    /// Start, stop and view of the listening, and the sleep timer.
    ListenControls listen;
};

/// The station ports over the parts of the audio side: its stations, its
/// tuner and the listener's choice that the resume reads.
[[nodiscard]] StationPorts stationPortsOf(
    AudioSide& audio, const core::IMonotonicClock& clock) noexcept;

/// The radio routes besides the four of the tuner that are composed: seek,
/// station search, band scan, signal, the antenna curve, the crystal job
/// and xtal-calibrate, which applies its proposal.
// uses-cert: stamp GOLD 98A4-8D46-2140-C9DF
struct RadioRoutes {
    /// Builds the routes over the ports and the command gate.
    RadioRoutes(const PlayPorts& ports,
                const api::ICommandGate& gate) noexcept;

    /// POST /api/tuner/seek.
    api::TunerSeekEndpoint seek;
    /// POST /api/tuner/scan.
    api::StationScanEndpoint stationScan;
    /// POST /api/tuner/scan/full.
    api::BandScanEndpoint bandScan;
    /// GET /api/tuner/signal.
    api::SignalEndpoint signal;
    /// The routes of the antenna curve.
    api::AntennaCurveEndpoints curve;
    /// The routes of the crystal job.
    api::CrystalJobEndpoints crystal;
    /// POST /api/tuner/xtal-calibrate (Architetto, 28/12 05:45).
    api::CrystalCalibrationEndpoint xtalCalibrate;
};

/// What plays: the tuner routes, the long radio routes, the audio profile
/// and the Bluetooth output.
// uses-cert: stamp GOLD 3EAD-E1F1-9A8C-6222
struct PlayRoutes {
    /// Builds the routes over the ports and the command gate.
    PlayRoutes(const PlayPorts& ports, const api::ICommandGate& gate) noexcept;

    /// The four tuner routes.
    TunerRoutes tuner;
    /// The seek, the station search, the band scan and the signal.
    RadioRoutes radio;
    /// GET and PUT /api/audio/profile: sound, source and volume.
    api::AudioProfileEndpoint profile;
    /// The saved-station routes.
    StationRoutes stations;
    /// The Bluetooth routes.
    BtApiRoutes bluetooth;
    /// The levels, the VU and the mixer.
    SoundRoutes sound;
    /// GET and POST /api/system/sleep.
    api::SleepTimerEndpoint sleep;
};

/// The analog routes; power off and the listening stop are one ordered stop.
// uses-cert: stamp GOLD FF2C-DD30-2044-AB14
struct AnalogRoutes {
    /// Builds the routes over the ports.
    AnalogRoutes(const api::AnalogPowerPorts& power,
                 const api::AnalogAutoPorts& automatic,
                 const api::ListenStopPorts& stopping) noexcept;

    /// POST /api/analog/on.
    api::AnalogPowerEndpoint on;
    /// POST /api/analog/off and /api/listen/stop: mute, then off.
    api::ListenStopEndpoint off;
    /// POST /api/analog/auto/on.
    api::AnalogAutoEndpoint autoOn;
    /// POST /api/analog/auto/off.
    api::AnalogAutoEndpoint autoOff;
};

/// The stand-ins of the parts a later stage composes.
// uses-cert: stamp GOLD 1DE0-A432-8418-30D9
struct NotComposed {
    /// 503 not_composed for an ordinary route.
    composition::NotComposedEndpoint plain;
    /// 503 not_composed for a long route, refused before the worker.
    composition::NotComposedLongEndpoint longRoute;
    /// No slide without the radio.
    composition::NoSlideStore slide;
};

/// GET /api/diag and what it reads.
// uses-cert: stamp GOLD 9574-0977-D268-63D4
struct DiagRoute {
    /// Builds the sources over the diagnostics and the filesystem, and the
    /// route over the gate.
    DiagRoute(const ServicesParts& parts, const api::ICommandGate& gate,
              const FsSide& fs);

    /// What GET /api/diag reads.
    composition::BoardDiagSource source;
    /// The same, followed by the filesystem.
    FsDiagEntry report;
    /// GET /api/diag.
    api::DiagEndpoint endpoint;
};

/// What the routes of the board take of the power side.
// uses-cert: stamp GOLD 8BB4-19E2-F94C-2A25
struct BoardPower {
    /// The stores and the side.
    PowerStores& stores;
    /// What the loads of the electrical figures are read from.
    power::LoadViews loads;
};

/// The routes about the board itself: its diagnostics and its system.
// uses-cert: stamp GOLD A9FC-0F54-5CD1-E01D
struct BoardRoutes {
    /// Builds them over the start, the command gate and the power side.
    BoardRoutes(const ServicesParts& parts, const ApiStart& start,
                const api::ICommandGate& gate, const BoardPower& power);

    /// GET /api/diag.
    DiagRoute diag;
    /// Version, Wi-Fi, safe image and pages.
    SystemRoutes system;
    /// The declared battery and GET /api/system/battery.
    BatteryRoute battery;
    /// The history and GET /api/system/electrical.
    ElectricalRoute electrical;
    /// POST /api/fs/format, over the format port of the filesystem.
    api::FsFormatEndpoint fsFormat;
};

/// What the API takes of the start besides the parts of the services.
// uses-cert: stamp GOLD 2C59-4281-4D2D-43C3
struct ApiStart {
    /// What the system routes take.
    const SystemSources& system;
    /// The long worker, built before the API.
    LongSide& longWork;
    /// The filesystem, one entry of the diagnostics.
    const FsSide& fs;
    /// The format port of the filesystem, held from the boot on.
    api::IFsControl& fsFormat;
    /// The analog domain, one of the loads of the electrical figures.
    const boot::IAnalogView& analog;
};

/// The application API of this image: diagnostics, analog, tuner, seek,
/// station search, Bluetooth and system. The other routes, long ones
/// included, answer 503 not_composed until the stage that composes them;
/// GET / serves the board or the setup page.
// uses-cert: stamp GOLD CE09-E86A-7851-1E93
struct ApiSide {
    /// Builds the routes over the power side, the diagnostics and the
    /// ports of what plays.
    ApiSide(const ServicesParts& parts, PowerStores& power,
            const PlayPorts& ports, const ApiStart& start);

    /// The answers of the routes not composed yet.
    NotComposed notComposed;
    /// The command registry on the HTTP channel.
    api::HttpCommandGate gate;
    /// Diagnostics and system routes.
    BoardRoutes board;
    /// The analog routes.
    AnalogRoutes analog;
    /// The tuner routes and the audio profile.
    PlayRoutes play;
    /// The worker of the long routes.
    LongSide& longWork;
    /// Adds the routes to the server; started after the boot server.
    net_shell::ApiServer server;
};

/// The services task, the power side, the loop it ticks and the API.
// uses-cert: stamp GOLD E886-9E7F-F027-58D9
struct Services {
    /// Builds the power side, the loop, the task, the radio side
    /// and the API over the views of the start; starts nothing.
    Services(const ServicesParts& parts, const ServicesViews& views);

    /// The power side.
    PowerStores power;
    /// The announcement, the long worker and the read of the release site.
    UpkeepSide upkeep;
    /// SPI2, the DSP and the services of the radio; before the loop, whose
    /// work ends in them.
    AudioSide audio;
    /// U3 and the steps of the loop, whose list points at the members above.
    ServicesLoop loop;
    /// The services loop, its own supervised task.
    boot_shell::PeriodicTask task;
    /// The radio and its tuner port.
    RadioSide radio;
    /// The application API.
    ApiSide api;
};

}  // namespace firmware
