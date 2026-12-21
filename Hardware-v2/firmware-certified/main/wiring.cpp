// uses-cert: stamp-file GOLD 379D-3D50-FDD4-BCFA
/// @file
/// Construction of the boot path groups, in dependency order, and the start
/// of the boot once every group exists.

#include "wiring.hpp"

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
// uses-cert: stamp GOLD 2AE2-F0D2-1F6E-59C6
boot_shell::LiveSources liveSources(const SupervisionParts& parts)
{
    return boot_shell::LiveSources{
        parts.link.clock, parts.link.station, parts.web.server,
        parts.link.monitor, parts.roaming.radio, parts.roaming.service};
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
// uses-cert: stamp GOLD 733A-CFB7-382D-EE6A
Link::Link(RadioSeams& radio, TimeSeams& time)
    : station(radio.wifi),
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
// uses-cert: stamp GOLD B74A-6331-8AB4-CC98
Web::Web(Persistence& persistence, RadioSeams& radio, Roaming& roaming)
    : healthEndpoint(bridge, boot::BuildInfo{kFirmwareName}),
      recoveryEndpoint(persistence.table, persistence.control),
      upload(persistence.table, roaming.update, persistence.control),
      server(radio.http,
             boot_shell::ServerEndpoints{healthEndpoint, recoveryEndpoint,
                                         upload})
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
// uses-cert: stamp GOLD 8FFE-0F39-F58F-3EF5
Supervision::Supervision(SupervisionParts parts)
    : image(parts.storage.ota),
      health(liveSources(parts),
             boot_shell::RecordSources{parts.persistence.guard,
                                       parts.persistence.history,
                                       parts.persistence.table, image}),
      app(boot::Services{
          parts.persistence.guard,
          boot::RecoveryServices{parts.persistence.button, parts.link.delay,
                                 parts.persistence.table,
                                 parts.persistence.control},
          boot::NetworkServices{parts.persistence.credentials,
                                parts.link.station, parts.web.server},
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

/// Builds the groups in the order they depend on each other.
// uses-cert: stamp GOLD 3AFC-72B7-22F1-46AA
Board::Board()
    : persistence(seams.storage, seams.radio),
      link(seams.radio, seams.time),
      roaming(seams.radio, link.station, persistence.sink),
      web(persistence, seams.radio, roaming),
      diagnostics(seams.storage, persistence, link),
      supervision(SupervisionParts{seams.storage, persistence, link, web,
                                   diagnostics, roaming})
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
/// starts the Wi-Fi and confirm tasks. They start only when the boot
/// continued in this image.
// uses-cert: stamp GOLD 5E4B-71A8-EE66-F7A2
void runBoot(Board& board)
{
    initStorage(board.seams.storage);
    const auto outcome = board.supervision.app.startOrder();
    if (!outcome || *outcome == boot::StartOutcome::SafeRequested) {
        return;
    }
    static_cast<void>(board.supervision.wifiTask.start());
    static_cast<void>(board.supervision.health.refreshSlotFacts());
    board.diagnostics.checks.runBootChecks();
    static_cast<void>(board.supervision.confirm.start());
}

}  // namespace firmware
