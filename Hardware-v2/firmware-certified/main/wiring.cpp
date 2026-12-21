// uses-cert: stamp-file GOLD 18D6-E618-9E06-105E
/// @file
/// Construction of the boot path groups, in dependency order, and the start
/// of the boot once every group exists.

#include "wiring.hpp"

#include "firmware_constants.hpp"

namespace firmware {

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

/// The web side reads the health through the bridge, bound later by the
/// supervision that builds the health source.
// uses-cert: stamp GOLD 9FC6-AE98-7F97-3B73
Web::Web(Persistence& persistence, RadioSeams& radio)
    : healthEndpoint(bridge, boot::BuildInfo{kFirmwareName}),
      recoveryEndpoint(persistence.table, persistence.control),
      upload(persistence.table, persistence.sink, persistence.control),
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
// uses-cert: stamp GOLD 2574-E664-BB07-28A5
Supervision::Supervision(SupervisionParts parts)
    : image(parts.storage.ota),
      health(boot_shell::LiveSources{parts.link.clock, parts.link.station,
                                     parts.web.server, parts.link.monitor},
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
                  app, parts.diagnostics.checks, parts.link.monitor,
                  parts.link.clock, parts.link.delay, run})
{
    parts.web.bridge.bind(health);
}

/// Builds the groups in the order they depend on each other.
// uses-cert: stamp GOLD F79A-B71C-4EBF-796C
Board::Board()
    : persistence(seams.storage, seams.radio),
      link(seams.radio, seams.time),
      web(persistence, seams.radio),
      diagnostics(seams.storage, persistence, link),
      supervision(SupervisionParts{seams.storage, persistence, link, web,
                                   diagnostics})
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
/// starts the confirm task. The confirm task starts only when the boot
/// continued in this image.
// uses-cert: stamp GOLD 93FB-EC5B-8F96-B72F
void runBoot(Board& board)
{
    initStorage(board.seams.storage);
    const auto outcome = board.supervision.app.startOrder();
    if (!outcome || *outcome == boot::StartOutcome::SafeRequested) {
        return;
    }
    static_cast<void>(board.supervision.health.refreshSlotFacts());
    board.diagnostics.checks.runBootChecks();
    static_cast<void>(board.supervision.confirm.start());
}

}  // namespace firmware
