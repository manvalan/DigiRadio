// uses-cert: stamp-file GOLD 0C8B-3FB4-1BBC-0716
/// @file
/// Construction of the boot path groups, in dependency order, and the start
/// of the boot once every group exists.

#include "wiring.hpp"

#include <array>

#include "boot/wifi_roam_constants.hpp"
#include "firmware_constants.hpp"

namespace firmware {

namespace {

/// Collaborators of the Wi-Fi sampling task: the station and the roaming are
/// its work, and it beats in the monitor of the link.
// uses-cert: stamp GOLD 6B84-03A3-6C07-4733
boot_shell::PeriodicParts wifiParts(Link& link, Roaming& roaming,
                                    const boot::IRunCondition& run)
{
    return boot_shell::PeriodicParts{roaming.loop, link.monitor, link.clock,
                                     link.delay, run};
}

/// Live sources of the health: clock, station, server, heartbeats and the
/// link and the roaming service.
// uses-cert: stamp GOLD D60C-3129-04D6-2D83
boot_shell::LiveSources liveSources(const SupervisionParts& parts)
{
    return boot_shell::LiveSources{
        parts.link.clock, parts.link.station, parts.web.server,
        parts.link.monitor, parts.roaming.radio, parts.roaming.service,
        parts.maintenance.bleStatus};
}

/// Records of the health: guard, history, slots, image state and what the
/// start published.
// uses-cert: stamp GOLD B585-C796-8EF7-FB4A
boot_shell::RecordSources recordSources(
    const SupervisionParts& parts, const boot::IBootStateQuery& image)
{
    return boot_shell::RecordSources{
        parts.persistence.guard, parts.persistence.history,
        parts.persistence.table, image,
        parts.maintenance.start.wifiPresence,
        parts.maintenance.start.stackStatus};
}

/// Collaborators of the network start: the stack, the stored credentials,
/// the station and the server.
// uses-cert: stamp GOLD A10D-E5EB-A14D-4507
boot::NetworkServices networkServices(const SupervisionParts& parts)
{
    return boot::NetworkServices{
        parts.link.network, parts.maintenance.stores.credentials,
        parts.link.station, parts.web.server,
        parts.maintenance.start.wifiPresence,
        parts.maintenance.start.stackStatus};
}

/// Identity, size and period of the Wi-Fi sampling task.
// uses-cert: stamp GOLD 9F11-01EF-0378-DAF9
boot_shell::PeriodicPlan wifiPlan()
{
    return boot_shell::PeriodicPlan{
        boot_shell::kWifiTaskId, boot_shell::kWifiTaskName,
        boot_shell::kWifiTaskStackWords, boot_shell::kWifiTaskPriority,
        boot_shell::kWifiSamplePeriodMs};
}

/// Identity, size and period of the BLE maintenance task.
// uses-cert: stamp GOLD E5C8-6378-9D64-C4C9
boot_shell::PeriodicPlan blePlan()
{
    return boot_shell::PeriodicPlan{
        boot_shell::kBleTaskId, boot_shell::kBleTaskName,
        boot_shell::kBleTaskStackWords, boot_shell::kBleTaskPriority,
        boot_shell::kBleSamplePeriodMs};
}

/// Sections of the health card. A refused list leaves the card without
/// them: the health route must answer in any case.
// uses-cert: stamp GOLD 7C63-9C4C-EA7E-95DD
boot::HealthSections healthSections(const boot::IHealthSection& recovery)
{
    const std::array<const boot::IHealthSection*, 1> list{&recovery};
    return boot::HealthSections::create(list).value_or(
        boot::HealthSections{});
}

}  // namespace

/// The state is built from the seams it reads and writes through.
// uses-cert: stamp GOLD 0F81-8B87-0692-0F18
Persistence::Persistence(StorageSeams& storage, RadioSeams& radio)
    : table(storage.ota),
      control(storage.ota, storage.restart),
      sink(storage.ota, table),
      history(storage.reset, storage.nvs),
      guard(history, boot::kMaxAbnormalResets),
      credentials(storage.nvs),
      button(radio.gpio)
{
}

/// The link is built over the radio and time seams; the confirm loop starts
/// its task through the same task seam.
// uses-cert: stamp GOLD 17C8-AEC3-7793-D50A
Link::Link(RadioSeams& radio, TimeSeams& time)
    : station(radio.wifi),
      network(radio.netif),
      probe(radio.http),
      clock(time.clock),
      delay(time.delay),
      tasks(time.tasks)
{
}

/// The roaming reads the station through the seam; it never moves while an
/// update is being received.
// uses-cert: stamp GOLD 4891-E43E-C93E-E36C
Roaming::Roaming(RadioSeams& radio, boot_shell::WifiStation& station,
                 boot::IOtaSink& sink)
    : update(sink),
      radio(radio.roaming),
      service(this->radio, update),
      poll(service, boot::kRoamPollMs),
      loop(station, poll)
{
}

/// The web side reads the health through the bridge, bound later by the
/// supervision that builds the health source.
// uses-cert: stamp GOLD 22AA-36DF-2F41-1255
Web::Web(Persistence& persistence, RadioSeams& radio, Roaming& roaming,
         Maintenance& maintenance)
    : recoverySection(maintenance.start.safeReturn),
      healthEndpoint(bridge, boot::BuildInfo{kFirmwareName},
                     healthSections(recoverySection)),
      recoveryEndpoint(persistence.table, persistence.control),
      upload(persistence.table, roaming.update, persistence.control),
      server(radio.http,
             boot_shell::ServerEndpoints{
                  healthEndpoint, recoveryEndpoint, upload,
                  maintenance.passwordEndpoint, ble_maint::kBlePasswordPath})
{
}

/// The self-test reads the same storage, link and state as the boot does.
// uses-cert: stamp GOLD 9D60-C858-6E91-2CBE
Diagnostics::Diagnostics(StorageSeams& storage, Persistence& persistence,
                         Link& link)
    : checks(boot_shell::SelfTestInputs{storage.nvs, link.station, link.probe,
                                        link.monitor, link.clock,
                                        persistence.guard, persistence.table})
{
}

/// The health source is bound to the bridge of the web side, so that the
/// health route answers from the same source the confirm policy reads.
// uses-cert: stamp GOLD 131B-DDCE-8F44-9BB4
Supervision::Supervision(SupervisionParts parts)
    : image(parts.storage.ota),
      health(liveSources(parts),
             recordSources(parts, image)),
      app(boot::Services{
          parts.persistence.guard,
          boot::RecoveryServices{parts.persistence.button, parts.link.delay,
                                 parts.persistence.table,
                                 parts.persistence.control,
                                 parts.maintenance.start.safeReturn},
          networkServices(parts),
          health, parts.diagnostics.checks}),
      run(),
      confirm(parts.link.tasks,
              boot_shell::ConfirmTaskParts{
                  app, parts.link.monitor, parts.link.clock,
                  parts.link.delay, run}),
      wifiTask(parts.link.tasks, wifiParts(parts.link, parts.roaming, run),
               wifiPlan())
{
    parts.web.bridge.bind(health);
}

/// The stores read and write through the NVS seam, in the namespaces of the
/// production firmware; the safe credentials come after the production ones.
// uses-cert: stamp GOLD 3131-B0D0-0542-356F
MaintenanceStores::MaintenanceStores(StorageSeams& storage,
                                     const boot::IWifiCredentialSource& safe)
    : passwordBlobs(storage.nvs, boot_shell::kBleMaintNamespace),
      wifiBlobs(storage.nvs, boot_shell::kWifiProdNamespace),
      passwords(passwordBlobs),
      wifi(wifiBlobs),
      credentials(wifi, safe)
{
}

/// The crypto pieces have no state; the factory and the check use them.
// uses-cert: stamp GOLD F64B-4590-044B-6605
MaintenanceCrypto::MaintenanceCrypto()
    : factory(srp, hasher, random), check(hasher)
{
}

/// The presence reads the reset history of the boot guard.
// uses-cert: stamp GOLD 16EB-FE0A-30C5-A2C4
MaintenanceGuard::MaintenanceGuard(const boot::IResetHistory& resets)
    : presence(resets)
{
}

/// The password route works over the stores, the crypto and the guard.
// uses-cert: stamp GOLD 0FE4-AD0D-455D-0D47
Maintenance::Maintenance(StorageSeams& storage, Persistence& persistence)
    : stores(storage, persistence.credentials),
      guarding(persistence.history),
      passwordEndpoint(ble_maint::PasswordEndpointParts{
          stores.passwords, crypto.factory, crypto.check, guarding.guard,
          guarding.presence, guarding.clock})
{
}

/// The groups every other group stands on, in dependency order.
// uses-cert: stamp GOLD 166E-E300-B436-D9BB
Foundations::Foundations(Seams& seams)
    : persistence(seams.storage, seams.radio),
      link(seams.radio, seams.time),
      roaming(seams.radio, link.station, persistence.sink),
      maintenance(seams.storage, persistence)
{
}

/// The BLE status reads the health source of the web side; the safe restart is
/// its recovery endpoint; new credentials go to the production namespace.
// uses-cert: stamp GOLD 54B4-A5DA-122A-C929
BleSide::BleSide(const BleSideParts& parts)
    : wifiSet(parts.maintenance.stores.wifi),
      status(parts.web.bridge, boot::BuildInfo{kFirmwareName},
             parts.maintenance.start.safeReturn),
      router(ble_maint::BleEndpoints{status, wifiSet,
                                     parts.web.recoveryEndpoint}),
      gate(parts.maintenance.guarding.guard,
           parts.maintenance.guarding.clock),
      transport(router, gate),
      service(ble_maint::BleServiceParts{parts.maintenance.stores.passwords,
                                         transport, parts.link.station,
                                         gate,
                                         parts.maintenance.bleStatus}),
      task(parts.link.tasks,
           boot_shell::PeriodicParts{service, parts.link.monitor,
                                     parts.link.clock, parts.link.delay,
                                     parts.supervision.run},
           blePlan())
{
}

/// Builds the groups in the order they depend on each other.
// uses-cert: stamp GOLD DD7F-4B45-82F3-828B
Board::Board()
    : base(seams),
      web(base.persistence, seams.radio, base.roaming, base.maintenance),
      diagnostics(seams.storage, base.persistence, base.link),
      supervision(SupervisionParts{seams.storage, base.persistence, base.link,
                                   web, diagnostics, base.roaming,
                                   base.maintenance}),
      ble(BleSideParts{base.maintenance, web, base.link, supervision})
{
}

/// Initialises the NVS storage. It never erases: a storage that cannot start
/// is reported by the NVS self-test, and the boot goes on without it.
// uses-cert: stamp GOLD C053-822F-921E-6699
void initStorage(StorageSeams& storage)
{
    static_cast<void>(storage.nvs.initialize());
}

/// Runs the start order, then reads the slots once, runs the boot checks and
/// starts the Wi-Fi, BLE and confirm tasks. They start only when the boot
/// stays in this image; in minimal mode there are no checks and no confirm
/// task.
// uses-cert: stamp GOLD 0875-D131-ECAD-13FC
void runBoot(Board& board)
{
    initStorage(board.seams.storage);
    const auto outcome = board.supervision.app.startOrder();
    if (!outcome || *outcome == boot::StartOutcome::SafeRequested) {
        return;
    }
    static_cast<void>(board.supervision.wifiTask.start());
    static_cast<void>(board.ble.task.start());
    static_cast<void>(board.supervision.health.refreshSlotFacts());
    if (*outcome == boot::StartOutcome::MinimalMode) {
        return;
    }
    board.diagnostics.checks.runBootChecks();
    static_cast<void>(board.supervision.confirm.start());
}

}  // namespace firmware
