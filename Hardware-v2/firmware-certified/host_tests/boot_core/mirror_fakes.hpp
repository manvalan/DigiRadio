// uses-cert: stamp-file GOLD 5980-689B-D8E8-4A87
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
// uses-cert: stamp GOLD 5878-4987-C7C2-9F7F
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
// uses-cert: stamp GOLD 3EBA-219B-6353-6DF5
class SafeFake final : public boot::IWifiCredentialSource,
                       public boot::ISafeNetworkMirror {
public:
    /// Everything the tests set and read.
    mutable SafeState state;

    /// The held network, or that there is none.
    // uses-cert: stamp GOLD 57E6-D190-CD92-32BE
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
    // uses-cert: stamp GOLD 1E79-35BC-8EB0-ECB1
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
    // uses-cert: stamp GOLD 6718-ED27-FB06-2520
    void keep(const boot::WifiCredentials& network)
    {
        if (state.sticks) {
            state.stored = network;
        }
    }
};

/// The association of the station, which the test moves.
// uses-cert: stamp GOLD 68C9-65F6-5D5A-94F1
class LinkedFake final : public boot::ILinkedNetwork {
public:
    /// Name of the associated network, empty for none.
    std::string ssid;

    /// Whether the associated network has that name.
    // uses-cert: stamp GOLD C241-C95D-9E9C-F02B
    [[nodiscard]] bool carries(
        const boot::WifiCredentials& credentials) const override
    {
        return credentials.ssid() == ssid;
    }
};

/// An update the test starts and ends.
// uses-cert: stamp GOLD F642-E8F1-AFD1-44D4
class UpdateFake final : public boot::IOtaState {
public:
    /// Whether an update is being received.
    bool busy = false;

    /// Whether an update is being received.
    // uses-cert: stamp GOLD 5182-FF7F-D181-0A8B
    [[nodiscard]] bool inProgress() const override { return busy; }
};

}  // namespace boot_test
