// uses-cert: stamp-file GOLD CC98-7395-51ED-FF87
/// @file
/// The real analog endpoints of net_api over their fake ports, for the
/// tests of the API server.
#pragma once

#include "api/analog_endpoints.hpp"
#include "api/command_gate.hpp"
#include "commands/command_dispatcher.hpp"
#include "fake_analog_ports.hpp"
#include "fake_listen_stop.hpp"

namespace net_shell_test {

/// The fakes behind the analog endpoints.
// uses-cert: stamp GOLD 2087-740A-F0DB-87AF
struct AnalogFakes {
    /// The command layer.
    commands::CommandDispatcher dispatcher;
    /// The switch of the domain.
    api_test::FakeAnalogSwitch control;
    /// The stored preference.
    api_test::FakeAutoStore store;
    /// Time of the commands.
    api_test::FakeClock clock;
    /// The stop of a person, already off: it answers 200.
    api_test::FakeListenStop stopper;
};

/// The real analog endpoints of net_api, composed as main composes them:
/// power off is the ordered stop of a person.
// uses-cert: stamp GOLD 81F5-4E11-B93C-0515
struct AnalogSide {
    /// Builds the endpoints over the fakes and the gate.
    // uses-cert: stamp GOLD 5839-D931-5C75-7B08
    explicit AnalogSide(const api::ICommandGate& gate)
        : on{powerPorts(gate), api::AnalogSwitch::On},
          off{stopPorts(gate)},
          autoOn{autoPorts(gate), api::AnalogSwitch::On},
          autoOff{autoPorts(gate), api::AnalogSwitch::Off},
          stop{stopPorts(gate)}
    {
        fakes.stopper.answer = api::ListenStopped::AlreadyOff;
    }

    /// The fakes behind every endpoint, built first.
    AnalogFakes fakes;
    /// POST /api/analog/on.
    api::AnalogPowerEndpoint on;
    /// POST /api/analog/off.
    api::ListenStopEndpoint off;
    /// POST /api/analog/auto/on.
    api::AnalogAutoEndpoint autoOn;
    /// POST /api/analog/auto/off.
    api::AnalogAutoEndpoint autoOff;
    /// POST /api/listen/stop.
    api::ListenStopEndpoint stop;

private:
    /// The ports of the power route.
    // uses-cert: stamp GOLD B1AE-8121-C742-4E88
    api::AnalogPowerPorts powerPorts(const api::ICommandGate& gate)
    {
        return {fakes.dispatcher, fakes.control, fakes.clock, gate};
    }

    /// The ports of the preference routes.
    // uses-cert: stamp GOLD 974C-2E42-ED95-50F0
    api::AnalogAutoPorts autoPorts(const api::ICommandGate& gate)
    {
        return {fakes.dispatcher, fakes.store, gate};
    }

    /// The ports of the stop routes.
    // uses-cert: stamp GOLD D0A8-DB29-436C-38A4
    api::ListenStopPorts stopPorts(const api::ICommandGate& gate)
    {
        return {fakes.stopper, fakes.clock, gate};
    }
};

}  // namespace net_shell_test
