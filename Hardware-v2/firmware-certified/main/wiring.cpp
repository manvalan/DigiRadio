// uses-cert: stamp-file GOLD FFEF-8F96-760B-60F7
/// @file
/// The boot path groups, built in dependency order, and the start of the boot.

#include "wiring.hpp"

#include "composition/idf_running_image.hpp"

#include <array>
#include <cstddef>
#include <utility>

#include "boot/wifi_roam_constants.hpp"
#include "boot_shell/nvs_namespaces.hpp"
#include "firmware_constants.hpp"
#include "diag_wiring.hpp"
#include "health_wiring.hpp"
#include "radio_wiring.hpp"
#include "services_constants.hpp"
#include "svc_shell/services_shell_constants.hpp"

namespace firmware {

namespace {

/// Collaborators of the Wi-Fi sampling task: its work is given, and it beats
/// in the monitor of the link.
// uses-cert: stamp GOLD A31B-E48A-5D14-BB5E
boot_shell::PeriodicParts wifiParts(Link& link, core::IPeriodic& work,
                                    const boot::IRunCondition& run)
{
    return boot_shell::PeriodicParts{work, link.monitor, link.clock,
                                     link.delay, run};
}

/// Live sources of the health: clock, station, server, heartbeats, the link
/// and the published Wi-Fi status.
// uses-cert: stamp GOLD 29A9-5243-44B4-E383
boot_shell::LiveSources liveSources(const SupervisionParts& parts)
{
    return boot_shell::LiveSources{
        parts.link.clock, parts.link.station, parts.web.server,
        parts.link.monitor, parts.roaming.radio, parts.roaming.status,
        parts.maintenance.bleStatus};
}

/// Records of the health: guard, history, slots, image state and what the
/// start published.
// uses-cert: stamp GOLD 5A62-D9D9-39B7-C3D5
boot_shell::RecordSources recordSources(
    const SupervisionParts& parts, const boot::IBootStateQuery& image)
{
    return boot_shell::RecordSources{
        parts.persistence.guard, parts.persistence.history,
        parts.persistence.table, image,
        parts.maintenance.start.wifiPresence,
        parts.maintenance.start.stackStatus,
        parts.maintenance.start.install};
}

/// Collaborators of the network start: the stack, the stored credentials,
/// the station and the server.
// uses-cert: stamp GOLD 5D11-B530-E14D-4042
boot::NetworkServices networkServices(const SupervisionParts& parts,
                                      boot::INetworkUpStart& wifiTask)
{
    return boot::NetworkServices{
        parts.link.network, parts.maintenance.stores.credentials,
        parts.link.station, parts.web.server,
        parts.maintenance.start.wifiPresence,
        parts.maintenance.start.stackStatus, wifiTask};
}

/// Identity, size and period of the Wi-Fi sampling task.
// uses-cert: stamp GOLD FFB3-2F79-E50D-B97C
boot_shell::PeriodicPlan wifiPlan()
{
    return boot_shell::PeriodicPlan{
        boot_shell::kWifiTaskId, boot_shell::kWifiTaskName,
        boot_shell::kWifiTaskStackWords, boot_shell::kWifiTaskPriority,
        boot_shell::kWifiSamplePeriod};
}

/// Identity, size and period of the BLE maintenance task.
// uses-cert: stamp GOLD C367-0EC5-D705-0A1B
boot_shell::PeriodicPlan blePlan()
{
    return boot_shell::PeriodicPlan{
        boot_shell::kBleTaskId, boot_shell::kBleTaskName,
        boot_shell::kBleTaskStackWords, boot_shell::kBleTaskPriority,
        boot_shell::kBleSamplePeriod};
}

/// What the confirm cycle reads of the confirmation of the image.
// uses-cert: stamp GOLD 0856-C49A-AB48-5892
boot::ConfirmConditions conditionsOf(Confirmation& confirmation)
{
    return boot::ConfirmConditions{confirmation.analog,
                                   confirmation.gate.window,
                                   confirmation.consent,
                                   confirmation.gate.progress,
                                   confirmation.gate.stability,
                                   confirmation.siteHook,
                                   confirmation.gate.fallback.restart};
}

/// Every collaborator of the boot path.
// uses-cert: stamp GOLD 7CE5-A817-0D54-1D0F
boot::Services bootServices(const SupervisionParts& parts,
                            boot::IHealthSource& health,
                            Confirmation& confirmation,
                            boot::INetworkUpStart& wifiTask)
{
    return boot::Services{
        parts.persistence.guard,
        boot::RecoveryServices{parts.persistence.button, parts.link.delay,
                               parts.persistence.table,
                               parts.persistence.boot.control,
                               parts.maintenance.start.safeReturn,
                               {parts.persistence.history,
                                parts.persistence.history,
                                parts.maintenance.start.brownouts},
                               {parts.roaming.guard.safeSlot,
                                parts.persistence.boot.switchNote}},
        networkServices(parts, wifiTask),
        health,
        parts.diagnostics.peripherals,
        conditionsOf(confirmation),
        parts.maintenance.stores.password.waysIn};
}

/// What the API takes of the start: the system views, the long worker,
/// the filesystem with its format port, and the analog domain.
// uses-cert: stamp GOLD CE4E-860D-089A-9A6B
ApiStart apiStartOf(const ServicesViews& views, UpkeepSide& upkeep,
                    ServicesLoop& loop)
{
    return ApiStart{views.system, upkeep.longWork, loop.fs,
                    loop.fs.files.format, views.analog};
}

}  // namespace

/// The state is built from the seams it reads and writes through.
// uses-cert: stamp GOLD DC00-E998-DDF5-516F
Persistence::Persistence(StorageSeams& storage, RadioSeams& radio)
    : table(storage.ota),
      boot(storage.ota, storage.restart, storage.nvs),
      sink(storage.ota, table),
      history(storage.reset, storage.nvs, storage.app),
      guard(history, boot::kMaxAbnormalResets),
      credentials(storage.nvs),
      button(radio.gpio)
{
}

/// The link is built over the radio and time seams; the confirm loop starts
/// its task through the same task seam.
// uses-cert: stamp GOLD F4DF-2974-FC71-7F4F
Link::Link(RadioSeams& radio, TimeSeams& time)
    : station(radio.wifi, radio.scan.turn),
      network(radio.netif),
      probe(radio.http),
      clock(time.clock),
      delay(time.delay),
      tasks(time.tasks)
{
}

/// The identity is read from the app descriptor in flash, so the route
/// never reads it on a request.
// uses-cert: stamp GOLD 4F7E-49C7-F64C-01AC
HealthMembers::HealthMembers(const Foundations& base)
    : identity(composition::readRunningImage()),
      recovery(base.maintenance.start.safeReturn,
               base.maintenance.start.brownouts,
               base.persistence.boot.restartPending,
               {base.persistence.boot.switchNote,
                base.maintenance.start.install}),
      apSection(base.maintenance.start.apState)
{
}

/// The web side reads the health through the bridge, bound later by the
/// supervision that builds the health source.
// uses-cert: stamp GOLD 340F-3158-1EB8-F07F
Web::Web(Foundations& base, RadioSeams& radio)
    : members(base),
      healthEndpoint(bridge, boot::BuildInfo{kFirmwareName},
                     members.identity.source,
                     healthSections(base, members, power)),
      recoveryEndpoint(base.persistence.table, base.persistence.boot.control,
                       base.maintenance.start.install,
                       {base.roaming.guard.safeSlot,
                        base.persistence.boot.switchNote}),
      upload(base.persistence.table, base.roaming.guard.sink,
             base.persistence.boot.control, base.roaming.guard.power),
      server(radio.http,
             boot_shell::ServerEndpoints{
                 healthEndpoint, recoveryEndpoint, upload,
                 base.maintenance.passwordEndpoint,
                 ble_maint::kBlePasswordPath, base.confirmation.endpoint,
                 {&base.bluetooth.views.statusEndpoint,
                  &base.bluetooth.views.pairEndpoint}})
{
}

/// The self-test reads the same storage, link and state as the boot does;
/// the platform steps record into their checks and into the identity.
// uses-cert: stamp GOLD 10A2-FFEE-E927-0206
Diagnostics::Diagnostics(const DiagnosticsParts& parts)
    : checks(boot_shell::SelfTestInputs{
          parts.storage.nvs, parts.base.link.station,
          {parts.base.link.probe,
           boot::NetworkUpGate{parts.base.maintenance.start.stackStatus}},
          parts.base.link.monitor, parts.base.link.clock,
          parts.base.persistence.guard,
          {parts.base.persistence.table,
           parts.base.maintenance.start.install}}),
      peripherals(checks, parts.base.link.clock),
      platformChecks(),
      platformSteps(composition::PlatformStepParts{
          parts.base.platform.charge.boot, parts.base.platform.memory.eeprom,
          platformChecks, parts.identity, parts.base.link.clock})
{
}

/// The health source is bound to the bridge of the web side, so that the
/// health route answers from the same source the confirm policy reads.
// uses-cert: stamp GOLD 8995-37FB-6F03-DD19
Supervision::Supervision(SupervisionParts parts, Confirmation& confirmation,
                         boot_shell::SharedScan& shared)
    : image(parts.storage.ota),
      health(liveSources(parts),
             recordSources(parts, image)),
      run(),
      wifi{WifiWork(WifiWorkParts{parts.link, parts.maintenance,
                                  parts.roaming, parts.persistence,
                                  parts.storage.nvs, shared}),
           boot_shell::PeriodicTask(
               parts.link.tasks,
               wifiParts(parts.link, wifi.work.all, run), wifiPlan())},
      app(bootServices(parts, health, confirmation, wifi.starter)),
      confirm(parts.link.tasks,
              boot_shell::ConfirmTaskParts{
                  app, parts.link.monitor, parts.link.clock,
                  parts.link.delay, run})
{
    parts.web.bridge.bind(health);
    parts.web.members.identity.source.bind(parts.diagnostics.peripherals);
}

namespace {

/// The radio ports the playing routes read, over the late ports and the
/// update state that refuses the writes of the jobs.
// uses-cert: stamp GOLD 69F9-031E-C849-26E8
RadioReadPorts readPortsOf(RadioLatePorts& late,
                           const ServicesViews& views) noexcept
{
    return RadioReadPorts{late.scan,    late.signal,      late.curve,
                          late.crystal, late.calibration, views.system.update};
}

}  // namespace

/// The task beats in the link monitor and ticks the power side.
// uses-cert: stamp GOLD A63D-C518-9B14-22E4
Services::Services(const ServicesParts& parts, const ServicesViews& views)
    : power(parts.platform, parts.storage.nvs, views),
      upkeep(parts, views),
      audio(parts, views.analog, upkeep.work, views.system.update),
      loop({parts.link, views.system, power.side, audio.loop, power.wifiSleep},
           listenPartsOf(parts.link.clock, audio, power, views),
           sleepSourcesOf(audio, views.analog)),
      task(parts.link.tasks,
           boot_shell::PeriodicParts{loop.work, parts.link.monitor,
                                     parts.link.clock, parts.link.delay,
                                     parts.run},
           boot_shell::PeriodicPlan{kServicesTaskId, kServicesTaskName,
                                    kServicesTaskStackWords,
                                    kServicesTaskPriority,
                                    svc_shell::kServicesPeriod}),
      radio(parts, views, loop.fs),
      api(parts, power,
          PlayPorts{audio.ports.listener.tuner, audio.ports.listener.audio,
                    readPortsOf(radio.late, views), soundPortsOf(audio),
                    stationPortsOf(audio, parts.link.clock),
                    views.bluetooth, loop.listening.controls(loop.sleep.desk)},
          apiStartOf(views, upkeep, loop))
{
}

/// The groups every other group stands on, in dependency order.
// uses-cert: stamp GOLD 33C4-BDF4-ED3C-9394
Foundations::Foundations(Seams& seams)
    : persistence(seams.storage, seams.radio),
      link(seams.radio, seams.time),
      roaming(seams.radio, link.station, persistence.sink),
      maintenance(seams.storage, persistence, link, roaming.guard.busy),
      bluetooth(seams.storage.nvs, link.clock, link.delay),
      platform(persistence.boot.restartPending),
      confirmation(seams.storage, link.clock, platform.gate)
{
    seams.radio.wifi.watch(maintenance.start.stackStatus);
}

/// The uptime clock starts at the boot: the boot window counts from zero.
// uses-cert: stamp GOLD C4F2-6CE2-3E0A-6921
BleSessions::BleSessions(Maintenance& maintenance, const boot::IWifi& station)
    : gate(maintenance.guarding.guard, maintenance.guarding.clock),
      window(ble_maint::BleWindowSources{station, gate,
                                         maintenance.stores.bleWindow},
             core::Instant<core::ms>{core::Delay<core::ms>{0}})
{
}

/// The BLE status reads the health source of the web side; the safe restart is
/// its recovery endpoint; new credentials are stored for production and
/// announced to the Wi-Fi task.
// uses-cert: stamp GOLD C0B6-E0FF-455D-CE67
BleSide::BleSide(const BleSideParts& parts)
    : wifiSet(parts.maintenance.stores.sink, parts.busy),
      status(parts.web.bridge, boot::BuildInfo{kFirmwareName},
             parts.bluetooth.status, parts.maintenance.start.safeReturn),
      router(ble_maint::BleEndpoints{status, wifiSet,
                                     parts.web.recoveryEndpoint}),
      sessions(parts.maintenance, parts.link.station),
      transport(router, sessions.gate),
      service(ble_maint::BleServiceParts{
          parts.maintenance.stores.password.records, transport,
          sessions.window, sessions.gate, parts.maintenance.bleStatus,
          parts.web.members.record}),
      task(parts.link.tasks,
           boot_shell::PeriodicParts{service, parts.link.monitor,
                                     parts.link.clock, parts.link.delay,
                                     parts.supervision.run},
           blePlan())
{
}

namespace {

/// What the power side reads of the groups built before it.
// uses-cert: stamp GOLD 77CC-1174-4E6A-7CD7
PowerViews powerViewsOf(Foundations& base, Web& web, RadioSeams& radio)
{
    return PowerViews{web.power.cell(), base.persistence.boot.restartPending,
                      base.bluetooth.cells.speakerListening,
                      base.roaming.guard.power, radio.wifiDriver.powerSave()};
}

/// What the services read of the groups built before them.
// uses-cert: stamp GOLD 8A42-9992-FCB1-4DA0
ServicesViews servicesViews(Foundations& base, Web& web, Seams& seams)
{
    return ServicesViews{base.maintenance.start.stackStatus,
                         base.confirmation.analog,
                         SystemSources{base.confirmation,
                                       base.maintenance.stores.sink,
                                       base.roaming.guard.busy,
                                       web.recoveryEndpoint,
                                       base.maintenance.start.apState,
                                       seams.radio.scan,
                                       base.maintenance.start.safeCopy.cell},
                         base.confirmation.gate.site.job,
                         base.bluetooth.speaker.ports(),
                         powerViewsOf(base, web, seams.radio),
                         RecoveryViews{base.persistence.table,
                                       base.persistence.boot.control,
                                       base.roaming.guard.claim,
                                       base.maintenance.start.install,
                                       base.roaming.guard.safeSlot}};
}

}  // namespace

/// Builds the groups in dependency order; then binds what the health reads.
// uses-cert: stamp GOLD 80BC-5760-F8C4-C5D4
Board::Board()
    : base(seams),
      web(base, seams.radio),
      diagnostics(DiagnosticsParts{seams.storage, base,
                                   web.members.identity.cache}),
      supervision(SupervisionParts{seams.storage, base.persistence, base.link,
                                   web, diagnostics, base.roaming,
                                   base.maintenance},
                  base.confirmation, seams.radio.scan),
      services(ServicesParts{base.platform, seams.storage, base.link,
                             supervision.run, seams.radio.http, diagnostics,
                             web.members.identity.cache},
               servicesViews(base, web, seams)),
      access(BleSideParts{base.maintenance, base.bluetooth, web, base.link,
                          supervision, base.roaming.guard.busy},
             base, web, supervision.run)
{
    web.power.bindPreference(services.power.preference);
    web.power.bindListening(services.loop.listening.keeper, base.link.clock);
    web.members.bound.button.bind(services.loop.button.job);
    web.members.bound.dsp.bind(services.audio.dsp.exchange.snapshot);
}

/// Initialises the NVS storage. It never erases: a storage that cannot start
/// is reported by the NVS self-test, and the boot goes on without it.
// uses-cert: stamp GOLD 41D7-9D22-6139-242E
void initStorage(StorageSeams& storage)
{
    static_cast<void>(storage.nvs.initialize());
}

namespace {

/// Opens the I2C bus and attaches it under the drivers; a bus that did not
/// open stays detached, so every driver over it fails with Driver.
// uses-cert: stamp GOLD 6666-797C-DB44-A804
void openI2cBus(BusSide& bus)
{
    bus.opened.emplace(platform_shell::I2cBusPins{});
    if (bus.opened->result) {
        bus.late.attach(*bus.opened->result);
    }
}

/// Opens the bus, loads the declared battery (an unreadable one stays No),
/// runs the platform steps and registers their checks. A refused
/// registration makes the peripheral summary fail; the boot goes on.
// uses-cert: stamp GOLD 16E3-1BED-C869-4D1A
void runPlatformSteps(Board& board)
{
    openI2cBus(board.base.platform.bus);
    Diagnostics& diagnostics = board.diagnostics;
    power_shell::NvsBatteryFitment& fitment = board.services.power.fitment;
    static_cast<void>(fitment.load());
    const power::BatteryFitted fitted = fitment.fitted();
    diagnostics.peripherals.start(fitted);
    diagnostics.platformSteps.run();
    diagnostics.power.emplace(fitted);
    diagnostics.power->charger.onSafeConfig(
        diagnostics.platformSteps.startup(),
        board.base.platform.charge.charger.identity(),
        board.base.link.clock.now());
    registerPeripheralChecks(diagnostics);
    static_cast<void>(diagnostics.peripherals.add(
        diag::PeripheralCheck::Bt, board.base.bluetooth.views.check));
    static_cast<void>(diagnostics.peripherals.add(
        diag::PeripheralCheck::FlashU3, board.services.loop.u3.check));
    registerRadioChecks(board);
    registerDspCheck(board);
}

/// Builds the power side from the charger start-up, starts the services task
/// that ticks it and hands the API to the port that adds its routes once the
/// network is up. The guard let the boot continue. U3 is looked at before
/// that task, which watches it. The alert line is made an input first: R11
/// pulls it up. A failed rejection gets the mute before confirm starts.
// uses-cert: stamp GOLD BE84-8283-0C18-C411
void startServices(Board& board)
{
    static_cast<void>(board.base.platform.charge.alertPin.releaseToHighZ());
    Services& services = board.services;
    board.base.confirmation.gate.fallback.quiet.attach(
        services.audio.dsp.exchange.sources.mute);
    services.power.side.start(composition::StartFacts{
        .charge = power::ChargeSafety::fromBoot(
            board.diagnostics.platformSteps.startup()),
        .guard = boot::GuardAction::ContinueBoot,
        .cutoff = cutoffPortsOf(services.audio, board.base.roaming.guard.busy,
                                services.loop.desk),
        .observers = {&board.diagnostics.power->observers,
                      &board.diagnostics.power->gauge,
                      &services.api.board.electrical.observer,
                      &services.power.status, &services.power.status}});
    board.base.roaming.guard.power.attach(services.power.side.battery());
    services.loop.start(board.base.link, board.supervision.run);
    static_cast<void>(services.task.start());
    static_cast<void>(services.upkeep.longWork.worker.start());
    board.supervision.wifi.starter.serveApp(
        {services.api.server, board.base.maintenance.start.stackStatus});
}

/// The confirm task, the end of the boot for the analog preset and, from
/// there on, the BOOT button and the USB.
// uses-cert: stamp GOLD E0EB-AB06-E4E4-2B23
void completeBoot(Board& board)
{
    static_cast<void>(board.supervision.confirm.start());
    static_cast<void>(board.services.power.side.markBootComplete(
        board.base.link.clock.now()));
    board.services.loop.button.job.start(board.base.persistence.button);
    board.access.usb.start();
}

}  // namespace

/// Runs the start order, which starts the Wi-Fi task, then reads the slots
/// once, runs the boot checks and starts the BLE, services and confirm
/// tasks. They start only when the boot stays in this image; in minimal mode
/// there are no checks, no services, so the charge stays off, and no confirm
/// task.
// uses-cert: stamp GOLD 9E43-7C38-5E0D-665E
void runBoot(Board& board)
{
    board.diagnostics.analogGate.onBootSafe(
        board.base.platform.gate.bootSafe(),
        board.base.platform.memory.clock.nowMs());
    initStorage(board.seams.storage);
    board.base.persistence.boot.noteRollback();
    runPlatformSteps(board);
    const auto outcome = board.supervision.app.startOrder();
    if (!outcome || *outcome == boot::StartOutcome::SafeRequested) {
        return;
    }
    static_cast<void>(board.access.ble.task.start());
    static_cast<void>(board.supervision.health.refreshSlotFacts());
    if (*outcome == boot::StartOutcome::MinimalMode) {
        return;
    }
    board.diagnostics.checks.runBootChecks();
    startAudio(board);
    startServices(board);
    completeBoot(board);
}

}  // namespace firmware
