// uses-cert: stamp-file GOLD 0E56-7269-A59E-9BC3
/// @file
/// Every network the board has stored, and the one in use.
#pragma once

#include <expected>
#include <span>
#include <vector>

#include "boot/saved_network.hpp"
#include "boot/wifi_credential_source.hpp"
#include "boot/wifi_credentials.hpp"

namespace boot {

/// Reads the production and the safe credentials and keeps both, without
/// duplicates; a source that cannot be read leaves the other. Nothing is
/// written. No lock: the boot, before the Wi-Fi task starts, and that task
/// are its only callers.
// uses-cert: stamp GOLD 324F-A9CC-C5D8-F7B8
class SavedNetworks final : public IWifiCredentialSource {
public:
    /// Both sources must outlive this one.
    SavedNetworks(const IWifiCredentialSource& production,
                  const IWifiCredentialSource& safeCopy) noexcept;

    /// Reads both sources again and keeps what they hold.
    void reload();

    /// The networks of the last reload, the production one first.
    [[nodiscard]] std::span<const SavedNetwork> list() const noexcept;

    /// Makes the network of this origin the one in use.
    void select(CredentialOrigin origin) noexcept;

    /// The network in use, read now: the selected one, or the first stored.
    /// With none, the reason of the last source that failed.
    [[nodiscard]] std::expected<WifiCredentials, CredError> read()
        const override;

private:
    /// What a look at the sources found.
    // uses-cert: stamp GOLD 5F51-3C9C-8C61-3A6C
    struct Loaded {
        std::vector<SavedNetwork> networks;
        CredError error = CredError::SsidMissing;
    };

    /// Adds what a source gave, unless it is listed already; keeps the
    /// reason of a source that gave none.
    static void append(Loaded& found,
                       const std::expected<WifiCredentials, CredError>& read,
                       CredentialOrigin origin);

    [[nodiscard]] Loaded load() const;

    const IWifiCredentialSource& production_;
    const IWifiCredentialSource& safeCopy_;
    std::vector<SavedNetwork> saved_;
    CredentialOrigin selected_ = CredentialOrigin::Production;
};

}  // namespace boot
