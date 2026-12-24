// uses-cert: stamp-file GOLD 5AE7-F605-9304-4C87
/// @file
/// The Bluetooth speaker as the board composes it: the ports of the API over
/// the orders of the module, the connection by itself and the routes. Nothing
/// here touches the UART, the pins or the analog supply.
#pragma once

#include "api/bluetooth_command_endpoints.hpp"
#include "api/bluetooth_long_endpoints.hpp"
#include "api/bluetooth_query_endpoints.hpp"
#include "api/bluetooth_setting_endpoints.hpp"
#include "api/command_gate.hpp"
#include "boot/bt_status.hpp"
#include "boot/delay.hpp"
#include "boot_shell/idf_nvs_api.hpp"
#include "bt1058/bt1058_service.hpp"
#include "bt1058/bt_auto_reconnect.hpp"
#include "bt1058/bt_remote_cells.hpp"
#include "bt_api/bt_control_adapter.hpp"
#include "bt_api/bt_discovery_adapter.hpp"
#include "bt_api/bt_job_client.hpp"
#include "bt_api/bt_speaker_adapter.hpp"
#include "bt_api/bt_speaker_nvs_store.hpp"
#include "bt_api/bt_state_adapter.hpp"
#include "core/monotonic_clock.hpp"

namespace firmware {

/// What the speaker side is built over; every member outlives it.
// uses-cert: stamp GOLD E3A0-889E-35D6-21EB
struct BtSpeakerParts {
    /// NVS seam of the saved speaker.
    boot_shell::IEspNvsApi& nvs;
    /// Clock of the waits of a route.
    const core::IMonotonicClock& clock;
    /// Delay of the task of a route.
    boot::IDelay& delay;
    /// Where the module is, written by its service.
    const boot::BtStatusCell& status;
    /// The A2DP state, written by the service.
    const bt1058::BtLinkStateCell& link;
    /// Where the commands leave their requests.
    bt1058::BtMailboxes mail;
};

/// The ports the Bluetooth routes of the API are built over.
// uses-cert: stamp GOLD A36D-3639-44C7-78A6
struct BtPorts {
    /// The published state of the module.
    const api::IBluetoothState& state;
    /// The commands answered at once.
    api::IBluetoothControl& control;
    /// The saved speaker.
    api::IBluetoothSpeakerStore& speakers;
    /// Search and connections.
    api::IBluetoothDiscovery& discovery;
};

/// The saved speaker, the adapters of the API and the connection by itself.
// uses-cert: stamp GOLD 632E-79D6-0B6F-00BC
struct BtSpeakerSide {
    /// Builds them; reads and writes nothing.
    explicit BtSpeakerSide(const BtSpeakerParts& parts) noexcept;

    /// The ports of the routes.
    [[nodiscard]] BtPorts ports() noexcept;

    /// The saved speaker in NVS.
    bt_api::BtSpeakerNvsStore store;
    /// Gives an order to the task of the module and waits for it.
    bt_api::BtJobClient client;
    /// The saved speaker as the API takes it.
    bt_api::BtSpeakerAdapter speakers;
    /// Search and connections.
    bt_api::BtDiscoveryAdapter discovery;
    /// The published state.
    bt_api::BtStateAdapter state;
    /// The commands answered at once.
    bt_api::BtControlAdapter control;
    /// Goes back to the saved speaker, on the task of the module.
    bt1058::BtAutoReconnect reconnect;
};

/// The routes that read, and the saved speaker.
// uses-cert: stamp GOLD B281-8156-6BA7-44E2
struct BtQueryRoutes {
    /// Builds the routes over the ports and the command gate.
    BtQueryRoutes(const BtPorts& ports, const api::ICommandGate& gate) noexcept;

    /// GET /api/bluetooth/status.
    api::BluetoothStatusEndpoint status;
    /// GET /api/bluetooth/paired.
    api::PairedDevicesEndpoint paired;
    /// GET and POST the codec.
    api::A2dpCodecEndpoint codec;
    /// GET, POST and DELETE the saved speaker.
    api::SavedSpeakerEndpoint speaker;
};

/// The routes of the commands answered at once.
// uses-cert: stamp GOLD C8EF-1390-D03E-ED5D
struct BtCommandRoutes {
    /// Builds the routes over the control and the command gate.
    BtCommandRoutes(api::IBluetoothControl& control,
                    const api::ICommandGate& gate) noexcept;

    /// Opens the pairing window.
    api::BtActionEndpoint pair;
    /// Closes it.
    api::BtActionEndpoint pairStop;
    /// Drops the connection.
    api::BtActionEndpoint disconnect;
    /// Keeps the reconnection attempts.
    api::AutoReconnectEndpoint autoReconnect;
};

/// The routes completed by the long worker.
// uses-cert: stamp GOLD 7DE8-97B6-16E4-E91A
struct BtLongRoutes {
    /// Builds the routes over the ports and the command gate.
    BtLongRoutes(const BtPorts& ports, const api::ICommandGate& gate) noexcept;

    /// Switches the module on.
    api::BluetoothPowerEndpoint enable;
    /// Switches it off.
    api::BluetoothPowerEndpoint disable;
    /// The search of speakers.
    api::BluetoothScanEndpoint scan;
    /// The connection to a speaker.
    api::BluetoothConnectEndpoint connect;
    /// The connection to the saved speaker.
    api::BluetoothReconnectEndpoint reconnect;
};

/// Every Bluetooth route of the API.
// uses-cert: stamp GOLD 052B-8EBD-F8CB-90C6
struct BtApiRoutes {
    /// Builds the routes over the ports and the command gate.
    BtApiRoutes(const BtPorts& ports, const api::ICommandGate& gate) noexcept;

    /// The routes that read.
    BtQueryRoutes queries;
    /// The commands answered at once.
    BtCommandRoutes commands;
    /// The long routes.
    BtLongRoutes slow;
};

}  // namespace firmware
