// uses-cert: stamp-file GOLD 75AF-46C3-2967-3075
/// @file
/// The saved networks, read from both namespaces.

#include "boot/saved_networks.hpp"

#include <algorithm>

#include "boot/safe_copy_credentials.hpp"
#include "boot/saved_networks_constants.hpp"

namespace boot {

namespace {

/// True when the list already holds this network.
// uses-cert: stamp GOLD 40E0-BAFC-73AD-1F60
bool isListed(std::span<const SavedNetwork> networks,
              const WifiCredentials& credentials) noexcept
{
    return std::ranges::any_of(networks, [&](const SavedNetwork& listed) {
        return sameNetwork(listed.credentials, credentials);
    });
}

}  // namespace

// uses-cert: stamp GOLD F222-6AEB-11E8-C210
SavedNetworks::SavedNetworks(const IWifiCredentialSource& production,
                             const IWifiCredentialSource& safeCopy) noexcept
    : production_(production), safeCopy_(safeCopy)
{
}

// uses-cert: stamp GOLD DCFA-EF70-907A-7EC5
void SavedNetworks::reload()
{
    saved_ = load().networks;
}

// uses-cert: stamp GOLD EA0C-39DB-BBE5-59FE
std::span<const SavedNetwork> SavedNetworks::list() const noexcept
{
    return saved_;
}

// uses-cert: stamp GOLD A1F0-DE54-699E-66C4
void SavedNetworks::select(CredentialOrigin origin) noexcept
{
    selected_ = origin;
}

// uses-cert: stamp GOLD 2FE2-E955-F9FC-03B7
std::expected<WifiCredentials, CredError> SavedNetworks::read() const
{
    const Loaded now = load();
    if (now.networks.empty()) {
        return std::unexpected(now.error);
    }
    const auto chosen = std::ranges::find(now.networks, selected_,
                                          &SavedNetwork::origin);
    return chosen != now.networks.end() ? chosen->credentials
                                        : now.networks.front().credentials;
}

// uses-cert: stamp GOLD A687-492C-1328-97EB
void SavedNetworks::append(
    Loaded& found, const std::expected<WifiCredentials, CredError>& read,
    CredentialOrigin origin)
{
    if (!read) {
        found.error = read.error();
        return;
    }
    if (!isListed(found.networks, *read)) {
        found.networks.push_back(SavedNetwork{*read, origin});
    }
}

// uses-cert: stamp GOLD 949A-0B26-ED46-0A61
SavedNetworks::Loaded SavedNetworks::load() const
{
    Loaded found;
    found.networks.reserve(kSavedNetworksMax);
    append(found, production_.read(), CredentialOrigin::Production);
    append(found, safeCopy_.read(), CredentialOrigin::SafeCopy);
    return found;
}

}  // namespace boot
