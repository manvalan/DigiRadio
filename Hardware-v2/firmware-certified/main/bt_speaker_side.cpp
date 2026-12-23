// uses-cert: stamp-file GOLD 3CA6-A22C-7B16-7A30
/// @file
/// The Bluetooth speaker as the board composes it.
#include "bt_speaker_side.hpp"

#include "boot_shell/nvs_namespaces.hpp"

namespace firmware {

/// The adapters and the connection by itself share one saved speaker and one
/// board of orders.
// uses-cert: stamp GOLD 2CBA-3378-70C4-22C5
BtSpeakerSide::BtSpeakerSide(const BtSpeakerParts& parts) noexcept
    : store(parts.nvs, boot_shell::kBluetoothNamespace),
      client(parts.mail.jobs, parts.clock, parts.delay),
      speakers(store, client),
      discovery(client, speakers),
      state(parts.status, parts.link, parts.mail.jobs),
      control(parts.mail, parts.status),
      reconnect(parts.mail.jobs, store, parts.status, parts.link)
{
}

// uses-cert: stamp GOLD 36E4-D128-9C18-7A12
BtPorts BtSpeakerSide::ports() noexcept
{
    return BtPorts{state, control, speakers, discovery};
}

// uses-cert: stamp GOLD BA0F-C33B-97D2-7A4D
BtQueryRoutes::BtQueryRoutes(const BtPorts& ports,
                             const api::ICommandGate& gate) noexcept
    : status(ports.state, gate),
      paired(ports.state, gate),
      codec(ports.state, ports.control, gate),
      speaker(ports.speakers, gate)
{
}

// uses-cert: stamp GOLD ED50-DD3E-9A67-2CAC
BtCommandRoutes::BtCommandRoutes(api::IBluetoothControl& control,
                                 const api::ICommandGate& gate) noexcept
    : pair(control, gate, api::BtAction::Pair),
      pairStop(control, gate, api::BtAction::StopPairing),
      disconnect(control, gate, api::BtAction::Disconnect),
      autoReconnect(control, gate)
{
}

// uses-cert: stamp GOLD EBEF-B041-4E3E-3872
BtLongRoutes::BtLongRoutes(const BtPorts& ports,
                           const api::ICommandGate& gate) noexcept
    : enable(ports.control, gate, api::BtPower::On),
      disable(ports.control, gate, api::BtPower::Off),
      scan(ports.discovery, gate),
      connect(ports.discovery, gate),
      reconnect(ports.discovery, gate)
{
}

// uses-cert: stamp GOLD 6DDA-9971-121C-77E7
BtApiRoutes::BtApiRoutes(const BtPorts& ports,
                         const api::ICommandGate& gate) noexcept
    : queries(ports, gate),
      commands(ports.control, gate),
      slow(ports, gate)
{
}

}  // namespace firmware
