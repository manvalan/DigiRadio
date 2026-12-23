// uses-cert: stamp-file GOLD 6D03-8D93-9B5D-6080
/// @file
/// Composition root of the boot path: the ESP-IDF seams, the boot classes and
/// the order in which they are wired. Each group is built from the groups
/// before it, so every reference outlives the object that holds it.
#pragma once

#include "analog_views/analog_gate_view.hpp"
#include "ble_maint/ble_command_router.hpp"
#include "ble_maint/ble_password_endpoint.hpp"
#include "ble_maint/ble_service.hpp"
#include "bt1058/bt_endpoints.hpp"
#include "bt1058/bt_remote_cells.hpp"
#include "ble_maint/brute_force_guard.hpp"
#include "ble_maint/compact_status_endpoint.hpp"
#include "ble_maint/hash_password_check.hpp"
#include "ble_maint/password_record_factory.hpp"
#include "ble_maint/physical_presence.hpp"
#include "ble_maint/session_gate.hpp"
#include "ble_maint/wifi_set_endpoint.hpp"
#include "ble_shell/idf_ble_transport.hpp"
#include "ble_shell/idf_password_hasher.hpp"
#include "ble_shell/idf_random_source.hpp"
#include "ble_shell/idf_srp_math.hpp"
#include "ble_shell/nvs_password_store.hpp"
#include "boot/application.hpp"
#include "boot/ble_status.hpp"
#include "boot/announcing_credential_sink.hpp"
#include "boot/credential_presence.hpp"
#include "boot/credential_revision_cell.hpp"
#include "boot/saved_credentials_join.hpp"
#include "boot/fallback_credential_source.hpp"
#include "boot/boot_loop_guard.hpp"
#include "boot/analog_view.hpp"
#include "boot/confirm_progress.hpp"
#include "boot/confirm_section.hpp"
#include "boot/consent_endpoint.hpp"
#include "boot/ram_confirm_consent.hpp"
#include "boot/bt_health_section.hpp"
#include "boot/bt_status.hpp"
#include "boot/health_endpoint.hpp"
#include "boot/heartbeat_monitor.hpp"
#include "boot/network_stack_status.hpp"
#include "boot/ota_activity_sink.hpp"
#include "boot/ota_endpoint.hpp"
#include "boot/periodic_compose.hpp"
#include "boot/recovery_endpoint.hpp"
#include "boot/roaming_service.hpp"
#include "board_parts.hpp"
#include "boot/stability_record.hpp"
#include "boot_shell/board_health_source.hpp"
#include "boot_shell/clock_adapter.hpp"
#include "boot_shell/confirm_task.hpp"
#include "boot_shell/deferred_restart.hpp"
#include "boot_shell/delay_adapter.hpp"
#include "boot_shell/esp_wifi_roaming.hpp"
#include "boot_shell/health_bridge.hpp"
#include "boot_shell/health_probe.hpp"
#include "boot_shell/http_server.hpp"
#include "boot_shell/idf_app_api.hpp"
#include "boot_shell/idf_boot_button.hpp"
#include "boot_shell/idf_boot_control.hpp"
#include "boot_shell/idf_boot_state_query.hpp"
#include "boot_shell/idf_clock_api.hpp"
#include "boot_shell/idf_delay_api.hpp"
#include "boot_shell/idf_gpio_api.hpp"
#include "boot_shell/idf_http_api.hpp"
#include "boot_shell/idf_netif_api.hpp"
#include "boot_shell/idf_nvs_api.hpp"
#include "boot_shell/idf_ota_api.hpp"
#include "boot_shell/idf_ota_sink.hpp"
#include "boot_shell/idf_reset_api.hpp"
#include "boot_shell/idf_roaming_api.hpp"
#include "boot_shell/idf_restart_api.hpp"
#include "boot_shell/idf_slot_table.hpp"
#include "boot_shell/idf_task_api.hpp"
#include "boot_shell/idf_wifi_api.hpp"
#include "boot_shell/network_stack.hpp"
#include "boot_shell/nvs_blob_store.hpp"
#include "boot_shell/nvs_namespaces.hpp"
#include "boot_shell/nvs_reset_history.hpp"
#include "boot_shell/nvs_wifi_prod_store.hpp"
#include "boot_shell/periodic_task.hpp"
#include "boot_shell/permanent_run.hpp"
#include "boot_shell/task_constants.hpp"
#include "boot_shell/safe_wifi_credentials.hpp"
#include "boot_shell/wifi_station.hpp"
#include "platform_side.hpp"
#include "core/monotonic_clock.hpp"

namespace firmware {

struct Foundations;

/// ESP-IDF seams of the storage: OTA partitions, NVS, reset cause, restart,
/// running app.
// uses-cert: stamp GOLD 0858-628B-F021-105D
struct StorageSeams {
    /// OTA partition calls.
    boot_shell::IdfOtaApi ota;
    /// NVS calls.
    boot_shell::IdfNvsApi nvs;
    /// Reset cause of the chip.
    boot_shell::IdfResetApi reset;
    /// Description of the running app.
    boot_shell::IdfAppApi app;
    /// Blocking restart of the chip.
    boot_shell::IdfRestartApi chipRestart;
    /// Task creation of the restart task.
    boot_shell::IdfTaskApi restartTasks;
    /// Restart that lets the reply leave first.
    boot_shell::DeferredRestart restart{restartTasks, chipRestart};
};

/// ESP-IDF seams of the radio and of the pins: GPIO, Wi-Fi, HTTP server.
// uses-cert: stamp GOLD 0904-9FF9-7BF3-A3D9
struct RadioSeams {
    /// BOOT pin.
    boot_shell::IdfGpioApi gpio;
    /// Wi-Fi station.
    boot_shell::IdfWifiApi wifi;
    /// HTTP server.
    boot_shell::IdfHttpApi http;
    /// Link, scan and move of the station.
    boot_shell::IdfRoamingApi roaming;
    /// TCP/IP stack and event loop.
    boot_shell::IdfNetifApi netif;
};

/// ESP-IDF seams of time and tasks: timer, delay, task creation.
// uses-cert: stamp GOLD 034A-9445-B16B-08DD
struct TimeSeams {
    /// Timer that counts the uptime.
    boot_shell::IdfClockApi clock;
    /// Task delay.
    boot_shell::IdfDelayApi delay;
    /// Task creation and parking.
    boot_shell::IdfTaskApi tasks;
};

/// Flash-backed state of the boot: slots, boot control, OTA sink, reset
/// history with its guard, safe credentials and the BOOT button.
// uses-cert: stamp GOLD DFCE-93F6-9E26-6180
struct Persistence {
    /// Builds the state over the storage and radio seams.
    Persistence(StorageSeams& storage, RadioSeams& radio);

    /// Slot table over the OTA seam.
    boot_shell::IdfSlotTable table;
    /// Boot control: select, confirm, reject, restart.
    boot_shell::IdfBootControl control;
    /// Sink of the firmware upload, which checks the slots first.
    boot_shell::IdfOtaSink sink;
    /// Reset history in the boot guard's NVS namespace.
    boot_shell::NvsResetHistory history;
    /// Guard that counts abnormal resets.
    boot::BootLoopGuard guard;
    /// Safe Wi-Fi credentials, read-only.
    boot_shell::SafeWifiCredentials credentials;
    /// BOOT button.
    boot_shell::IdfBootButton button;
};

/// Link and loopback pieces: station, loopback probe, heartbeats, adapters
/// of the clock and of the delay, and the task seam of the confirm loop.
// uses-cert: stamp GOLD D016-A4B1-2DA3-9BFC
struct Link {
    /// Builds the link over the radio and time seams.
    Link(RadioSeams& radio, TimeSeams& time);

    /// Wi-Fi station.
    boot_shell::WifiStation station;
    /// Network stack, started before the station and the server.
    boot_shell::NetworkStack network;
    /// Loopback probe of the health route.
    boot_shell::HealthProbe probe;
    /// Heartbeats of the supervised tasks.
    boot::HeartbeatMonitor monitor;
    /// Uptime of the board.
    boot_shell::ClockAdapter clock;
    /// Waits of the boot path.
    boot_shell::DelayAdapter delay;
    /// Task seam the confirm loop starts through.
    boot_shell::IdfTaskApi& tasks;
};

/// Roaming between the nodes of the network: the update state that it reads,
/// the service and what the Wi-Fi task runs.
// uses-cert: stamp GOLD A83D-1597-1301-DB8E
struct Roaming {
    /// Builds the roaming over the radio seams, the station and the sink of
    /// the firmware image.
    Roaming(RadioSeams& radio, boot_shell::WifiStation& station,
            boot::IOtaSink& sink);

    /// Tells whether an update is being received: wraps the sink.
    boot::OtaActivitySink update;
    /// Roaming interface of the core over the seam.
    boot_shell::EspWifiRoaming radio;
    /// Wi-Fi status: written by the Wi-Fi task, read by the health card.
    boot::WifiStatusCell status;
    /// Looks at the signal and moves to a better node.
    boot::RoamingService service;
    /// The service, at most once in every roaming poll period.
    boot::ThrottledPeriodic poll;
    /// What the Wi-Fi task runs: the station, then the throttled service.
    boot::PeriodicPair loop;
};

// uses-cert: stamp GOLD 0BBD-7106-1667-6380
struct MaintenanceStores {
    /// Builds the stores over the NVS seam; the safe credentials are the
    /// fallback of the production ones.
    MaintenanceStores(StorageSeams& storage,
                      const boot::IWifiCredentialSource& safe);

    /// Blobs of the BLE namespace, where the password record is kept.
    boot_shell::NvsBlobStore passwordBlobs;
    /// Blobs of the production Wi-Fi namespace.
    boot_shell::NvsBlobStore wifiBlobs;
    /// Password record of the BLE maintenance.
    ble_shell::NvsPasswordStore passwords;
    /// Production Wi-Fi credentials; the safe namespace is never written.
    boot_shell::NvsWifiProdStore wifi;
    /// Number of the last save, from the BLE task to the Wi-Fi task.
    boot::CredentialRevisionCell revisions;
    /// What wifi-set writes through: saves, then announces.
    boot::AnnouncingCredentialSink sink{wifi, revisions};
    /// Credentials the boot uses: the production ones first, then the safe.
    boot::FallbackCredentialSource credentials;
};

// uses-cert: stamp GOLD A01D-58D2-EBA7-342F
struct MaintenanceCrypto {
    /// Builds the ESP-IDF crypto, hashing and random pieces.
    MaintenanceCrypto();

    /// PBKDF2 hashing of the password.
    ble_shell::IdfPasswordHasher hasher;
    /// SRP salt and verifier.
    ble_shell::IdfSrpMath srp;
    /// Hardware random numbers.
    ble_shell::IdfRandomSource random;
    /// Builds the record of a new password.
    ble_maint::PasswordRecordFactory factory;
    /// Compares the current password with the stored one.
    ble_maint::HashPasswordCheck check;
};

/// What the start publishes for the health card.
// uses-cert: stamp GOLD 99C5-FB36-3B64-C401
struct StartStatus {
    /// Whether the start found Wi-Fi credentials.
    boot::CredentialPresenceCell wifiPresence;
    /// Whether the network stack started.
    boot::NetworkStackStatusCell stackStatus;
    /// Whether a return to the safe image failed.
    boot::SafeReturnStatusCell safeReturn;
};

// uses-cert: stamp GOLD 0281-4DBB-00DE-648E
struct MaintenanceGuard {
    /// Builds the guard and the presence it reads, over the board clock.
    MaintenanceGuard(const boot::IResetHistory& resets,
                     const core::IMonotonicClock& clock);

    /// Monotonic clock of the board, the one of the link.
    const core::IMonotonicClock& clock;
    /// Counts the wrong passwords and spaces the attempts.
    ble_maint::BruteForceGuard guard;
    /// Tells whether someone is at the board.
    ble_maint::PhysicalPresence presence;
};

// uses-cert: stamp GOLD E2BE-8B4D-3E87-09FA
struct Maintenance {
    /// Builds the maintenance pieces over the storage, the persistence and
    /// the board clock.
    Maintenance(StorageSeams& storage, Persistence& persistence, Link& link);

    /// Stores of the password and of the Wi-Fi credentials.
    MaintenanceStores stores;
    /// Crypto of the password record.
    MaintenanceCrypto crypto;
    /// Guard against password guessing.
    MaintenanceGuard guarding;
    /// HTTP route that sets or changes the BLE password.
    ble_maint::BlePasswordEndpoint passwordEndpoint;
    /// Where the BLE is: written by its service, read by the health card.
    boot::BleStatusCell bleStatus;
    /// What the start found and published: read by the health card.
    StartStatus start;
    /// Joins with newly saved credentials, on the Wi-Fi task.
    boot::SavedCredentialsJoin rejoin;
};

/// The Bluetooth module as the rest of the board sees it: where it is, the
/// member of the health card that shows it, and its two routes.
// uses-cert: stamp GOLD 98BF-A177-0886-4458
struct Bluetooth {
    /// Builds the routes over the cells.
    Bluetooth() noexcept;

    /// Where the module is, written by its service.
    boot::BtStatusCell status;
    /// The "bt" member of the health card.
    boot::BtHealthSection section{status};
    /// Where bt-pair leaves the request for the task of the module.
    bt1058::BtPairRequestCell pairRequest;
    /// The A2DP state and the pairing window, written by the service.
    bt1058::BtLinkStateCell link;
    /// GET /api/bt/status.
    bt1058::BtStatusEndpoint statusEndpoint;
    /// POST /api/bt/pair.
    bt1058::BtPairEndpoint pairEndpoint;
};

/// State of the running image, the progress of its confirmation and the
/// stable boot write, which the confirm task shares with the consent route
/// and the health card.
// uses-cert: stamp GOLD 3AF0-CEF6-9388-823B
struct ConsentGate {
    /// Read-only state of the running image.
    boot_shell::IdfBootStateQuery image;
    /// Readiness published by the confirm task.
    boot::ConfirmProgress progress{image};
    /// Write that marks the boot as stable.
    boot::StabilityRecord stability{};
};

/// What the confirmation of the image waits for, and how it is shown and
/// given: the analog-on window, the consent, its route and its health member.
// uses-cert: stamp GOLD CC37-55E4-C7C3-2F5D
struct Confirmation {
    /// Builds the confirmation over the storage seams, the board clock and
    /// the analog gate.
    Confirmation(StorageSeams& storage, const core::IMonotonicClock& clock,
                 const platform::AnalogGate& analogGate);

    /// Consent of this boot, kept in RAM only.
    boot::RamConfirmConsent consent;
    /// Analog view of the gate: on only while the analog pins may be used.
    analog_views::AnalogGateView analog;
    /// Continuous analog-on time of this boot.
    boot::AnalogOnWindow window;
    /// Image state and progress of the confirmation.
    ConsentGate gate;
    /// The "confirm" member of the health card.
    boot::ConfirmSection section;
    /// Route that gives and takes back the consent.
    boot::ConsentEndpoint endpoint;
};

/// HTTP side: the bridge the health route reads through, the three endpoints
/// and the server that serves them.
// uses-cert: stamp GOLD 94BC-8DD0-0A8B-16F6
struct Web {
    /// Builds the endpoints and the server over the radio seams and the
    /// foundations: persistence, the roaming whose update state wraps the
    /// upload sink, the maintenance route and the health sections.
    Web(Foundations& base, RadioSeams& radio);

    /// Health source the route reads; bound once the health source exists.
    boot_shell::HealthBridge bridge;
    /// Members of the health route the web side holds.
    HealthMembers members;
    /// Health route, read-only, with the members the app requires.
    boot::HealthEndpoint healthEndpoint;
    /// Recovery route.
    boot::RecoveryEndpoint recoveryEndpoint;
    /// Firmware upload route.
    boot::OtaEndpoint upload;
    /// HTTP server with the boot routes.
    boot_shell::HttpServer server;
};

/// Groups the decisions of the boot are built over, passed as one object.
// uses-cert: stamp GOLD 66FB-5E61-A3C5-83E1
struct SupervisionParts {
    /// ESP-IDF seams of the storage, which the image state is read through.
    StorageSeams& storage;
    /// Flash-backed state of the boot.
    Persistence& persistence;
    /// Station and loopback pieces.
    Link& link;
    /// HTTP side.
    Web& web;
    /// Self-test of the board.
    Diagnostics& diagnostics;
    /// Roaming between the nodes of the network.
    Roaming& roaming;
    /// Maintenance: the credentials the boot uses come from here.
    Maintenance& maintenance;
};

/// Decisions of the boot: the health source, the application, the stop
/// condition of the loops, the confirm task and the Wi-Fi sampling task.
// uses-cert: stamp GOLD B03E-3FD2-FBC8-2DB9
struct Supervision {
    /// Builds the decisions over the parts they are given and over what the
    /// confirmation waits for.
    Supervision(SupervisionParts parts, Confirmation& confirmation);

    /// Read-only state of the running image, which gives the confirmed flag.
    boot_shell::IdfBootStateQuery image;
    /// Health of the board, read by the health route and the confirm policy.
    boot_shell::BoardHealthSource health;
    /// Application that runs the start order and decides on the image.
    boot::Application app;
    /// Stop condition of the confirm loop: the board never stops it.
    boot_shell::PermanentRun run;
    /// Confirm loop, started as a task of the system.
    boot_shell::ConfirmTask confirm;
    /// The join with saved credentials, then the station and the roaming.
    boot::PeriodicPair wifiWork;
    /// Wi-Fi sampling loop, its own supervised task: it joins again a lost
    /// link, whatever the confirm task is doing.
    boot_shell::PeriodicTask wifiTask;
};

/// The three groups of ESP-IDF seams, built first and kept for the whole
/// boot.
// uses-cert: stamp GOLD 83DD-6EBA-8316-69DD
struct Seams {
    /// Storage seams.
    StorageSeams storage;
    /// Radio seams.
    RadioSeams radio;
    /// Time and task seams.
    TimeSeams time;
};

/// The groups every other group stands on: persistence, link, roaming,
/// maintenance, Bluetooth, platform and confirmation.
// uses-cert: stamp GOLD 685A-385C-C5A1-0D25
struct Foundations {
    /// Builds the groups every other group stands on, over the seams.
    explicit Foundations(Seams& seams);

    /// Flash-backed state of the boot.
    Persistence persistence;
    /// Station and loopback pieces.
    Link link;
    /// Roaming between the nodes of the network.
    Roaming roaming;
    /// Maintenance: password, Wi-Fi credentials and the route that sets them.
    Maintenance maintenance;
    /// Bluetooth module: its status and its health section.
    Bluetooth bluetooth;
    /// Analog gate, I2C bus, charger and EEPROM.
    PlatformSide platform;
    /// What the confirmation of the image waits for.
    Confirmation confirmation;
};

/// What the BLE maintenance is built over, passed as one object.
// uses-cert: stamp GOLD 992D-3D4B-EF15-54F4
struct BleSideParts {
    /// Password store, Wi-Fi credential sink and guard of the maintenance.
    Maintenance& maintenance;
    /// Bluetooth module: the status command shows where it is.
    const Bluetooth& bluetooth;
    /// Health source of the status and recovery endpoint the BLE reuses.
    Web& web;
    /// The station, to choose the advertising.
    Link& link;
    /// Run condition, monitor and clock of the tasks.
    Supervision& supervision;
};

/// BLE maintenance: its endpoints, router, service and task.
// uses-cert: stamp GOLD BD9C-2040-1915-3E14
struct BleSide {
    /// Builds the BLE maintenance over the parts it is given.
    explicit BleSide(const BleSideParts& parts);

    /// wifi-set command: stores new production credentials.
    ble_maint::WifiSetEndpoint wifiSet;
    /// status command: the compact status, over the health source.
    ble_maint::CompactStatusEndpoint status;
    /// Runs the four admitted commands and refuses the rest.
    ble_maint::BleCommandRouter router;
    /// Admits new sessions according to the failed ones.
    ble_maint::SessionGate gate;
    /// NimBLE and protocomm.
    ble_shell::IdfBleTransport transport;
    /// Decides whether the BLE runs, and how it advertises.
    ble_maint::BleService service;
    /// Task that ticks the service, supervised by the heartbeat monitor.
    boot_shell::PeriodicTask task;
};

/// The whole board, built in dependency order. It lives in the frame of the
/// entry point, which parks instead of returning.
// uses-cert: stamp GOLD BC69-7DEF-6822-BB5E
struct Board {
    /// Builds every group over the seams it holds.
    Board();

    /// ESP-IDF seams.
    Seams seams;
    /// Persistence, link, roaming and maintenance.
    Foundations base;
    /// HTTP side.
    Web web;
    /// Self-test of the board.
    Diagnostics diagnostics;
    /// Decisions of the boot and the confirm task.
    Supervision supervision;
    /// Services task: charge keeper, power monitor and analog preset.
    Services services;
    /// BLE maintenance access.
    BleSide ble;
};

/// Runs the boot: NVS first (never erased), then the start order, which
/// records the boot before anything else, then the boot checks and the
/// confirm task, unless the boot went to the safe image; in minimal mode the
/// checks and the confirm task are left out.
void runBoot(Board& board);

}  // namespace firmware
