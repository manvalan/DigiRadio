// uses-cert: stamp-file GOLD FD3F-F65C-9A59-FAF8
/// @file
/// The Bluetooth speaker as the board composes it.
#include "bt_speaker_side.hpp"

#include "boot_shell/nvs_namespaces.hpp"

namespace firmware {

/// The adapters and the connection by itself share one saved speaker and one
/// board of orders.
// uses-cert: stamp GOLD 45CE-B535-E551-7F92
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

// uses-cert: stamp GOLD 7331-F866-3018-B366
BtPorts BtSpeakerSide::ports() noexcept
{
    return BtPorts{state, control, speakers, discovery};
}

// uses-cert: stamp GOLD 8D69-CE65-10DA-45B5
BtQueryRoutes::BtQueryRoutes(const BtPorts& ports,
                             const api::ICommandGate& gate) noexcept
    : status(ports.state, gate),
      paired(ports.state, gate),
      codec(ports.state, ports.control, gate),
      speaker(ports.speakers, gate)
{
}

// uses-cert: stamp GOLD 42F5-CE6A-8E69-C426
BtCommandRoutes::BtCommandRoutes(api::IBluetoothControl& control,
                                 const api::ICommandGate& gate) noexcept
    : pair(control, gate, api::BtAction::Pair),
      pairStop(control, gate, api::BtAction::StopPairing),
      disconnect(control, gate, api::BtAction::Disconnect),
      autoReconnect(control, gate)
{
}

// uses-cert: stamp GOLD 65CF-1D89-F1FF-E0BE
BtLongRoutes::BtLongRoutes(const BtPorts& ports,
                           const api::ICommandGate& gate) noexcept
    : enable(ports.control, gate, api::BtPower::On),
      disable(ports.control, gate, api::BtPower::Off),
      scan(ports.discovery, gate),
      connect(ports.discovery, gate),
      reconnect(ports.discovery, gate)
{
}

// uses-cert: stamp GOLD 3B36-FCD9-34BC-74D3
BtApiRoutes::BtApiRoutes(const BtPorts& ports,
                         const api::ICommandGate& gate) noexcept
    : queries(ports, gate),
      commands(ports.control, gate),
      slow(ports, gate)
{
}

}  // namespace firmware
