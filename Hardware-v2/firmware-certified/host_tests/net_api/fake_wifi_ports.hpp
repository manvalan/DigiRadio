// uses-cert: stamp-file GOLD E678-5B7F-1FC0-E2CD
/// @file
/// Fakes of the Wi-Fi and restart ports.
#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "api/restart_scheduler.hpp"
#include "api/wifi_scan.hpp"
#include "api/wifi_setup.hpp"

namespace api_test {

/// What the credentials storage was asked.
// uses-cert: stamp GOLD 2A3D-ACEA-7FD8-F412
struct WifiStorageCalls {
    /// Stores asked.
    std::size_t stores = 0;
    /// Erasures asked.
    std::size_t forgets = 0;
    /// Network name of the last store.
    std::string ssid;
    /// Passphrase of the last store.
    std::string password;
};

/// Credentials storage that records what it was asked.
// uses-cert: stamp GOLD 81F7-98D9-F3AA-1F9D
class FakeWifiSetup final : public api::IWifiSetup {
public:
    /// Failure every call answers, when set.
    std::optional<api::PortFailure> failure;
    /// The calls received.
    WifiStorageCalls calls;

    /// Records the credentials.
    // uses-cert: stamp GOLD 89D7-3438-4E6B-2529
    [[nodiscard]] std::expected<void, api::PortFailure> store(
        const boot::WifiCredentials& credentials) override
    {
        ++calls.stores;
        calls.ssid = credentials.ssid();
        calls.password = credentials.password().reveal();
        return failure ? std::unexpected(*failure)
                       : std::expected<void, api::PortFailure>{};
    }

    /// Records the erasure.
    // uses-cert: stamp GOLD 70CD-7F9B-B7AE-B713
    [[nodiscard]] std::expected<void, api::PortFailure> forget() override
    {
        ++calls.forgets;
        return failure ? std::unexpected(*failure)
                       : std::expected<void, api::PortFailure>{};
    }
};

/// A scan that answers the report or the failure the test chose.
// uses-cert: stamp GOLD 32B5-1D96-7F1A-3FFD
class FakeWifiScan final : public api::IWifiScan {
public:
    /// Failure the scan answers, when set.
    std::optional<api::PortFailure> failure;
    /// Networks answered.
    api::WifiScanReport report;
    /// Deadline of every scan run.
    std::vector<core::Delay<core::ms>> deadlines;

    /// The chosen answer.
    // uses-cert: stamp GOLD 9E2A-004B-1DA1-DA9F
    [[nodiscard]] std::expected<api::WifiScanReport, api::PortFailure> scan(
        core::Delay<core::ms> within) override
    {
        deadlines.push_back(within);
        if (failure) {
            return std::unexpected(*failure);
        }
        return report;
    }
};

/// A scheduler that only records the delays asked.
// uses-cert: stamp GOLD F9EE-7F08-6871-1BBB
class FakeRestartScheduler final : public api::IRestartScheduler {
public:
    /// Failure every call answers, when set.
    std::optional<api::PortFailure> failure;
    /// Delay of every restart asked.
    std::vector<core::Delay<core::s>> delays;

    /// Records the request.
    // uses-cert: stamp GOLD 1611-FD0A-00BB-F07A
    [[nodiscard]] std::expected<void, api::PortFailure> restartAfter(
        core::Delay<core::s> after) override
    {
        delays.push_back(after);
        return failure ? std::unexpected(*failure)
                       : std::expected<void, api::PortFailure>{};
    }
};

}  // namespace api_test
