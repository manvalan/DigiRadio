// uses-cert: stamp-file GOLD 3B5E-2E73-6CFD-8AC0
/// @file
/// Safe namespace and update state of the mirror job tests.
#pragma once

#include <expected>
#include <optional>
#include <string>

#include "boot/linked_network.hpp"

#include "boot/safe_network_mirror.hpp"
#include "boot/wifi_credential_source.hpp"
#include "boot/wifi_roaming.hpp"

namespace boot_test {

/// What the safe namespace of the fake holds and was asked.
// uses-cert: stamp GOLD C7B3-03DA-D421-D898
struct SafeState {
    /// The network it holds, none at first.
    std::optional<boot::WifiCredentials> stored;

    /// When set, every store fails with it.
    std::optional<boot::MirrorError> failure;

    /// Whether a store that succeeds changes what is held.
    bool sticks = true;

    /// Reads asked.
    int reads = 0;

    /// Stores asked.
    int writes = 0;
};

/// The safe namespace: its reader and its writer.
// uses-cert: stamp GOLD ECE8-B6D4-687A-4FF2
class SafeFake final : public boot::IWifiCredentialSource,
                       public boot::ISafeNetworkMirror {
public:
    /// Everything the tests set and read.
    mutable SafeState state;

    /// The held network, or that there is none.
    // uses-cert: stamp GOLD D69C-E43C-B1C1-4B88
    [[nodiscard]] std::expected<boot::WifiCredentials, boot::CredError> read()
        const override
    {
        ++state.reads;
        if (!state.stored) {
            return std::unexpected(boot::CredError::SsidMissing);
        }
        return *state.stored;
    }

    /// Holds the network, unless told to fail or to lose it.
    // uses-cert: stamp GOLD C118-2FCA-86FE-D865
    [[nodiscard]] std::expected<void, boot::MirrorError> store(
        const boot::SafeCopyCredentials& credentials) override
    {
        ++state.writes;
        if (state.failure) {
            return std::unexpected(*state.failure);
        }
        keep(credentials.network());
        return {};
    }

private:
    /// Takes the network when stores stick.
    // uses-cert: stamp GOLD 56CF-8FC1-A9FB-F5DD
    void keep(const boot::WifiCredentials& network)
    {
        if (state.sticks) {
            state.stored = network;
        }
    }
};

/// The association of the station, which the test moves.
// uses-cert: stamp GOLD E2D1-2581-C1B3-2DE4
class LinkedFake final : public boot::ILinkedNetwork {
public:
    /// Name of the associated network, empty for none.
    std::string ssid;

    /// Whether the associated network has that name.
    // uses-cert: stamp GOLD F03A-5468-EBF8-F604
    [[nodiscard]] bool carries(
        const boot::WifiCredentials& credentials) const override
    {
        return credentials.ssid() == ssid;
    }
};

/// An update the test starts and ends.
// uses-cert: stamp GOLD 1AA0-8715-0BE1-4FFD
class UpdateFake final : public boot::IOtaState {
public:
    /// Whether an update is being received.
    bool busy = false;

    /// Whether an update is being received.
    // uses-cert: stamp GOLD F3A1-EBA5-6205-FB5A
    [[nodiscard]] bool inProgress() const override { return busy; }
};

}  // namespace boot_test
