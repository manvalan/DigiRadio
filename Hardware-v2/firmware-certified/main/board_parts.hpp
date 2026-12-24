// uses-cert: stamp-file GOLD 54A7-2539-35B4-4884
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
#include "boot_shell/idf_nvs_api.hpp"
#include "boot_shell/periodic_task.hpp"
#include "boot_shell/self_test_runner.hpp"
#include "commands/command_dispatcher.hpp"
#include "api/analog_endpoints.hpp"
#include "api/command_gate.hpp"
#include "api/diag_endpoint.hpp"
#include "api/scan_endpoints.hpp"
#include "composition/chip_identity_source.hpp"
#include "meter_routes.hpp"
#include "diag_board/analog_gate_check.hpp"
#include "composition/mdns_periodic.hpp"
#include "composition/site_read_periodic.hpp"
#include "composition/sta_mac.hpp"
#include "composition/late_radio_scan.hpp"
#include "composition/late_tuner_control.hpp"
#include "composition/radio_ports.hpp"
#include "api/listen_answers.hpp"
#include "api/sleep_endpoint.hpp"
#include "listen_controls.hpp"
#include "api/tuner_command_endpoints.hpp"
#include "api/tuner_query_endpoints.hpp"
#include "radio_health/radio_health_bridge.hpp"
#include "radio_health/radio_health_section.hpp"
#include "radio_shell/eeprom_xtal_record.hpp"
#include "radio_shell/idf_flash_chip_api.hpp"
#include "radio_shell/idf_radio_signals.hpp"
#include "radio_shell/idf_rtos_tick_api.hpp"
#include "radio_shell/nvs_af_settings_store.hpp"
#include "radio_shell/nvs_antenna_store.hpp"
#include "radio_shell/nvs_xtal_store.hpp"
#include "radio_shell/radio_stack.hpp"
#include "setup_ap/setup_ap_section.hpp"
#include "composition/board_diag_source.hpp"
#include "composition/not_composed_endpoint.hpp"
#include "composition/peripheral_diagnostics.hpp"
#include "composition/platform_steps.hpp"
#include "composition/power_side.hpp"
#include "power_shell/nvs_full_charge.hpp"
#include "net_shell/api_server.hpp"
#include "net_shell/idf_work_signal.hpp"
#include "net_shell/long_worker_task.hpp"
#include "boot_shell/idf_deferring_api.hpp"
#include "net_shell/idf_mdns_api.hpp"
#include "api/audio_endpoint.hpp"
#include "diag_board/battery_check.hpp"
#include "diag_board/charger_check.hpp"
#include "diag_board/charger_observers.hpp"
#include "diag_board/gauge_check.hpp"
#include "diag_radio/radio_checks.hpp"
#include "audio_wiring.hpp"
#include "battery_routes.hpp"
#include "bt_speaker_side.hpp"
#include "u3_wiring.hpp"
#include "station_routes.hpp"
#include "system_routes.hpp"
#include "platform_side.hpp"
#include "power_shell/nvs_analog_preference.hpp"
#include "power_shell/nvs_battery_fitment.hpp"

namespace firmware {

struct Foundations;
struct Link;
struct StorageSeams;

/// Members of the health route that the web side owns: the identity the
/// app reads, the recovery, password record, radio, access point and
/// services sections.
// uses-cert: stamp GOLD 5CA4-47E5-65D5-73D4
struct HealthMembers {
    /// Reads the running image and binds the recovery and access point
    /// sections to what the start publishes.
    explicit HealthMembers(const Foundations& base);

    /// Identity the app reads in the card: image now, EEPROM identifier
    /// recorded by the start step that reads the EEPROM, chips from the
    /// checks of the diagnostics.
    composition::HealthIdentity identity;
    /// "recovery" section of the health route, which holds it.
    boot::RecoverySection recovery;
    /// Health member of the password record, written by the BLE service.
    ble_maint::RecordHealthSection record;
    /// The radio health, bound once the start builds the radio.
    radio_health::RadioHealthBridge radio;
    /// "radio" section of the health route, over the bridge.
    radio_health::RadioHealthSection radioSection{radio};
    /// "setup_ap" section: state and fault of the access point.
    setup_ap::SetupApSection apSection;
    /// "services" section of the health route, bound once the start loaded
    /// the services.
    ServicesHealthBridge services;
};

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

/// The power stores and the power side: the declared battery, the stored
/// preference, the dispatcher of the preset token and the side itself.
// uses-cert: stamp GOLD 057F-8E7F-4957-CB68
struct PowerStores {
    /// Builds the stores over the NVS seam and the side over the platform;
    /// the status cell is the one the health section reads.
    PowerStores(PlatformSide& platform, boot_shell::IEspNvsApi& nvs,
                power::PowerStatusCell& cell);

    /// The declared battery, in NVS.
    power_shell::NvsBatteryFitment fitment;
    /// The full charge the app shows as 100 %, in NVS.
    power_shell::NvsFullCharge fullCharge;
    /// The automatic power-on preference, in NVS.
    power_shell::NvsAnalogPreference preference;
    /// Gives the token of the boot preset when the policy allows it.
    commands::CommandDispatcher dispatcher;
    /// Charge keeper, power monitor and analog control.
    composition::PowerSide side;
    /// The last report of the monitor, for the battery reading and health.
    power::PowerStatusCell& status;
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

/// The records the radio keeps across restarts.
// uses-cert: stamp GOLD 54D7-16A6-1CA8-5A57
struct RadioStores {
    /// Builds the records over the NVS seam and the EEPROM U1.
    RadioStores(boot_shell::IEspNvsApi& nvs, storage::Eeprom24& eeprom);

    /// Record of a crystal calibration.
    radio_shell::NvsXtalStore crystal;
    /// Legacy crystal record of the EEPROM U1, read once.
    radio_shell::EepromXtalRecord legacy;
    /// Settings of the service following.
    radio_shell::NvsAfSettingsStore following;
    /// Antenna capacitors of the stations.
    radio_shell::NvsAntennaCapStore antennas;
};

/// The IDF seams of the radio and the records it keeps.
// uses-cert: stamp GOLD 6D8B-F894-E21B-DA4C
struct RadioSeamParts {
    /// Builds the records over the NVS seam and the EEPROM U1.
    RadioSeamParts(boot_shell::IEspNvsApi& nvs, storage::Eeprom24& eeprom);

    /// Main flash, which holds the image store.
    radio_shell::IdfFlashChipApi flash;
    /// Ticks of the RTOS.
    radio_shell::IdfRtosTickApi ticks;
    /// Signals of the mailbox.
    radio_shell::IdfRadioSignals signals;
    /// The records.
    RadioStores stores;
};

/// The radio: its seams, the answers the board gives it, the tuner and scan
/// ports the routes are built over, and the stack, built by the start once
/// the NVS and the EEPROM bus are ready.
// uses-cert: stamp GOLD EF7A-E08E-EAB9-6D01
struct RadioSide {
    /// Builds the seams and the ports; the stack is not built.
    RadioSide(const ServicesParts& parts, const boot::IAnalogView& analog);

    /// The IDF seams and the records.
    RadioSeamParts seams;
    /// The analog state, from the view of the gate.
    composition::RadioAnalogState analog;
    /// The use of the radio until the selector is composed.
    composition::RadioUseBeforeSelector use;
    /// The tuner port of the routes; Unavailable until the stack exists.
    composition::LateTunerControl tuner;
    /// The scan port of the routes; Unavailable until the stack exists.
    composition::LateRadioScan scan;
    /// The checks of the radio and of its images; not built until the start
    /// binds the health of the stack.
    diag::RadioChecks diagnosis;
    /// The radio, from the start on.
    std::optional<radio_shell::RadioStack> stack;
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

/// The ports the playing routes reach: the tuner and the DSP.
// uses-cert: stamp GOLD 4652-874A-3A2F-EE88
struct PlayPorts {
    /// The tuner; Unavailable until the radio exists.
    api::ITunerControl& tuner;
    /// The audio processing, through the mailbox of the DSP task.
    api::IAudioControl& audio;
    /// The scans; Unavailable until the radio exists.
    api::IRadioScan& scan;
    /// The mixer, and the meters of the DSP from the sweep of its task.
    api::MixerPorts sound;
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

/// The long routes of the radio that are composed: seek and station search.
// uses-cert: stamp GOLD 0A30-ABB1-8B79-6CE9
struct RadioLongRoutes {
    /// Builds the routes over the ports and the command gate.
    RadioLongRoutes(const PlayPorts& ports,
                    const api::ICommandGate& gate) noexcept;

    /// POST /api/tuner/seek.
    api::TunerSeekEndpoint seek;
    /// POST /api/tuner/scan.
    api::StationScanEndpoint stationScan;
    /// POST /api/tuner/scan/full.
    api::BandScanEndpoint bandScan;
};

/// What plays: the tuner routes, the long radio routes, the audio profile
/// and the Bluetooth output.
// uses-cert: stamp GOLD 6DC8-674C-6096-25B6
struct PlayRoutes {
    /// Builds the routes over the ports and the command gate.
    PlayRoutes(const PlayPorts& ports, const api::ICommandGate& gate) noexcept;

    /// The four tuner routes.
    TunerRoutes tuner;
    /// The seek and the station search.
    RadioLongRoutes radio;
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

/// The worker that completes the long routes and the way a request waits
/// for it.
// uses-cert: stamp GOLD B28F-D4AD-433D-2E69
struct LongSide {
    /// Builds the worker over the board tasks; it starts with the API.
    LongSide(boot_shell::IEspTaskApi& tasks,
             const boot::IRunCondition& run) noexcept;

    /// Wakes the worker.
    net_shell::IdfWorkSignal signal;
    /// The task of the long work.
    net_shell::LongWorkerTask worker;
    /// Holds a request while it is completed.
    boot_shell::IdfDeferringApi deferring;
};

/// GET /api/diag and what it reads.
// uses-cert: stamp GOLD DF61-49EB-BE39-83FE
struct DiagRoute {
    /// Builds the source over the diagnostics and the route over the gate.
    DiagRoute(const ServicesParts& parts, const api::ICommandGate& gate);

    /// What GET /api/diag reads.
    composition::BoardDiagSource source;
    /// GET /api/diag.
    api::DiagEndpoint endpoint;
};

/// The routes about the board itself: its diagnostics and its system.
// uses-cert: stamp GOLD DBDA-7E94-C44D-8664
struct BoardRoutes {
    /// Builds all three over the start, the command gate and the power stores.
    BoardRoutes(const ServicesParts& parts, const SystemSources& start,
                const api::ICommandGate& gate, PowerStores& power);

    /// GET /api/diag.
    DiagRoute diag;
    /// Version, Wi-Fi, safe image and pages.
    SystemRoutes system;
    /// The declared battery and GET /api/system/battery.
    BatteryRoute battery;
};

/// What the API takes of the start besides the parts of the services.
// uses-cert: stamp GOLD 0170-CAAD-952E-E728
struct ApiStart {
    /// What the system routes take.
    const SystemSources& system;
    /// The long worker, built before the API.
    LongSide& longWork;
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

/// What the services read of the start: the network stack, the analog gate
/// and the Bluetooth speaker.
// uses-cert: stamp GOLD F5FB-F309-F824-0910
struct ServicesViews {
    /// Whether the network stack started.
    const boot::NetworkStackStatusCell& stack;
    /// The view of the analog gate.
    const analog_views::AnalogGateView& analog;
    /// What the system routes of the API take.
    SystemSources system;
    /// The read of the release site, submitted to the long worker.
    composition::SiteReadJob& siteJob;
    /// The Bluetooth speaker, built with the board.
    BtPorts bluetooth;
    /// Where the power monitor publishes.
    power::PowerStatusCell& power;
};

/// The announcement of the board on the local network, tried again at a slow
/// pace until it succeeds.
// uses-cert: stamp GOLD 74B6-369B-E1C0-34B6
struct MdnsSide {
    /// Builds the announcement over the status of the network stack.
    explicit MdnsSide(const boot::NetworkStackStatusCell& stack) noexcept;

    /// The mDNS responder.
    net_shell::IdfMdnsApi api;
    /// The station address the name is made of.
    composition::IdfStaMac mac;
    /// Announces once the stack runs.
    composition::MdnsPeriodic announcement;
    /// Spaces the attempts of the announcement.
    boot::ThrottledPeriodic paced;
};

/// The slow works of the services loop that are not of the services: the
/// announcement and the read of the release site, with the long worker that
/// runs it and the long routes.
// uses-cert: stamp GOLD EF99-545E-CFBF-2923
struct UpkeepSide {
    /// Builds them; starts nothing.
    UpkeepSide(const ServicesParts& parts, const ServicesViews& views);

    /// The announcement on the local network.
    MdnsSide mdns;
    /// The worker of the long routes and of the read of the site.
    LongSide longWork;
    /// Submits the read while the image is on trial and the network is up.
    composition::SiteReadPeriodic siteRead;
    /// The announcement, then the read.
    boot::PeriodicPair work;
};

/// The services task, the power side, the loop it ticks and the API.
// uses-cert: stamp GOLD D97B-B34B-03A1-E80A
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
    /// U3 and the steps of the loop, whose list points at the members
    /// above.
    ServicesLoop loop;
    /// The services loop, its own supervised task.
    boot_shell::PeriodicTask task;
    /// The radio and its tuner port.
    RadioSide radio;
    /// The application API.
    ApiSide api;
};

}  // namespace firmware
