// uses-cert: stamp-file GOLD DD79-7828-FE57-EAF3
/// @file
/// Groups of fakes and real boot-shell classes that the host tests of the
/// board wire together. Each group keeps its members in dependency order.
#pragma once

#include <cstdint>

#include "../boot_core/fake_update_power.hpp"
#include "../boot_core/brownout_fakes.hpp"
#include "../boot_core/fakes.hpp"
#include "../boot_core/fakes_io.hpp"
#include "boot/application.hpp"
#include "boot/boot_constants.hpp"
#include "boot/boot_loop_guard.hpp"
#include "boot/heartbeat_monitor.hpp"
#include "boot/ota_endpoint.hpp"
#include "boot_shell/health_probe.hpp"
#include "boot_shell/http_server.hpp"
#include "boot_shell/idf_ota_sink.hpp"
#include "boot_shell/self_test_runner.hpp"
#include "fake_boot_parts.hpp"
#include "fake_esp_http_api.hpp"
#include "fake_esp_nvs_api.hpp"
#include "fake_timing_apis.hpp"

namespace boot_shell_test {

/// The fake endpoints behind the routes that are not the upload.
// uses-cert: stamp GOLD B8D1-0E2C-192F-4996
struct RouteFakes {
    /// Answers the health route.
    FakeEndpoint health;
    /// Answers the recovery route.
    FakeEndpoint recovery;
    /// Answers the maintenance route.
    FakeEndpoint maintenance;
    /// Answers the consent route.
    FakeEndpoint consent;
};

/// Server side of the board: the HTTP server with its three routes, over the
/// OTA seam and the slot table of the fixture.
// uses-cert: stamp GOLD 9687-61B0-2309-FCA8
class ServerRig {
public:
    /// Builds the upload path over the given OTA seam and slot table.
    ServerRig(boot_shell::IEspOtaApi& ota, boot::ISlotTable& table);

    /// Fake HTTP seam the server registers its routes on.
    FakeEspHttpApi http;
    /// Fake endpoints answering the health, recovery and maintenance routes.
    RouteFakes routes;
    /// Fake control that records the selections and confirmations.
    FakeBootControl control;
    /// Real sink writing through the OTA seam.
    boot_shell::IdfOtaSink sink;
    /// Power for an update: always enough here.
    fakes::FakeUpdatePower power;
    /// Real upload endpoint over the slot table, sink, control and power.
    boot::OtaEndpoint upload;
    /// Real HTTP server with the three boot routes.
    boot_shell::HttpServer server;
};

/// Reset history and guard, with the call log every fake writes to.
// uses-cert: stamp GOLD 5BD4-1ADC-06C6-4B23
class RecordRig {
public:
    /// Builds the guard over the history, which writes to the shared log.
    RecordRig();

    /// Call log every fake of the group writes to.
    fakes::CallLog log;
    /// Fake reset history, logging to the shared call log.
    fakes::FakeResetHistory history;
    /// Real guard over the fake history.
    boot::BootLoopGuard guard;
    /// Fake persistent brownout counter.
    fakes::FakeBrownoutLog brownoutLog;
    /// Count of this boot.
    boot::BrownoutTally brownouts;
};

/// Board runtime: the storage, the link, the clock and the heartbeats.
// uses-cert: stamp GOLD 781C-4C7C-52CE-6993
class RuntimeRig {
public:
    /// Builds an empty runtime: no link, no time passed, no task beating.
    RuntimeRig();

    /// Fake storage of the board.
    FakeEspNvsApi nvs;
    /// Fake Wi-Fi station, down until the test brings it up.
    FakeStation station;
    /// Fake clock that moves only when the test or a delay moves it.
    FakeTimeline clock;
    /// Heartbeat monitor of the board, empty until a task registers.
    boot::HeartbeatMonitor monitor;
};

/// What the application rig is wired to, passed as one object.
// uses-cert: stamp GOLD D26C-4E3A-1EC1-21DA
struct AppWiring {
    /// Records of the board: the guard and the shared call log.
    RecordRig& records;
    /// Server side: its control and the upload path.
    ServerRig& server;
    /// Slot table the recovery path reads.
    boot::ISlotTable& table;
    /// Self-test source the application reads.
    boot::ISelfTestSource& selfTest;
};

/// Fakes of the network start, writing to the shared call log.
// uses-cert: stamp GOLD A174-B16D-246D-5D06
struct NetworkRig {
    /// Builds the fakes over the log.
    explicit NetworkRig(fakes::CallLog& log);

    /// Fake network stack.
    fakes::FakeNetworkStack stack;
    /// Fake source of the stored Wi-Fi credentials.
    fakes::FakeCredentialSource credentials;
    /// Fake Wi-Fi station.
    fakes::FakeWifi wifi;
    /// Fake HTTP listener.
    fakes::FakeHttpListener listener;
    /// Where the start publishes the presence of the credentials.
    boot::CredentialPresenceCell presence;
    /// Where the start publishes a stack that did not start.
    boot::NetworkStackStatusCell stackStatus;
    /// Stored ways into the board: some, unless a test says otherwise.
    fakes::FakeWaysIn waysIn;
};

/// Application over the rigs: the services of the boot path, with fake
/// button, delay, credentials, station and listener on the shared log.
// uses-cert: stamp GOLD 286B-0B46-C50B-26B9
class AppRig {
public:
    /// Builds the application over the wiring it is given.
    explicit AppRig(AppWiring wiring);

    /// Fake health source the application reads.
    fakes::FakeHealthSource health;
    /// Analog view on since the start and consent given, at construction.
    fakes::FakeConfirmation conditions;
    /// Fake BOOT button, released.
    fakes::FakeButton button;
    /// Fake delay of the recovery window.
    fakes::FakeDelay recoveryDelay;
    /// Where the start publishes a failed return to the safe image.
    boot::SafeReturnStatusCell safeReturn;
    /// Fakes of the network start.
    NetworkRig network;
    /// Real application over the fakes and the real guard and server.
    boot::Application application;
};

}  // namespace boot_shell_test
