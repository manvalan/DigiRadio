// uses-cert: stamp-file GOLD 28B5-A7A9-6E92-BB30
/// @file
/// One scan for each saved network, then the choice.

#include "boot_shell/saved_network_scan.hpp"

#include <algorithm>

#include "boot/boot_constants.hpp"
#include "boot/saved_networks_constants.hpp"
#include "boot_shell/esp_constants.hpp"
#include "boot_shell/shell_constants.hpp"
#include "boot_shell/task_constants.hpp"

namespace boot_shell {

// Both networks are looked for in one tick of the Wi-Fi task, which must
// still beat in time.
static_assert(boot::kSavedNetworksMax == 2);
static_assert(kWifiSamplePeriod + boot::kSavedScanTimeLimit +
                  kScanDrainLimit + boot::kSavedScanTimeLimit +
                  kScanDrainLimit <
              boot::kHeartbeatTimeout);

// uses-cert: stamp GOLD F958-ADC0-FDD9-6B01
SavedNetworkScan::SavedNetworkScan(const SavedScanParts& parts) noexcept
    : parts_(parts)
{
}

// uses-cert: stamp GOLD 99E1-3682-05E3-2A44
void SavedNetworkScan::noteFailure(const boot::JoinFailure& failure)
{
    chooser_.noteFailure(failure);
}

// uses-cert: stamp GOLD 4B8B-465E-D20A-FF17
void SavedNetworkScan::survey()
{
    choice_.reset();
    if (!parts_.permit.scanAllowed()) {
        return;
    }
    parts_.saved.reload();
    if (parts_.saved.list().size() < 2) {
        return;
    }
    if (const auto heard = listen()) {
        select(*heard);
    }
}

// uses-cert: stamp GOLD A2ED-E210-F5C5-4C3D
std::optional<boot::WifiCredentials> SavedNetworkScan::choice() const
{
    return choice_;
}

// uses-cert: stamp GOLD 6132-D30B-AFF0-09C7
std::optional<std::vector<boot::HeardNetwork>> SavedNetworkScan::listen()
{
    std::vector<boot::HeardNetwork> heard;
    for (const boot::SavedNetwork& network : parts_.saved.list()) {
        if (!parts_.permit.scanAllowed() || !hear(network, heard)) {
            return std::nullopt;
        }
    }
    return heard;
}

/// A radio that is taken stops the look; any other failure of a scan means
/// that the network was not heard.
// uses-cert: stamp GOLD C3B8-2973-D20F-A282
bool SavedNetworkScan::hear(const boot::SavedNetwork& network,
                            std::vector<boot::HeardNetwork>& heard)
{
    const auto nodes = parts_.scanner.scanNamed(network.credentials.ssid(),
                                                boot::kSavedScanTimeLimit);
    if (!nodes) {
        return nodes.error() != kEspErrWifiState;
    }
    if (!nodes->empty()) {
        const auto strongest = std::ranges::max_element(
            *nodes, {}, &boot::ApCandidate::rssi);
        heard.push_back({network.origin, strongest->rssi});
    }
    return true;
}

// uses-cert: stamp GOLD 2582-7078-A981-597D
void SavedNetworkScan::select(const std::vector<boot::HeardNetwork>& heard)
{
    const auto networks = parts_.saved.list();
    const auto origin = chooser_.choose(networks, heard);
    if (heard.empty()) {
        chooser_.passTurn();
    }
    if (!origin) {
        return;
    }
    parts_.saved.select(*origin);
    choice_ = std::ranges::find(networks, *origin,
                                &boot::SavedNetwork::origin)->credentials;
}

}  // namespace boot_shell
