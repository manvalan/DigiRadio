// uses-cert: stamp-file GOLD C326-3FF1-9C29-B284
/// @file
/// Composition root of the boot path: the ESP-IDF seams, the boot classes and
/// the order in which they are wired. Each group is built from the groups
/// before it, so every reference outlives the object that holds it.
#pragma once

#include "boot/application.hpp"
#include "boot/boot_loop_guard.hpp"
#include "boot/health_endpoint.hpp"
#include "boot/heartbeat_monitor.hpp"
#include "boot/ota_activity_sink.hpp"
#include "boot/ota_endpoint.hpp"
#include "boot/periodic_compose.hpp"
#include "boot/recovery_endpoint.hpp"
#include "boot/roaming_service.hpp"
#include "boot_shell/board_health_source.hpp"
#include "boot_shell/clock_adapter.hpp"
#include "boot_shell/confirm_task.hpp"
#include "boot_shell/delay_adapter.hpp"
#include "boot_shell/esp_wifi_roaming.hpp"
#include "boot_shell/health_bridge.hpp"
#include "boot_shell/health_probe.hpp"
#include "boot_shell/http_server.hpp"
#include "boot_shell/idf_boot_button.hpp"
#include "boot_shell/idf_boot_control.hpp"
#include "boot_shell/idf_boot_state_query.hpp"
#include "boot_shell/idf_clock_api.hpp"
#include "boot_shell/idf_delay_api.hpp"
#include "boot_shell/idf_gpio_api.hpp"
#include "boot_shell/idf_http_api.hpp"
#include "boot_shell/idf_nvs_api.hpp"
#include "boot_shell/idf_ota_api.hpp"
#include "boot_shell/idf_ota_sink.hpp"
#include "boot_shell/idf_reset_api.hpp"
#include "boot_shell/idf_roaming_api.hpp"
#include "boot_shell/idf_restart_api.hpp"
#include "boot_shell/idf_slot_table.hpp"
#include "boot_shell/idf_task_api.hpp"
#include "boot_shell/idf_wifi_api.hpp"
#include "boot_shell/nvs_reset_history.hpp"
#include "boot_shell/periodic_task.hpp"
#include "boot_shell/permanent_run.hpp"
#include "boot_shell/task_constants.hpp"
#include "boot_shell/safe_wifi_credentials.hpp"
#include "boot_shell/self_test_runner.hpp"
#include "boot_shell/wifi_station.hpp"

namespace firmware {

/// ESP-IDF seams of the storage: OTA partitions, NVS, reset cause, restart.
// uses-cert: stamp GOLD B601-C11E-ABFA-A24F
struct StorageSeams {
    /// OTA partition calls.
    boot_shell::IdfOtaApi ota;
    /// NVS calls.
    boot_shell::IdfNvsApi nvs;
    /// Reset cause of the chip.
    boot_shell::IdfResetApi reset;
    /// Restart of the chip.
    boot_shell::IdfRestartApi restart;
};

/// ESP-IDF seams of the radio and of the pins: GPIO, Wi-Fi, HTTP server.
// uses-cert: stamp GOLD A90E-6990-78D9-57BB
struct RadioSeams {
    /// BOOT pin.
    boot_shell::IdfGpioApi gpio;
    /// Wi-Fi station.
    boot_shell::IdfWifiApi wifi;
    /// HTTP server.
    boot_shell::IdfHttpApi http;
    /// Link, scan and move of the station.
    boot_shell::IdfRoamingApi roaming;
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
// uses-cert: stamp GOLD FED8-B136-7641-0039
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
// uses-cert: stamp GOLD 4090-7473-C4BE-E8DB
struct Link {
    /// Builds the link over the radio and time seams.
    Link(RadioSeams& radio, TimeSeams& time);

    /// Wi-Fi station.
    boot_shell::WifiStation station;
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
// uses-cert: stamp GOLD 4DE2-2491-62F1-55CB
struct Roaming {
    /// Builds the roaming over the radio seams, the station and the sink of
    /// the firmware image.
    Roaming(RadioSeams& radio, boot_shell::WifiStation& station,
            boot::IOtaSink& sink);

    /// Tells whether an update is being received: wraps the sink.
    boot::OtaActivitySink update;
    /// Roaming interface of the core over the seam.
    boot_shell::EspWifiRoaming radio;
    /// Looks at the signal and moves to a better node.
    boot::RoamingService service;
    /// The service, at most once in every roaming poll period.
    boot::ThrottledPeriodic poll;
    /// What the Wi-Fi task runs: the station, then the throttled service.
    boot::PeriodicPair loop;
};

/// HTTP side: the bridge the health route reads through, the three endpoints
/// and the server that serves them.
// uses-cert: stamp GOLD F660-140F-988C-2EB0
struct Web {
    /// Builds the endpoints and the server over the persistence, the radio
    /// and the roaming whose update state wraps the upload sink.
    Web(Persistence& persistence, RadioSeams& radio, Roaming& roaming);

    /// Health source the route reads; bound once the health source exists.
    boot_shell::HealthBridge bridge;
    /// Health route, read-only.
    boot::HealthEndpoint healthEndpoint;
    /// Recovery route.
    boot::RecoveryEndpoint recoveryEndpoint;
    /// Firmware upload route.
    boot::OtaEndpoint upload;
    /// HTTP server with the three routes.
    boot_shell::HttpServer server;
};

/// Self-test of the board, built over the storage, the link and the state.
// uses-cert: stamp GOLD F285-BA9B-3BF1-7F78
struct Diagnostics {
    /// Builds the self-test over the seams and the boot state.
    Diagnostics(StorageSeams& storage, Persistence& persistence, Link& link);

    /// Self-test runner that the confirm policy reads.
    boot_shell::SelfTestRunner checks;
};

/// Groups the decisions of the boot are built over, passed as one object.
// uses-cert: stamp GOLD E1C0-9104-DFD0-61D2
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
};

/// Decisions of the boot: the health source, the application, the stop
/// condition of the loops, the confirm task and the Wi-Fi sampling task.
// uses-cert: stamp GOLD BEA6-801E-F7E2-EAE5
struct Supervision {
    /// Builds the decisions over the parts they are given.
    explicit Supervision(SupervisionParts parts);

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

/// The whole board, built in dependency order. It lives in the frame of the
/// entry point, which parks instead of returning.
// uses-cert: stamp GOLD 73DA-EDD7-EB6F-EEE4
struct Board {
    /// Builds every group over the seams it holds.
    Board();

    /// ESP-IDF seams.
    Seams seams;
    /// Flash-backed state of the boot.
    Persistence persistence;
    /// Station and loopback pieces.
    Link link;
    /// Roaming between the nodes of the network.
    Roaming roaming;
    /// HTTP side.
    Web web;
    /// Self-test of the board.
    Diagnostics diagnostics;
    /// Decisions of the boot and the confirm task.
    Supervision supervision;
};

/// Runs the boot: NVS first (never erased), then the start order, which
/// records the boot before anything else, then the boot checks and the
/// confirm task, unless the boot went to the safe image.
void runBoot(Board& board);

}  // namespace firmware
