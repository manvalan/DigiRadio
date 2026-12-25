// uses-cert: stamp-file GOLD DAF3-AFD9-02F6-DC9A
/// @file
/// The boot path groups, built in dependency order, and the start of the boot.

#include "wiring.hpp"

#include "composition/idf_running_image.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <utility>

#include "boot/wifi_roam_constants.hpp"
#include "boot_shell/nvs_namespaces.hpp"
#include "firmware_constants.hpp"
#include "diag_wiring.hpp"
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
// uses-cert: stamp GOLD 3F8E-D74A-7C36-A80C
boot::NetworkServices networkServices(const SupervisionParts& parts)
{
    return boot::NetworkServices{
        parts.link.network, parts.maintenance.stores.credentials,
        parts.link.station, parts.web.server,
        parts.maintenance.start.wifiPresence,
        parts.maintenance.start.stackStatus};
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

/// Members the components add to the health card. The list cannot be
/// refused: each section has its own name, not one of the card's.
// uses-cert: stamp GOLD 3B24-EB70-2AEB-538B
boot::HealthSections healthSections(const Foundations& base,
                                    const HealthMembers& members,
                                    const boot::IHealthSection& power)
{
    const auto list = std::to_array<const boot::IHealthSection*>(
        {&base.bluetooth.section, &base.confirmation.section,
         &members.recovery, &members.record, &members.radio.section,
         &members.fs, &members.apSection, &members.services, &power,
         &base.maintenance.start.safeCopy.section});
    static_assert(std::tuple_size_v<decltype(list)> <=
                  boot::kMaxHealthSections);
    return boot::HealthSections::create(list).value_or(
        boot::HealthSections{});
}

/// Every collaborator of the boot path.
// uses-cert: stamp GOLD 8630-B15C-6273-93CE
boot::Services bootServices(const SupervisionParts& parts,
                            boot::IHealthSource& health,
                            Confirmation& confirmation)
{
    return boot::Services{
        parts.persistence.guard,
        boot::RecoveryServices{parts.persistence.button, parts.link.delay,
                               parts.persistence.table,
                               parts.persistence.control,
                               parts.maintenance.start.safeReturn,
                               {parts.persistence.history,
                                parts.persistence.history,
                                parts.maintenance.start.brownouts},
                               parts.roaming.guard.safeSlot},
        networkServices(parts),
        health,
        parts.diagnostics.peripherals,
        conditionsOf(confirmation),
        parts.maintenance.stores.password.waysIn};
}

}  // namespace

/// The state is built from the seams it reads and writes through.
// uses-cert: stamp GOLD AAA3-B5B1-A6FD-43F7
Persistence::Persistence(StorageSeams& storage, RadioSeams& radio)
    : table(storage.ota),
      control(storage.ota, storage.restart),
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
// uses-cert: stamp GOLD 85C6-8559-CDAA-2D20
HealthMembers::HealthMembers(const Foundations& base)
    : identity(composition::readRunningImage()),
      recovery(base.maintenance.start.safeReturn,
               base.maintenance.start.brownouts,
               base.maintenance.start.install),
      apSection(base.maintenance.start.apState)
{
}

/// The routes read and write the same cells as the service of the module.
// uses-cert: stamp GOLD D602-CB42-D33A-C061
BtModuleViews::BtModuleViews(const boot::BtStatusCell& status,
                             const bt1058::BtLinkStateCell& link,
                             bt1058::BtPairRequestCell& pairRequest,
                             const core::IMonotonicClock& clock) noexcept
    : statusEndpoint({status, link}),
      pairEndpoint({pairRequest, status}),
      check(status, clock)
{
}

/// The speaker side stands on the same cells, and on the NVS seam.
// uses-cert: stamp GOLD 6BD9-A86D-1C3D-5DD3
Bluetooth::Bluetooth(boot_shell::IEspNvsApi& nvs,
                     const core::IMonotonicClock& clock,
                     boot::IDelay& delay) noexcept
    : views(status, link, pairRequest, clock),
      speaker(BtSpeakerParts{nvs, clock, delay, status, link,
                             {pairRequest, jobs}})
{
}

/// The web side reads the health through the bridge, bound later by the
/// supervision that builds the health source.
// uses-cert: stamp GOLD EC23-93B7-2B64-B20A
Web::Web(Foundations& base, RadioSeams& radio)
    : members(base),
      healthEndpoint(bridge, boot::BuildInfo{kFirmwareName},
                     members.identity.source,
                     healthSections(base, members, power)),
      recoveryEndpoint(base.persistence.table, base.persistence.control,
                       base.maintenance.start.install,
                       base.roaming.guard.safeSlot),
      upload(base.persistence.table, base.roaming.guard.sink,
             base.persistence.control, base.roaming.guard.power),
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
// uses-cert: stamp GOLD BC5E-E8E4-5F91-056F
Diagnostics::Diagnostics(const DiagnosticsParts& parts)
    : checks(boot_shell::SelfTestInputs{
          parts.storage.nvs, parts.base.link.station, parts.base.link.probe,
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
// uses-cert: stamp GOLD 440F-8DB5-D658-E859
Supervision::Supervision(SupervisionParts parts, Confirmation& confirmation)
    : image(parts.storage.ota),
      health(liveSources(parts),
             recordSources(parts, image)),
      app(bootServices(parts, health, confirmation)),
      run(),
      confirm(parts.link.tasks,
              boot_shell::ConfirmTaskParts{
                  app, parts.link.monitor, parts.link.clock,
                  parts.link.delay, run}),
      wifiWork(WifiWorkParts{parts.link, parts.maintenance, parts.roaming,
                             parts.persistence, parts.storage.nvs}),
      wifiTask(parts.link.tasks, wifiParts(parts.link, wifiWork.all, run),
               wifiPlan())
{
    parts.web.bridge.bind(health);
    parts.web.members.identity.source.bind(parts.diagnostics.peripherals);
}

/// The stores read and write through the NVS seam; the side is built over
/// the platform drivers and touches nothing until the start.
// uses-cert: stamp GOLD A2DD-BBAF-D5C3-5284
PowerStores::PowerStores(PlatformSide& platform, boot_shell::IEspNvsApi& nvs,
                         power::PowerStatusCell& cell)
    : fitment(nvs),
      fullCharge(nvs),
      preference(nvs),
      dispatcher(preference),
      side(composition::PowerParts{.charger = platform.charge.charger,
                                   .limit = platform.charge.limit,
                                   .gauge = platform.charge.gauge,
                                   .alert = platform.charge.alert,
                                   .conditions = {fitment,
                                       platform.charge.dieTemperature,
                                       fullCharge},
                                   .gate = platform.gate,
                                   .preference = preference},
           dispatcher),
      status(cell)
{
}

/// The task beats in the link monitor and ticks the power side.
// uses-cert: stamp GOLD DF39-E76A-FB86-8D2A
Services::Services(const ServicesParts& parts, const ServicesViews& views)
    : power(parts.platform, parts.storage.nvs, views.power),
      upkeep(parts, views),
      audio(parts, views.analog, upkeep.work),
      loop({parts.link, views.system, power.side, audio.loop},
           listenPartsOf(parts.link.clock, audio, power, views.system.update),
           sleepSourcesOf(audio, views.analog)),
      task(parts.link.tasks,
           boot_shell::PeriodicParts{loop.work, parts.link.monitor,
                                     parts.link.clock, parts.link.delay,
                                     parts.run},
           boot_shell::PeriodicPlan{kServicesTaskId, kServicesTaskName,
                                    kServicesTaskStackWords,
                                    kServicesTaskPriority,
                                    svc_shell::kServicesPeriod}),
      radio(parts, views.analog),
      api(parts, power,
          PlayPorts{audio.ports.tuner, audio.ports.audio, radio.scan,
                    audio.dsp.exchange.meters.port,
                    stationPortsOf(audio, parts.link.clock),
                    views.bluetooth, loop.listening.controls(loop.sleep.desk)},
          ApiStart{views.system, upkeep.longWork, loop.fs})
{
}

/// The groups every other group stands on, in dependency order.
// uses-cert: stamp GOLD 2934-C988-23C9-DB80
Foundations::Foundations(Seams& seams)
    : persistence(seams.storage, seams.radio),
      link(seams.radio, seams.time),
      roaming(seams.radio, link.station, persistence.sink),
      maintenance(seams.storage, persistence, link),
      bluetooth(seams.storage.nvs, link.clock, link.delay),
      confirmation(seams.storage, link.clock, platform.gate)
{
}

/// The BLE status reads the health source of the web side; the safe restart is
/// its recovery endpoint; new credentials are stored for production and
/// announced to the Wi-Fi task.
// uses-cert: stamp GOLD 5E3C-FBD3-20D4-BE25
BleSide::BleSide(const BleSideParts& parts)
    : wifiSet(parts.maintenance.stores.sink),
      status(parts.web.bridge, boot::BuildInfo{kFirmwareName},
             parts.bluetooth.status, parts.maintenance.start.safeReturn),
      router(ble_maint::BleEndpoints{status, wifiSet,
                                     parts.web.recoveryEndpoint}),
      gate(parts.maintenance.guarding.guard,
           parts.maintenance.guarding.clock),
      transport(router, gate),
      service(ble_maint::BleServiceParts{
          parts.maintenance.stores.password.records, transport,
          parts.link.station, gate, parts.maintenance.bleStatus,
          parts.web.members.record}),
      task(parts.link.tasks,
           boot_shell::PeriodicParts{service, parts.link.monitor,
                                     parts.link.clock, parts.link.delay,
                                     parts.supervision.run},
           blePlan())
{
}

namespace {

/// What the services read of the groups built before them.
// uses-cert: stamp GOLD FA27-3B61-DC62-71AF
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
                         web.power.cell(),
                         RecoveryViews{base.persistence.table,
                                       base.persistence.control,
                                       base.roaming.guard.claim,
                                       base.maintenance.start.install,
                                       base.roaming.guard.safeSlot}};
}

}  // namespace

/// Builds the groups in dependency order; then binds what the health reads.
// uses-cert: stamp GOLD A1ED-28B5-0304-1232
Board::Board()
    : base(seams),
      web(base, seams.radio),
      diagnostics(DiagnosticsParts{seams.storage, base,
                                   web.members.identity.cache}),
      supervision(SupervisionParts{seams.storage, base.persistence, base.link,
                                   web, diagnostics, base.roaming,
                                   base.maintenance},
                  base.confirmation),
      services(ServicesParts{base.platform, seams.storage, base.link,
                             supervision.run, seams.radio.http, diagnostics,
                             web.members.identity.cache},
               servicesViews(base, web, seams)),
      ble(BleSideParts{base.maintenance, base.bluetooth, web, base.link,
                     supervision})
{
    web.power.bindPreference(services.power.preference);
    web.power.bindListening(services.loop.listening.keeper, base.link.clock);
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

/// Builds the power side from the outcome of the charger start-up, then
/// starts the services task that ticks it and adds the API routes to the
/// boot server, which the start order started. The guard let the boot
/// continue. U3 is looked at before the services task, which watches it.
/// The alert line is made an input first: R11 pulls it up. The restart after
/// a failed rejection gets the mute, before the confirm task starts.
// uses-cert: stamp GOLD 0A78-F81E-1D97-C942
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
        .cutoff = {services.audio.services.listening.standby,
                   board.base.roaming.guard.busy, services.loop.desk},
        .observers = {&board.diagnostics.power->observers,
                      &board.diagnostics.power->gauge,
                      &services.power.status, &services.power.status,
                      &services.power.status}});
    board.base.roaming.guard.power.attach(services.power.side.battery());
    services.loop.start(board.base.link, board.supervision.run);
    static_cast<void>(services.task.start());
    static_cast<void>(services.upkeep.longWork.worker.start());
    static_cast<void>(services.api.server.start());
}

}  // namespace

/// Starts the Wi-Fi task. In minimal mode the access point stays dormant:
/// without the API it would have no page to serve.
// uses-cert: stamp GOLD 5BAA-994A-DC9D-F7E6
void startWifi(Supervision& supervision, boot::StartOutcome outcome)
{
    if (outcome != boot::StartOutcome::MinimalMode) {
        supervision.wifiWork.setup.gate.wake();
    }
    static_cast<void>(supervision.wifiTask.start());
}

/// Runs the start order, then reads the slots once, runs the boot checks and
/// starts the Wi-Fi, BLE, services and confirm tasks. They start only when
/// the boot stays in this image; in minimal mode there are no checks, no
/// services, so the charge stays off, and no confirm task.
// uses-cert: stamp GOLD 9946-B0D2-9E1E-47CC
void runBoot(Board& board)
{
    board.diagnostics.analogGate.onBootSafe(
        board.base.platform.gate.bootSafe(),
        board.base.platform.memory.clock.nowMs());
    initStorage(board.seams.storage);
    runPlatformSteps(board);
    const auto outcome = board.supervision.app.startOrder();
    if (!outcome || *outcome == boot::StartOutcome::SafeRequested) {
        return;
    }
    startWifi(board.supervision, *outcome);
    static_cast<void>(board.ble.task.start());
    static_cast<void>(board.supervision.health.refreshSlotFacts());
    if (*outcome == boot::StartOutcome::MinimalMode) {
        return;
    }
    board.diagnostics.checks.runBootChecks();
    startAudio(board);
    startServices(board);
    static_cast<void>(board.supervision.confirm.start());
    static_cast<void>(board.services.power.side.markBootComplete(
        board.base.link.clock.now()));
}

}  // namespace firmware
