// uses-cert: stamp-file GOLD 10EA-6C0F-3B36-125F
/// @file
/// Construction of the test rigs: each one wires its members in order.

#include "board_rigs.hpp"

#include "shell_test_constants.hpp"

#include "boot/application.hpp"

namespace boot_shell_test {

/// The upload path writes through the sink and boots through the control.
// uses-cert: stamp GOLD 5CC5-DD6B-90BF-A7B3
ServerRig::ServerRig(boot_shell::IEspOtaApi& ota, boot::ISlotTable& table)
    : sink(ota, table),
      upload(table, sink, control),
      server(http, boot_shell::ServerEndpoints{
                  routes.health, routes.recovery, upload,
                  routes.maintenance, kMaintenancePath,
                  routes.consent})
{
}

/// The history logs every call; the guard decides over it.
// uses-cert: stamp GOLD 051C-EB1E-FF36-A890
RecordRig::RecordRig()
    : history(log), guard(history, boot::kMaxAbnormalResets)
{
}

/// Nothing set: the link is down and the clock reads zero.
RuntimeRig::RuntimeRig() = default;

// uses-cert: stamp GOLD 5FE8-0E31-9E52-2E3D
NetworkRig::NetworkRig(fakes::CallLog& log)
    : stack(log), credentials(log), wifi(log), listener(log)
{
}

/// The application over the fakes, the guard and the real server control.
// uses-cert: stamp GOLD E892-BF84-0627-D98C
AppRig::AppRig(AppWiring wiring)
    : button(wiring.records.log, boot::ButtonLevel::Released),
      recoveryDelay(wiring.records.log),
      network(wiring.records.log),
      application(boot::Services{
          wiring.records.guard,
          boot::RecoveryServices{button, recoveryDelay, wiring.table,
                                 wiring.server.control, safeReturn},
          boot::NetworkServices{network.stack, network.credentials,
                                network.wifi, network.listener,
                                network.presence, network.stackStatus},
          health,
          wiring.selfTest,
          conditions.conditions()})
{
    conditions.analog.powerOn();
    static_cast<void>(conditions.consent.grant());
}

}  // namespace boot_shell_test
