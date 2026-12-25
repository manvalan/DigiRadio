// uses-cert: stamp-file GOLD DD2A-FB5F-FBCF-E142
/// @file
/// Construction of the test rigs: each one wires its members in order.

#include "board_rigs.hpp"

#include "shell_test_constants.hpp"

#include "boot/application.hpp"

namespace boot_shell_test {

/// The upload path writes through the sink and boots through the control.
// uses-cert: stamp GOLD 2314-C3B8-953C-9731
ServerRig::ServerRig(boot_shell::IEspOtaApi& ota, boot::ISlotTable& table)
    : sink(ota, table),
      upload(table, sink, control, power),
      server(http, boot_shell::ServerEndpoints{
                  routes.health, routes.recovery, upload,
                  routes.maintenance, kMaintenancePath,
                  routes.consent})
{
}

/// The history logs every call; the guard decides over it.
// uses-cert: stamp GOLD 3A25-98C7-0C16-3E52
RecordRig::RecordRig()
    : history(log), guard(history, boot::kMaxAbnormalResets)
{
}

/// Nothing set: the link is down and the clock reads zero.
RuntimeRig::RuntimeRig() = default;

// uses-cert: stamp GOLD FE64-2C3E-2072-5A23
NetworkRig::NetworkRig(fakes::CallLog& log)
    : stack(log), credentials(log), wifi(log), listener(log), waysIn(log)
{
}

/// The application over the fakes, the guard and the real server control.
// uses-cert: stamp GOLD 374C-8BC5-92B6-2C0B
AppRig::AppRig(AppWiring wiring)
    : button(wiring.records.log, boot::ButtonLevel::Released),
      recoveryDelay(wiring.records.log),
      safe(wiring.records.log),
      network(wiring.records.log),
      application(boot::Services{
          wiring.records.guard,
          boot::RecoveryServices{button, recoveryDelay, wiring.table,
                                 wiring.server.control, safe.status,
                                 {wiring.records.history,
                                  wiring.records.brownoutLog,
                                  wiring.records.brownouts},
                                 {safe.slot, safe.note}},
          boot::NetworkServices{network.stack, network.credentials,
                                network.wifi, network.listener,
                                network.presence, network.stackStatus},
          health,
          wiring.selfTest,
          conditions.conditions(), network.waysIn})
{
    conditions.analog.powerOn();
    static_cast<void>(conditions.consent.grant());
}

}  // namespace boot_shell_test
