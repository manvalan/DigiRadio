// uses-cert: stamp-file GOLD 4D1D-200A-43BD-BF92
/// @file
/// Parts of the board that the start steps feed: the members of the health
/// route the web side owns, and the self-test with the platform steps.
#pragma once

#include "ble_maint/record_health_section.hpp"
#include "boot/network_stack_status.hpp"
#include "boot/periodic_compose.hpp"
#include "boot/run_condition.hpp"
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
#include "composition/board_diag_source.hpp"
#include "composition/not_composed_endpoint.hpp"
#include "composition/peripheral_diagnostics.hpp"
#include "composition/platform_steps.hpp"
#include "composition/power_side.hpp"
#include "net_shell/api_server.hpp"
#include "net_shell/idf_work_signal.hpp"
#include "net_shell/long_worker_task.hpp"
#include "boot_shell/idf_deferring_api.hpp"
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
// uses-cert: stamp GOLD 41EB-1E3F-8177-3103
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

/// The stand-ins of the parts a later stage composes.
// uses-cert: stamp GOLD C9BD-10E7-19C4-3CB3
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
// uses-cert: stamp GOLD E5B3-172A-D535-CAD3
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
// uses-cert: stamp GOLD F885-26F6-E780-EC20
struct DiagRoute {
    /// Builds the source over the diagnostics and the route over the gate.
    DiagRoute(const ServicesParts& parts, const api::ICommandGate& gate);

    /// What GET /api/diag reads.
    composition::BoardDiagSource source;
    /// GET /api/diag.
    api::DiagEndpoint endpoint;
};

/// The application API of this image: diagnostics and analog. The other
/// routes, long ones included, answer 503 not_composed until the stage that
/// composes them; GET / serves the board page.
// uses-cert: stamp GOLD A885-DBE9-6337-3C00
struct ApiSide {
    /// Builds the routes over the power side and the diagnostics.
    ApiSide(const ServicesParts& parts, PowerStores& power);

    /// The answers of the routes not composed yet.
    NotComposed notComposed;
    /// The command registry on the HTTP channel.
    api::HttpCommandGate gate;
    /// GET /api/diag.
    DiagRoute diag;
    /// The analog routes.
    AnalogRoutes analog;
    /// The worker of the long routes.
    LongSide longWork;
    /// Adds the routes to the server; started after the boot server.
    net_shell::ApiServer server;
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
// uses-cert: stamp GOLD D386-8393-7514-BED3
struct Services {
    /// Builds the power side, the announcement, the task and the API over
    /// the status of the network stack; starts nothing.
    Services(const ServicesParts& parts,
             const boot::NetworkStackStatusCell& stack);

    /// The power side.
    PowerStores power;
    /// The announcement on the local network.
    MdnsSide mdns;
    /// The power side, then the announcement, at every period.
    boot::PeriodicPair work;
    /// The services loop, its own supervised task.
    boot_shell::PeriodicTask task;
    /// The application API.
    ApiSide api;
};

}  // namespace firmware
