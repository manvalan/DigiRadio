// uses-cert: stamp-file GOLD 5887-D6DA-9D6C-AAF7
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

// uses-cert: stamp GOLD 32AA-E6A9-55F9-AA30
SavedNetworkScan::SavedNetworkScan(const SavedScanParts& parts) noexcept
    : parts_(parts)
{
}

// uses-cert: stamp GOLD 3407-A9A7-2104-99EE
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

// uses-cert: stamp GOLD 88E5-C895-8A29-584D
std::optional<boot::WifiCredentials> SavedNetworkScan::choice() const
{
    return choice_;
}

// uses-cert: stamp GOLD 80E6-34FB-D203-2125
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
// uses-cert: stamp GOLD F8B9-2D41-4059-8494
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

// uses-cert: stamp GOLD 4486-560E-3975-256E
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
