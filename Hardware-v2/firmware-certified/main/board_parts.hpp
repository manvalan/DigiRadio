// uses-cert: stamp-file GOLD 980F-ABBD-55EB-D2D5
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
#include "composition/app_identity_cache.hpp"
#include "diag_board/analog_gate_check.hpp"
#include "composition/mdns_periodic.hpp"
#include "composition/sta_mac.hpp"
#include "composition/late_tuner_control.hpp"
#include "composition/radio_ports.hpp"
#include "api/tuner_command_endpoints.hpp"
#include "api/tuner_query_endpoints.hpp"
#include "radio_health/radio_health_bridge.hpp"
#include "radio_health/radio_health_section.hpp"
#include "radio_shell/eeprom_xtal_record.hpp"
#include "radio_shell/idf_flash_chip_api.hpp"
#include "radio_shell/idf_radio_signals.hpp"
#include "radio_shell/idf_radio_spi.hpp"
#include "radio_shell/idf_rtos_tick_api.hpp"
#include "radio_shell/nvs_af_settings_store.hpp"
#include "radio_shell/nvs_xtal_store.hpp"
#include "radio_shell/radio_stack.hpp"
#include "composition/board_diag_source.hpp"
#include "composition/not_composed_endpoint.hpp"
#include "composition/peripheral_diagnostics.hpp"
#include "composition/platform_steps.hpp"
#include "composition/power_side.hpp"
#include "net_shell/api_server.hpp"
#include "net_shell/idf_mdns_api.hpp"
#include "platform_side.hpp"
#include "power_shell/nvs_analog_preference.hpp"
#include "power_shell/nvs_battery_fitment.hpp"

namespace firmware {

struct Foundations;
struct Link;
struct StorageSeams;

/// Members of the health route that the web side owns: the identity the
/// app reads, the recovery section and the password record section.
// uses-cert: stamp GOLD 7F06-9F7F-F3BA-28A2
struct HealthMembers {
    /// Reads the running image and binds the recovery section to the
    /// safe-return state of the start.
    explicit HealthMembers(const Foundations& base);

    /// Identity the app reads in the card: image now, EEPROM identifier
    /// recorded by the start step that reads the EEPROM.
    composition::AppIdentityCache identity;
    /// "recovery" section of the health route, which holds it.
    boot::RecoverySection recovery;
    /// Health member of the password record, written by the BLE service.
    ble_maint::RecordHealthSection record;
    /// The radio health, bound once the start builds the radio.
    radio_health::RadioHealthBridge radio;
    /// "radio" section of the health route, over the bridge.
    radio_health::RadioHealthSection radioSection{radio};
};

/// What the self-test and the platform steps are built over.
// uses-cert: stamp GOLD 9F90-6407-2EE5-0009
struct DiagnosticsParts {
    /// NVS seam, read by the self-test.
    StorageSeams& storage;
    /// Persistence, link and platform.
    Foundations& base;
    /// Identity cache of the web side, where the EEPROM identifier goes.
    composition::AppIdentityCache& identity;
};

/// Self-test of the board and the platform steps of the start.
// uses-cert: stamp GOLD 9491-40CA-88DC-209E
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
};

/// The power stores and the power side: the declared battery, the stored
/// preference, the dispatcher of the preset token and the side itself.
// uses-cert: stamp GOLD 1ECB-55B3-5C5C-C038
struct PowerStores {
    /// Builds the stores over the NVS seam and the side over the platform.
    PowerStores(PlatformSide& platform, boot_shell::IEspNvsApi& nvs);

    /// The declared battery, in NVS.
    power_shell::NvsBatteryFitment fitment;
    /// The automatic power-on preference, in NVS.
    power_shell::NvsAnalogPreference preference;
    /// Gives the token of the boot preset when the policy allows it.
    commands::CommandDispatcher dispatcher;
    /// Charge keeper, power monitor and analog control.
    composition::PowerSide side;
};

/// What the services task is built over.
// uses-cert: stamp GOLD 502D-BD35-EC66-1A2A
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

/// The IDF seams of the radio and the records it keeps.
// uses-cert: stamp GOLD 0691-2C8E-86FE-B2FA
struct RadioSeamParts {
    /// Builds the records over the NVS seam and the EEPROM U1.
    RadioSeamParts(boot_shell::IEspNvsApi& nvs, storage::Eeprom24& eeprom);

    /// SPI device of the tuner; it owns SPI2 until the shared owner exists.
    radio_shell::IdfRadioSpi spi;
    /// Main flash, which holds the image store.
    radio_shell::IdfFlashChipApi flash;
    /// Ticks of the RTOS.
    radio_shell::IdfRtosTickApi ticks;
    /// Signals of the mailbox.
    radio_shell::IdfRadioSignals signals;
    /// Record of a crystal calibration.
    radio_shell::NvsXtalStore crystal;
    /// Legacy crystal record of the EEPROM U1, read once.
    radio_shell::EepromXtalRecord legacy;
    /// Settings of the service following.
    radio_shell::NvsAfSettingsStore following;
};

/// The radio: its seams, the answers the board gives it, the tuner port the
/// routes are built over, and the stack, built by the start once the NVS
/// and the EEPROM bus are ready.
// uses-cert: stamp GOLD 4DB7-05DF-B684-D906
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
    /// The radio, from the start on.
    std::optional<radio_shell::RadioStack> stack;
};

/// The five tuner routes: state, DAB programmes, tune, play and seek.
// uses-cert: stamp GOLD C7A8-5029-0F2F-EA0D
struct TunerRoutes {
    /// Builds the routes over the tuner port and the command gate.
    TunerRoutes(api::ITunerControl& tuner,
                const api::ICommandGate& gate) noexcept;

    /// GET /api/tuner/status.
    api::TunerStatusEndpoint status;
    /// GET /api/tuner/services.
    api::TunerServicesEndpoint services;
    /// POST /api/tuner/tune.
    api::TunerTuneEndpoint tune;
    /// POST /api/tuner/play.
    api::TunerPlayEndpoint play;
    /// POST /api/tuner/seek.
    api::TunerSeekEndpoint seek;
};

/// The four analog routes: power on and off, automatic power-on on and off.
// uses-cert: stamp GOLD 55A1-9DCA-2F1D-5249
struct AnalogRoutes {
    /// Builds the routes over the ports.
    AnalogRoutes(const api::AnalogPowerPorts& power,
                 const api::AnalogAutoPorts& automatic) noexcept;

    /// POST /api/analog/on.
    api::AnalogPowerEndpoint on;
    /// POST /api/analog/off.
    api::AnalogPowerEndpoint off;
    /// POST /api/analog/auto/on.
    api::AnalogAutoEndpoint autoOn;
    /// POST /api/analog/auto/off.
    api::AnalogAutoEndpoint autoOff;
};

/// The application API of this image: diagnostics and analog. The radio,
/// station, audio and DSP EEPROM routes answer 503 not_composed until the
/// stage that composes them.
// uses-cert: stamp GOLD 3032-187F-56AC-3EF3
struct ApiSide {
    /// Builds the routes over the power side, the diagnostics and the
    /// tuner port.
    ApiSide(const ServicesParts& parts, PowerStores& power,
            api::ITunerControl& tuner);

    /// The answer of the routes not composed yet.
    composition::NotComposedEndpoint notComposed;
    /// The command registry on the HTTP channel.
    api::HttpCommandGate gate;
    /// What GET /api/diag reads.
    composition::BoardDiagSource diagSource;
    /// GET /api/diag.
    api::DiagEndpoint diag;
    /// The analog routes.
    AnalogRoutes analog;
    /// The tuner routes.
    TunerRoutes tuner;
    /// Adds the routes to the server; started after the boot server.
    net_shell::ApiServer server;
};

/// What the services read of the start: the network stack and the analog
/// gate.
// uses-cert: stamp GOLD B117-4788-C7DB-899B
struct ServicesViews {
    /// Whether the network stack started.
    const boot::NetworkStackStatusCell& stack;
    /// The view of the analog gate.
    const boot::IAnalogView& analog;
};

/// The announcement of the board on the local network, tried again at a slow
/// pace until it succeeds.
// uses-cert: stamp GOLD CC15-18EE-0B26-7BC3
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

/// The services task, the power side and the announcement it ticks, and the
/// application API.
// uses-cert: stamp GOLD A1C0-E74D-EECE-CCAB
struct Services {
    /// Builds the power side, the announcement, the task, the radio side
    /// and the API over the views of the start; starts nothing.
    Services(const ServicesParts& parts, const ServicesViews& views);

    /// The power side.
    PowerStores power;
    /// The announcement on the local network.
    MdnsSide mdns;
    /// The power side, then the announcement, at every period.
    boot::PeriodicPair work;
    /// The services loop, its own supervised task.
    boot_shell::PeriodicTask task;
    /// The radio and its tuner port.
    RadioSide radio;
    /// The application API.
    ApiSide api;
};

}  // namespace firmware
