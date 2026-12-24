// uses-cert: stamp-file GOLD 165C-4EA7-3895-F993
/// @file
/// Fakes of the Wi-Fi ports.
#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "api/wifi_scan.hpp"
#include "api/wifi_setup.hpp"

namespace api_test {

/// What the credentials storage was asked.
// uses-cert: stamp GOLD 1AF3-3165-002E-B008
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
// uses-cert: stamp GOLD 287D-6D20-3DF0-E691
class FakeWifiSetup final : public api::IWifiSetup {
public:
    /// Failure every call answers, when set.
    std::optional<api::PortFailure> failure;
    /// The calls received.
    WifiStorageCalls calls;

    /// Records the credentials.
    // uses-cert: stamp GOLD 1430-BB6C-424E-DCB9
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
    // uses-cert: stamp GOLD EEE1-DCD5-5C6F-36A0
    [[nodiscard]] std::expected<void, api::PortFailure> forget() override
    {
        ++calls.forgets;
        return failure ? std::unexpected(*failure)
                       : std::expected<void, api::PortFailure>{};
    }
};

/// A scan that answers the report or the failure the test chose.
// uses-cert: stamp GOLD 7ED0-9564-02B6-CAC9
class FakeWifiScan final : public api::IWifiScan {
public:
    /// Failure the scan answers, when set.
    std::optional<api::PortFailure> failure;
    /// Networks answered.
    api::WifiScanReport report;
    /// Deadline of every scan run.
    std::vector<core::Delay<core::ms>> deadlines;

    /// The chosen answer.
    // uses-cert: stamp GOLD D72E-4D63-897E-BAC2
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

}  // namespace api_test
