// uses-cert: stamp-file GOLD B97B-EF31-A5B1-36B1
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
// uses-cert: stamp GOLD 0DCA-7A59-BCB4-F8E2
struct BluetoothFakes {
    api_test::FakeBluetoothState state;
    api_test::FakeSpeakerStore store;
    api_test::FakeBluetoothControl control;
    api_test::FakeBluetoothDiscovery discovery;
};

/// The endpoints of the Bluetooth commands over the fake module.
// uses-cert: stamp GOLD B6D5-F68F-50D0-1A42
struct BluetoothDrive {
    // uses-cert: stamp GOLD 2E2B-3325-FBBF-0110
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
    // uses-cert: stamp GOLD F76A-FAF8-811F-BA7D
    net_shell::BluetoothCommandEndpoints all()
    {
        return {pair, pairStop, disconnect, attempts};
    }
};

/// The long Bluetooth endpoints over the fake module and discovery.
// uses-cert: stamp GOLD 02C6-CC2E-C58E-9885
struct BluetoothLongSide {
    // uses-cert: stamp GOLD D9C2-A1C2-F070-671C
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
    // uses-cert: stamp GOLD B970-8331-0B59-38D4
    net_shell::BluetoothLongEndpoints all()
    {
        return {on, off, scan, connect, reconnect};
    }
};

/// The Bluetooth endpoints over their fake ports.
// uses-cert: stamp GOLD DDB8-D8F5-1061-4F7E
struct BluetoothSide {
    // uses-cert: stamp GOLD 5C00-AEA2-1DCE-8100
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
    // uses-cert: stamp GOLD 8AE6-5EFF-93ED-2E41
    net_shell::BluetoothApiEndpoints all()
    {
        return {status, paired, codec, speaker, drive.all()};
    }
};

}  // namespace net_shell_test
