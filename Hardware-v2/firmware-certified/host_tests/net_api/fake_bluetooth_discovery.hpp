// uses-cert: stamp-file GOLD B53F-1F8B-2C69-B874
/// @file
/// Fake of the port that searches and connects Bluetooth speakers.
#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include "api/bluetooth_discovery.hpp"
#include "fake_answer.hpp"
#include "fake_outcome.hpp"

namespace api_test {

/// What the discovery was asked.
// uses-cert: stamp GOLD 87D0-1BA6-1364-2E87
struct BtDiscoveryCalls {
    /// Durations of the scans run.
    std::vector<api::BtScanDuration> scans;
    /// Speakers asked to connect.
    std::vector<api::BtConnectRequest> connections;
    /// Reconnections asked.
    std::size_t reconnections = 0;
    /// Deadline of every operation.
    std::vector<core::Delay<core::ms>> deadlines;
};

/// A discovery that records what it was asked.
// uses-cert: stamp GOLD CFDB-DFB8-B335-DDAE
class FakeBluetoothDiscovery final : public api::IBluetoothDiscovery {
public:
    /// Failure every operation answers, when set.
    std::optional<api::PortFailure> failure;
    /// Devices a scan finds.
    std::vector<api::BtScanHit> found;
    /// The calls received.
    BtDiscoveryCalls calls;

    /// The chosen devices.
    [[nodiscard]] std::expected<std::vector<api::BtScanHit>,
                                api::PortFailure>
    // uses-cert: stamp GOLD 5712-63C3-0AF6-AD47
    scan(api::BtScanDuration duration,
         core::Delay<core::ms> deadline) override
    {
        calls.scans.push_back(duration);
        calls.deadlines.push_back(deadline);
        return answerOf(failure, found);
    }

    /// Records the speaker.
    // uses-cert: stamp GOLD D760-4F42-553C-96FB
    [[nodiscard]] std::expected<void, api::PortFailure> connect(
        const api::BtConnectRequest& request,
        core::Delay<core::ms> deadline) override
    {
        calls.connections.push_back(request);
        calls.deadlines.push_back(deadline);
        return outcomeOf(failure);
    }

    /// Counts the reconnection.
    // uses-cert: stamp GOLD FC3D-1625-B97E-B3CE
    [[nodiscard]] std::expected<void, api::PortFailure> reconnect(
        core::Delay<core::ms> deadline) override
    {
        ++calls.reconnections;
        calls.deadlines.push_back(deadline);
        return outcomeOf(failure);
    }
};

}  // namespace api_test
