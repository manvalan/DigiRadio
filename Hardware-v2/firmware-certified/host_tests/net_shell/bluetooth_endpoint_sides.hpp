// uses-cert: stamp-file GOLD 5ECD-45AE-ABCA-8602
/// @file
/// The Bluetooth endpoints over their fake ports, for the ApiServer tests.
#pragma once

#include "api/bluetooth_command_endpoints.hpp"
#include "api/bluetooth_long_endpoints.hpp"
#include "api/bluetooth_query_endpoints.hpp"
#include "api/bluetooth_setting_endpoints.hpp"
#include "fake_bluetooth_control.hpp"
#include "fake_bluetooth_discovery.hpp"
#include "fake_bluetooth_ports.hpp"
#include "net_shell/api_server.hpp"

namespace net_shell_test {

/// The fake Bluetooth ports.
// uses-cert: stamp GOLD F70C-8925-61F2-920B
struct BluetoothFakes {
    api_test::FakeBluetoothState state;
    api_test::FakeSpeakerStore store;
    api_test::FakeBluetoothControl control;
    api_test::FakeBluetoothDiscovery discovery;
};

/// The endpoints of the Bluetooth commands over the fake module.
// uses-cert: stamp GOLD C077-1774-6B19-0E64
struct BluetoothDrive {
    // uses-cert: stamp GOLD D154-F9CF-B2BE-86A2
    BluetoothDrive(BluetoothFakes& fakes, const api::ICommandGate& gate)
        : pair(fakes.control, gate, api::BtAction::Pair),
          pairStop(fakes.control, gate, api::BtAction::StopPairing),
          disconnect(fakes.control, gate, api::BtAction::Disconnect),
          attempts(fakes.control, gate)
    {
    }

    api::BtActionEndpoint pair;
    api::BtActionEndpoint pairStop;
    api::BtActionEndpoint disconnect;
    api::AutoReconnectEndpoint attempts;

    /// The references the server takes.
    // uses-cert: stamp GOLD ED17-61A5-D5C8-1B96
    net_shell::BluetoothCommandEndpoints all()
    {
        return {pair, pairStop, disconnect, attempts};
    }
};

/// The long Bluetooth endpoints over the fake module and discovery.
// uses-cert: stamp GOLD 8274-B858-5EE6-F592
struct BluetoothLongSide {
    // uses-cert: stamp GOLD AE0A-1CB2-12A1-5BAC
    BluetoothLongSide(BluetoothFakes& fakes, const api::ICommandGate& gate)
        : on(fakes.control, gate, api::BtPower::On),
          off(fakes.control, gate, api::BtPower::Off),
          scan(fakes.discovery, gate), connect(fakes.discovery, gate),
          reconnect(fakes.discovery, gate)
    {
    }

    api::BluetoothPowerEndpoint on;
    api::BluetoothPowerEndpoint off;
    api::BluetoothScanEndpoint scan;
    api::BluetoothConnectEndpoint connect;
    api::BluetoothReconnectEndpoint reconnect;

    /// The references the server takes.
    // uses-cert: stamp GOLD 4405-8F18-B6C8-CC77
    net_shell::BluetoothLongEndpoints all()
    {
        return {on, off, scan, connect, reconnect};
    }
};

/// The Bluetooth endpoints over their fake ports.
// uses-cert: stamp GOLD A08E-9A1A-BBBA-7C7D
struct BluetoothSide {
    // uses-cert: stamp GOLD D642-ECE9-9FBA-0258
    explicit BluetoothSide(const api::ICommandGate& gate)
        : status(fakes.state, gate), paired(fakes.state, gate),
          codec(fakes.state, fakes.control, gate),
          speaker(fakes.store, gate), drive(fakes, gate), longs(fakes, gate)
    {
    }

    BluetoothFakes fakes;
    api::BluetoothStatusEndpoint status;
    api::PairedDevicesEndpoint paired;
    api::A2dpCodecEndpoint codec;
    api::SavedSpeakerEndpoint speaker;
    BluetoothDrive drive;
    BluetoothLongSide longs;

    /// The references the server takes.
    // uses-cert: stamp GOLD 94F2-A25F-038E-75CD
    net_shell::BluetoothApiEndpoints all()
    {
        return {status, paired, codec, speaker, drive.all()};
    }
};

}  // namespace net_shell_test
