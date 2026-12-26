// uses-cert: stamp-file GOLD 7689-EDBA-3775-080D
/// @file
/// Groups of fakes and real boot-shell classes that the host tests of the
/// board wire together. Each group keeps its members in dependency order.
#pragma once

#include <cstdint>

#include "../boot_core/fake_update_power.hpp"
#include "../boot_core/brownout_fakes.hpp"
#include "../boot_core/fake_safe_switch_note.hpp"
#include "../boot_core/fakes.hpp"
#include "../boot_core/fakes_io.hpp"
#include "boot/application.hpp"
#include "boot/boot_constants.hpp"
#include "boot/boot_loop_guard.hpp"
#include "boot/heartbeat_monitor.hpp"
#include "boot/install_status.hpp"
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
// uses-cert: stamp GOLD EC7A-20CB-2BF7-216C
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
// uses-cert: stamp GOLD 8AFE-2999-DDCC-75E0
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
// uses-cert: stamp GOLD 87C1-96BA-DA3C-0331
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
    /// Where the installer of the recovery image is; it never started.
    boot::InstallStatusCell install;
};

/// Board runtime: the storage, the link, the clock and the heartbeats.
// uses-cert: stamp GOLD C58E-8A70-5547-D136
class RuntimeRig {
public:
    /// Builds an empty runtime: no link, no time passed, no task beating.
    RuntimeRig();

    /// Fake storage of the board.
    FakeEspNvsApi nvs;
    /// Fake Wi-Fi station, down until the test brings it up.
    FakeStation station;
    /// Status of the network stack the self-test reads, up from the start.
    boot::NetworkStackStatusCell network;
    /// Fake clock that moves only when the test or a delay moves it.
    FakeTimeline clock;
    /// Heartbeat monitor of the board, empty until a task registers.
    boot::HeartbeatMonitor monitor;
};

/// What the application rig is wired to, passed as one object.
// uses-cert: stamp GOLD 10F8-8087-693A-16E9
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

/// Where the start publishes, as the health card reads it.
// uses-cert: stamp GOLD 6C10-E106-961B-F6D0
struct StartCells {
    /// Where the start publishes the presence of the credentials.
    boot::CredentialPresenceCell presence;
    /// Where the start publishes a stack that did not start.
    boot::NetworkStackStatusCell stackStatus;
};

/// Fakes of the network start, writing to the shared call log.
// uses-cert: stamp GOLD 73E3-5027-743F-B7CA
struct NetworkRig : StartCells {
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
    /// What starts with the network.
    fakes::FakeNetworkUpStart wifiTask;
    /// Stored ways into the board: some, unless a test says otherwise.
    fakes::FakeWaysIn waysIn;
};

/// What the return to the safe image publishes, takes and notes.
// uses-cert: stamp GOLD 03CC-CAFE-167A-CA1D
struct SafeReturnCells {
    /// The note logs its writes on the given log.
    // uses-cert: stamp GOLD 31DA-FE20-AD57-5EF1
    explicit SafeReturnCells(fakes::CallLog& log) noexcept : note(log) {}

    /// Where the start publishes a failed return to the safe image.
    boot::SafeReturnStatusCell status;
    /// Who has the safe slot.
    boot::SafeSlotArbiter slot;
    /// Note of the last switch.
    fakes::FakeSafeSwitchNote note;
};

/// Application over the rigs: the services of the boot path, with fake
/// button, delay, credentials, station and listener on the shared log.
// uses-cert: stamp GOLD 778F-8312-860A-DA6B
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
    /// The cells of the return to the safe image.
    SafeReturnCells safe;
    /// Fakes of the network start.
    NetworkRig network;
    /// Real application over the fakes and the real guard and server.
    boot::Application application;
};

}  // namespace boot_shell_test
