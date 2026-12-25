// uses-cert: stamp-file GOLD 0D66-445B-FEB2-C3F9
/// @file
/// Safe namespace and update state of the mirror job tests.
#pragma once

#include <expected>
#include <optional>
#include <string>

#include "boot/linked_network.hpp"

#include "boot/production_newer_mark.hpp"
#include "boot/safe_network_mirror.hpp"
#include "boot/wifi_credential_source.hpp"
#include "boot/wifi_roaming.hpp"

namespace boot_test {

/// What the safe namespace of the fake holds and was asked.
// uses-cert: stamp GOLD 5E90-056B-3005-4F52
struct SafeState {
    /// The network it holds, none at first.
    std::optional<boot::WifiCredentials> stored;

    /// When set, every store fails with it.
    std::optional<boot::MirrorError> failure;

    /// Whether a store that succeeds changes what is held.
    bool sticks = true;

    /// When set, every read fails with it.
    std::optional<boot::CredError> unreadable;

    /// Reads asked.
    int reads = 0;

    /// Stores asked.
    int writes = 0;
};

/// The safe namespace: its reader and its writer.
// uses-cert: stamp GOLD B577-8D3B-3144-F1C1
class SafeFake final : public boot::IWifiCredentialSource,
                       public boot::ISafeNetworkMirror {
public:
    /// Everything the tests set and read.
    mutable SafeState state;

    /// The held network, or that there is none.
    // uses-cert: stamp GOLD 172C-7035-CDFB-757B
    [[nodiscard]] std::expected<boot::WifiCredentials, boot::CredError> read()
        const override
    {
        ++state.reads;
        if (state.unreadable || !state.stored) {
            return std::unexpected(
                state.unreadable.value_or(boot::CredError::SsidMissing));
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

/// The mark in memory; a test can make its writes fail.
// uses-cert: stamp GOLD 498C-42F3-1FD4-1691
class MarkFake final : public boot::IProductionNewerMark {
public:
    /// What is held.
    boot::ProductionNewer held = boot::ProductionNewer::No;

    /// Whether the writes fail.
    bool broken = false;

    /// Writes asked.
    int writes = 0;

    /// The held mark.
    // uses-cert: stamp GOLD 397F-11A0-AD27-2818
    [[nodiscard]] boot::ProductionNewer read() const noexcept override
    {
        return held;
    }

    /// Holds Yes.
    [[nodiscard]] std::expected<void, boot::MarkError>
    // uses-cert: stamp GOLD 533E-1044-180F-C65B
    set() noexcept override
    {
        return keep(boot::ProductionNewer::Yes);
    }

    /// Holds No.
    [[nodiscard]] std::expected<void, boot::MarkError>
    // uses-cert: stamp GOLD 783D-CE32-D69A-0923
    clear() noexcept override
    {
        return keep(boot::ProductionNewer::No);
    }

private:
    /// Takes the value unless told to fail.
    // uses-cert: stamp GOLD 9AF7-4E32-E05D-881A
    [[nodiscard]] std::expected<void, boot::MarkError> keep(
        boot::ProductionNewer newer) noexcept
    {
        ++writes;
        if (broken) {
            return std::unexpected(boot::MarkError::WriteFailed);
        }
        held = newer;
        return {};
    }
};

/// The safe namespace and the mark, as the job sees them.
// uses-cert: stamp GOLD D4D7-46D6-38BD-5C55
struct SafeStore {
    /// The reader and the writer of the safe namespace.
    SafeFake safe;
    /// The mark of a user save.
    MarkFake newer;
    /// The reader of the production namespace.
    SafeFake production;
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
