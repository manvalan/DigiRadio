// uses-cert: stamp-file GOLD 6CC6-85FA-CE81-AFCA
/// @file
/// Construction of the boot path groups, in dependency order, and the start
/// of the boot once every group exists.

#include "wiring.hpp"

#include "composition/idf_running_image.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <utility>

#include "boot/wifi_roam_constants.hpp"
#include "boot_shell/nvs_namespaces.hpp"
#include "firmware_constants.hpp"
#include "radio_wiring.hpp"
#include "services_constants.hpp"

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
// uses-cert: stamp GOLD E341-A748-3911-ED19
boot::ConfirmConditions conditionsOf(Confirmation& confirmation)
{
    return boot::ConfirmConditions{confirmation.analog, confirmation.window,
                                   confirmation.consent,
                                   confirmation.gate.progress,
                                   confirmation.gate.stability};
}

/// Members the components add to the health card. The list cannot be
/// refused: each section has its own name, not one of the card's.
// uses-cert: stamp GOLD 8F8E-0266-8567-6EF0
boot::HealthSections healthSections(const Foundations& base,
                                    const HealthMembers& members)
{
    const auto list = std::to_array<const boot::IHealthSection*>(
        {&base.bluetooth.section, &base.confirmation.section,
         &members.recovery, &members.record, &members.radioSection});
    return boot::HealthSections::create(list).value_or(
        boot::HealthSections{});
}

/// The routes of the application API: diagnostics and analog are composed;
/// the others answer not_composed until their stage.
// uses-cert: stamp GOLD D845-1705-1AD0-74A2
net_shell::ApiEndpoints routesOf(ApiSide& api)
{
    boot::IEndpoint& none = api.notComposed;
    return net_shell::ApiEndpoints{
        .tuner = {api.tuner.status, api.tuner.services, api.tuner.tune,
                  api.tuner.play, api.tuner.seek, none},
        .audioProfile = none,
        .stations = {none, none, none, none, none},
        .diag = api.diag,
        .analog = {api.analog.on, api.analog.off, api.analog.autoOn,
                   api.analog.autoOff},
        .dspEeprom = none};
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
// uses-cert: stamp GOLD 316E-1DC1-04C2-BEC3
Roaming::Roaming(RadioSeams& radio, boot_shell::WifiStation& station,
                 boot::IOtaSink& sink)
    : update(sink),
      radio(radio.roaming),
      service(this->radio, update, status),
      poll(service, boot::kRoamPoll),
      loop(station, poll)
{
}

/// The identity is read from the app descriptor in flash, so the route
/// never reads it on a request.
// uses-cert: stamp GOLD B46F-2862-CCA2-03A6
HealthMembers::HealthMembers(const Foundations& base)
    : identity(composition::readRunningImage()),
      recovery(base.maintenance.start.safeReturn)
{
}

/// The web side reads the health through the bridge, bound later by the
/// supervision that builds the health source.
// uses-cert: stamp GOLD BA0E-2CA1-0D1C-1EB1
Web::Web(Foundations& base, RadioSeams& radio)
    : members(base),
      healthEndpoint(bridge, boot::BuildInfo{kFirmwareName}, members.identity,
                     healthSections(base, members)),
      recoveryEndpoint(base.persistence.table, base.persistence.control),
      upload(base.persistence.table, base.roaming.update,
             base.persistence.control),
      server(radio.http,
             boot_shell::ServerEndpoints{
                 healthEndpoint, recoveryEndpoint, upload,
                 base.maintenance.passwordEndpoint,
                 ble_maint::kBlePasswordPath, base.confirmation.endpoint})
{
}

/// The self-test reads the same storage, link and state as the boot does;
/// the platform steps record into their checks and into the identity.
// uses-cert: stamp GOLD 39ED-5455-2CF5-69CB
Diagnostics::Diagnostics(const DiagnosticsParts& parts)
    : checks(boot_shell::SelfTestInputs{
          parts.storage.nvs, parts.base.link.station, parts.base.link.probe,
          parts.base.link.monitor, parts.base.link.clock,
          parts.base.persistence.guard, parts.base.persistence.table}),
      peripherals(checks, parts.base.link.clock),
      platformChecks(),
      platformSteps(composition::PlatformStepParts{
          parts.base.platform.charge.boot, parts.base.platform.memory.eeprom,
          platformChecks, parts.identity})
{
}

/// The health source is bound to the bridge of the web side, so that the
/// health route answers from the same source the confirm policy reads.
// uses-cert: stamp GOLD E7F6-2C96-9C8B-2510
Supervision::Supervision(SupervisionParts parts, Confirmation& confirmation)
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
          health, parts.diagnostics.peripherals,
          conditionsOf(confirmation)}),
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

/// The stores read and write through the NVS seam; the side is built over
/// the platform drivers and touches nothing until the start.
// uses-cert: stamp GOLD 0286-9EE6-8570-604B
PowerStores::PowerStores(PlatformSide& platform, boot_shell::IEspNvsApi& nvs)
    : fitment(nvs),
      preference(nvs),
      dispatcher(),
      side(composition::PowerParts{.charger = platform.charge.charger,
                                   .gauge = platform.charge.gauge,
                                   .alert = platform.charge.alert,
                                   .fitment = fitment,
                                   .gate = platform.gate,
                                   .preference = preference},
           dispatcher)
{
}

/// The task beats in the link monitor and ticks the power side.
// uses-cert: stamp GOLD E630-F144-A599-2471
Services::Services(const ServicesParts& parts, const ServicesViews& views)
    : power(parts.platform, parts.storage.nvs),
      mdns(views.stack),
      work(power.side, mdns.paced),
      task(parts.link.tasks,
           boot_shell::PeriodicParts{work, parts.link.monitor,
                                     parts.link.clock, parts.link.delay,
                                     parts.run},
           boot_shell::PeriodicPlan{kServicesTaskId, kServicesTaskName,
                                    kServicesTaskStackWords,
                                    kServicesTaskPriority, kServicesPeriod}),
      radio(parts, views.analog),
      api(parts, power, radio.tuner)
{
}

/// The name is read from the station address once the stack runs.
// uses-cert: stamp GOLD 9BCB-11F8-D85D-226D
MdnsSide::MdnsSide(const boot::NetworkStackStatusCell& stack) noexcept
    : announcement(api, mac, stack),
      paced(announcement, kMdnsRetryPeriod)
{
}

/// Power on and off go to the control; the automatic power-on to the
/// stored preference.
// uses-cert: stamp GOLD A506-F308-CA3F-8D6C
AnalogRoutes::AnalogRoutes(const api::AnalogPowerPorts& power,
                           const api::AnalogAutoPorts& automatic) noexcept
    : on(power, api::AnalogSwitch::On),
      off(power, api::AnalogSwitch::Off),
      autoOn(automatic, api::AnalogSwitch::On),
      autoOff(automatic, api::AnalogSwitch::Off)
{
}

/// The diagnostics read the self-test, the peripherals and the identity;
/// the analog routes the power side; the server takes every route.
// uses-cert: stamp GOLD A0C5-76D1-DD51-3D91
ApiSide::ApiSide(const ServicesParts& parts, PowerStores& power,
                 api::ITunerControl& tuner)
    : diagSource(composition::DiagSources{parts.diagnostics.checks,
                                          parts.diagnostics.peripherals,
                                          parts.identity}),
      diag(diagSource, gate),
      analog(api::AnalogPowerPorts{power.dispatcher, power.side.control(),
                                   parts.link.clock, gate},
             api::AnalogAutoPorts{power.dispatcher, power.preference, gate}),
      tuner(tuner, gate),
      server(parts.http, routesOf(*this))
{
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
// uses-cert: stamp GOLD 2DD4-6A31-099A-5948
MaintenanceGuard::MaintenanceGuard(const boot::IResetHistory& resets,
                                   const core::IMonotonicClock& clock)
    : clock(clock), presence(resets)
{
}

/// The password route works over the stores, the crypto and the guard.
// uses-cert: stamp GOLD 65ED-D53F-A212-EAA3
Maintenance::Maintenance(StorageSeams& storage, Persistence& persistence,
                         const core::IMonotonicClock& clock)
    : stores(storage, persistence.credentials),
      guarding(persistence.history, clock),
      passwordEndpoint(ble_maint::PasswordEndpointParts{
          stores.passwords, crypto.factory, crypto.check, guarding.guard,
          guarding.presence, guarding.clock})
{
}

/// The consent is in RAM and starts Withheld at every boot; the route and
/// the health member read it.
// uses-cert: stamp GOLD FAE1-0F6C-23BF-EDD1
Confirmation::Confirmation(StorageSeams& storage,
                           const core::IMonotonicClock& clock,
                           const platform::AnalogGate& analogGate)
    : analog(analogGate, clock),
      gate{boot_shell::IdfBootStateQuery{storage.ota}},
      section(window, consent, clock, gate.stability),
      endpoint(consent, gate.progress)
{
}

/// The groups every other group stands on, in dependency order.
// uses-cert: stamp GOLD AAD3-EB4A-2DEB-99FA
Foundations::Foundations(Seams& seams)
    : persistence(seams.storage, seams.radio),
      link(seams.radio, seams.time),
      roaming(seams.radio, link.station, persistence.sink),
      maintenance(seams.storage, persistence, link.clock),
      confirmation(seams.storage, link.clock, platform.gate)
{
}

/// The BLE status reads the health source of the web side; the safe restart is
/// its recovery endpoint; new credentials go to the production namespace.
// uses-cert: stamp GOLD AA5D-72B5-1145-5B29
BleSide::BleSide(const BleSideParts& parts)
    : wifiSet(parts.maintenance.stores.wifi),
      status(parts.web.bridge, boot::BuildInfo{kFirmwareName},
             parts.bluetooth.status, parts.maintenance.start.safeReturn),
      router(ble_maint::BleEndpoints{status, wifiSet,
                                     parts.web.recoveryEndpoint}),
      gate(parts.maintenance.guarding.guard,
           parts.maintenance.guarding.clock),
      transport(router, gate),
      service(ble_maint::BleServiceParts{parts.maintenance.stores.passwords,
                                         transport, parts.link.station,
                                         gate, parts.maintenance.bleStatus,
                                         parts.web.members.record}),
      task(parts.link.tasks,
           boot_shell::PeriodicParts{service, parts.link.monitor,
                                     parts.link.clock, parts.link.delay,
                                     parts.supervision.run},
           blePlan())
{
}

/// Builds the groups in the order they depend on each other.
// uses-cert: stamp GOLD 4974-B24E-7334-B137
Board::Board()
    : base(seams),
      web(base, seams.radio),
      diagnostics(DiagnosticsParts{seams.storage, base, web.members.identity}),
      supervision(SupervisionParts{seams.storage, base.persistence, base.link,
                                   web, diagnostics, base.roaming,
                                   base.maintenance},
                  base.confirmation),
      services(ServicesParts{base.platform, seams.storage, base.link,
                             supervision.run, seams.radio.http, diagnostics,
                             web.members.identity},
               ServicesViews{base.maintenance.start.stackStatus,
                             base.confirmation.analog}),
      ble(BleSideParts{base.maintenance, base.bluetooth, web, base.link,
                     supervision})
{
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

/// Opens the bus, reads which checks the declared battery needs, runs the
/// platform steps and registers their checks. A refused registration makes
/// the peripheral summary fail; the boot goes on.
// uses-cert: stamp GOLD A238-F159-9403-5434
void runPlatformSteps(Board& board)
{
    openI2cBus(board.base.platform.bus);
    Diagnostics& diagnostics = board.diagnostics;
    diagnostics.peripherals.start(board.services.power.fitment.fitted());
    diagnostics.platformSteps.run();
    static_cast<void>(diagnostics.peripherals.add(
        diag::PeripheralCheck::Charger, diagnostics.platformChecks.charger));
    static_cast<void>(diagnostics.peripherals.add(
        diag::PeripheralCheck::Eui64, diagnostics.platformChecks.eui64));
    static_cast<void>(diagnostics.peripherals.add(
        diag::PeripheralCheck::AnalogGate, diagnostics.analogGate));
}

/// Builds the power side from the outcome of the charger start-up, then
/// starts the services task that ticks it and adds the API routes to the
/// boot server, which the start order started. The guard let the boot
/// continue.
/// The alert line is made an input first: R11 pulls it up.
// uses-cert: stamp GOLD 6ACC-280C-510B-42AD
void startServices(Board& board)
{
    static_cast<void>(board.base.platform.charge.alertPin.releaseToHighZ());
    Services& services = board.services;
    services.power.side.start(composition::StartFacts{
        .charge = power::ChargeSafety::fromBoot(
            board.diagnostics.platformSteps.startup()),
        .guard = boot::GuardAction::ContinueBoot});
    static_cast<void>(services.task.start());
    static_cast<void>(services.api.server.start());
}

}  // namespace

/// Runs the start order, then reads the slots once, runs the boot checks and
/// starts the Wi-Fi, BLE, services and confirm tasks. They start only when
/// the boot stays in this image; in minimal mode there are no checks, no
/// services, so the charge stays off, and no confirm task.
// uses-cert: stamp GOLD 029B-9C1A-7E9E-E88E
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
    static_cast<void>(board.supervision.wifiTask.start());
    static_cast<void>(board.ble.task.start());
    static_cast<void>(board.supervision.health.refreshSlotFacts());
    if (*outcome == boot::StartOutcome::MinimalMode) {
        return;
    }
    board.diagnostics.checks.runBootChecks();
    startRadio(board);
    startServices(board);
    static_cast<void>(board.supervision.confirm.start());
    static_cast<void>(board.services.power.side.markBootComplete(
        board.base.link.clock.now()));
}

}  // namespace firmware
