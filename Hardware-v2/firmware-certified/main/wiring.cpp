// uses-cert: stamp-file GOLD 9504-8336-9DB2-FB53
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
// uses-cert: stamp GOLD B4EB-4A4A-06F7-5A31
boot_shell::PeriodicParts wifiParts(Link& link, core::IPeriodic& work,
                                    const boot::IRunCondition& run)
{
    return boot_shell::PeriodicParts{work, link.monitor, link.clock,
                                     link.delay, run};
}

/// Live sources of the health: clock, station, server, heartbeats, the link
/// and the published Wi-Fi status.
// uses-cert: stamp GOLD 1C50-B3FF-D03C-6445
boot_shell::LiveSources liveSources(const SupervisionParts& parts)
{
    return boot_shell::LiveSources{
        parts.link.clock, parts.link.station, parts.web.server,
        parts.link.monitor, parts.roaming.radio, parts.roaming.status,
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
// uses-cert: stamp GOLD 418A-4916-5550-B100
boot_shell::PeriodicPlan wifiPlan()
{
    return boot_shell::PeriodicPlan{
        boot_shell::kWifiTaskId, boot_shell::kWifiTaskName,
        boot_shell::kWifiTaskStackWords, boot_shell::kWifiTaskPriority,
        boot_shell::kWifiSamplePeriod};
}

/// Identity, size and period of the BLE maintenance task.
// uses-cert: stamp GOLD 9BFC-4ED9-F65E-C4C3
boot_shell::PeriodicPlan blePlan()
{
    return boot_shell::PeriodicPlan{
        boot_shell::kBleTaskId, boot_shell::kBleTaskName,
        boot_shell::kBleTaskStackWords, boot_shell::kBleTaskPriority,
        boot_shell::kBleSamplePeriod};
}

/// What the confirm cycle reads of the confirmation of the image.
// uses-cert: stamp GOLD A47D-063C-2BE1-EEFC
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
// uses-cert: stamp GOLD B59A-5E7D-F32F-E8CC
boot::HealthSections healthSections(const Foundations& base,
                                    const HealthMembers& members,
                                    const boot::IHealthSection& power)
{
    const auto list = std::to_array<const boot::IHealthSection*>(
        {&base.bluetooth.section, &base.confirmation.section,
         &members.recovery, &members.record, &members.radioSection,
         &members.apSection, &members.services, &power,
         &base.maintenance.start.safeCopy.section});
    static_assert(std::tuple_size_v<decltype(list)> <=
                  boot::kMaxHealthSections);
    return boot::HealthSections::create(list).value_or(
        boot::HealthSections{});
}

/// Every collaborator of the boot path.
// uses-cert: stamp GOLD D71F-82FC-2471-8EA1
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
                                parts.maintenance.start.brownouts}},
        networkServices(parts),
        health,
        parts.diagnostics.peripherals,
        conditionsOf(confirmation),
        parts.maintenance.stores.password.waysIn};
}

}  // namespace

/// The state is built from the seams it reads and writes through.
// uses-cert: stamp GOLD 62C5-F631-860A-9BFC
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
// uses-cert: stamp GOLD 3A54-406B-6D25-E823
Link::Link(RadioSeams& radio, TimeSeams& time)
    : station(radio.wifi, radio.scan.turn),
      network(radio.netif),
      probe(radio.http),
      clock(time.clock),
      delay(time.delay),
      tasks(time.tasks)
{
}

/// The roaming reads the station through the seam; it never moves while an
/// update is being received.
// uses-cert: stamp GOLD 1364-1646-2D8D-9F38
Roaming::Roaming(RadioSeams& radio, boot_shell::WifiStation& station,
                 boot::IOtaSink& sink)
    : update(sink),
      radio(radio.roaming, radio.scan.turn),
      service(this->radio, update, status),
      poll(service, boot::kRoamPoll),
      loop(station, poll)
{
}

/// The identity is read from the app descriptor in flash, so the route
/// never reads it on a request.
// uses-cert: stamp GOLD 297B-8C69-6E1E-34FC
HealthMembers::HealthMembers(const Foundations& base)
    : identity(composition::readRunningImage()),
      recovery(base.maintenance.start.safeReturn,
               base.maintenance.start.brownouts),
      apSection(base.maintenance.start.apState)
{
}

/// The routes read and write the same cells as the service of the module.
// uses-cert: stamp GOLD F4DB-0475-269D-948A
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
// uses-cert: stamp GOLD 3234-D630-757C-113E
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
// uses-cert: stamp GOLD AAC1-B5E4-68D4-FD6E
Web::Web(Foundations& base, RadioSeams& radio)
    : members(base),
      healthEndpoint(bridge, boot::BuildInfo{kFirmwareName},
                     members.identity.source,
                     healthSections(base, members, power)),
      recoveryEndpoint(base.persistence.table, base.persistence.control),
      upload(base.persistence.table, base.roaming.update,
             base.persistence.control, base.roaming.updatePower),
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
// uses-cert: stamp GOLD 93D3-6FFB-B386-C08D
Diagnostics::Diagnostics(const DiagnosticsParts& parts)
    : checks(boot_shell::SelfTestInputs{
          parts.storage.nvs, parts.base.link.station, parts.base.link.probe,
          parts.base.link.monitor, parts.base.link.clock,
          parts.base.persistence.guard, parts.base.persistence.table}),
      peripherals(checks, parts.base.link.clock),
      platformChecks(),
      platformSteps(composition::PlatformStepParts{
          parts.base.platform.charge.boot, parts.base.platform.memory.eeprom,
          platformChecks, parts.identity, parts.base.link.clock})
{
}

/// The health source is bound to the bridge of the web side, so that the
/// health route answers from the same source the confirm policy reads.
// uses-cert: stamp GOLD F459-FAA3-0A16-3FE9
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
// uses-cert: stamp GOLD 7689-7F5C-4F67-66DA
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
// uses-cert: stamp GOLD 79FA-B72B-5CB4-244C
Services::Services(const ServicesParts& parts, const ServicesViews& views)
    : power(parts.platform, parts.storage.nvs, views.power),
      upkeep(parts, views),
      audio(parts, views.analog, upkeep.work),
      loop(power.side, audio.loop,
           {parts.link.clock, audio.services.library.playback,
            power.dispatcher, power.side.control(), power.preference}),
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
                    views.bluetooth, loop.listening.starter},
          ApiStart{views.system, upkeep.longWork})
{
}


/// The groups every other group stands on, in dependency order.
// uses-cert: stamp GOLD 0A8A-C5E9-4C71-AC70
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
// uses-cert: stamp GOLD 7614-4156-B4A2-3746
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
// uses-cert: stamp GOLD 0B82-9D72-325D-2C57
ServicesViews servicesViews(Foundations& base, Web& web, Seams& seams)
{
    return ServicesViews{base.maintenance.start.stackStatus,
                         base.confirmation.analog,
                         SystemSources{base.confirmation,
                                       base.maintenance.stores.sink,
                                       base.roaming.update,
                                       web.recoveryEndpoint,
                                       base.maintenance.start.apState,
                                       seams.radio.scan,
                                       base.maintenance.start.safeCopy.cell},
                         base.confirmation.gate.site.job,
                         base.bluetooth.speaker.ports(),
                         web.power.cell()};
}

}  // namespace

/// Builds the groups in dependency order; the health reads the preference.
// uses-cert: stamp GOLD F817-1EA8-D35F-A64A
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
}

/// Initialises the NVS storage. It never erases: a storage that cannot start
/// is reported by the NVS self-test, and the boot goes on without it.
// uses-cert: stamp GOLD C053-822F-921E-6699
void initStorage(StorageSeams& storage)
{
    static_cast<void>(storage.nvs.initialize());
}

namespace {

/// Opens the I2C bus and attaches it under the drivers; a bus that did not
/// open stays detached, so every driver over it fails with Driver.
// uses-cert: stamp GOLD D65D-3FA0-1EC7-FC61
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
// uses-cert: stamp GOLD A5B8-E370-561C-D141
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
// uses-cert: stamp GOLD 2DA7-6E89-1917-6F8E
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
                   board.base.roaming.update},
        .observers = {&board.diagnostics.power->observers,
                      &board.diagnostics.power->gauge,
                      &services.power.status, &services.power.status,
                      &services.power.status}});
    board.base.roaming.updatePower.attach(services.power.side.battery());
    services.loop.u3.start(board.base.link.clock);
    static_cast<void>(services.task.start());
    static_cast<void>(services.upkeep.longWork.worker.start());
    static_cast<void>(services.api.server.start());
}

}  // namespace

/// Starts the Wi-Fi task. In minimal mode the access point stays dormant:
/// without the API it would have no page to serve.
// uses-cert: stamp GOLD 558C-B48E-A45A-E97A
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
// uses-cert: stamp GOLD 0A36-689D-F0D0-F906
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
