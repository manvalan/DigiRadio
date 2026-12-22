// uses-cert: stamp-file GOLD E6D3-11D2-8EE1-3CCD
/// @file
/// The Bluetooth endpoints over their fake ports, for the ApiServer tests.
#pragma once

#include "api/bluetooth_command_endpoints.hpp"
#include "api/bluetooth_query_endpoints.hpp"
#include "api/bluetooth_setting_endpoints.hpp"
#include "fake_bluetooth_control.hpp"
#include "fake_bluetooth_ports.hpp"
#include "net_shell/api_server.hpp"

namespace net_shell_test {

/// The fake Bluetooth ports.
// uses-cert: stamp GOLD 21B4-C40C-A291-BD09
struct BluetoothFakes {
    api_test::FakeBluetoothState state;
    api_test::FakeSpeakerStore store;
    api_test::FakeBluetoothControl control;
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

/// The Bluetooth endpoints over their fake ports.
// uses-cert: stamp GOLD 7E02-B132-7831-E519
struct BluetoothSide {
    // uses-cert: stamp GOLD F194-6BE2-6277-0C06
    explicit BluetoothSide(const api::ICommandGate& gate)
        : status(fakes.state, gate), paired(fakes.state, gate),
          codec(fakes.state, fakes.control, gate),
          speaker(fakes.store, gate), drive(fakes, gate)
    {
    }

    BluetoothFakes fakes;
    api::BluetoothStatusEndpoint status;
    api::PairedDevicesEndpoint paired;
    api::A2dpCodecEndpoint codec;
    api::SavedSpeakerEndpoint speaker;
    BluetoothDrive drive;

    /// The references the server takes.
    // uses-cert: stamp GOLD 94F2-A25F-038E-75CD
    net_shell::BluetoothApiEndpoints all()
    {
        return {status, paired, codec, speaker, drive.all()};
    }
};

}  // namespace net_shell_test
