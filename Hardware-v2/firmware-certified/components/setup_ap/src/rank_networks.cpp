// uses-cert: stamp-file GOLD B378-3256-AD8A-0587
/// @file
/// Order, duplicates and limit of the networks offered.

#include "setup_ap/rank_networks.hpp"

#include <algorithm>
#include <functional>
#include <utility>

#include "setup_ap/scan_constants.hpp"

namespace setup_ap {

namespace {

/// Whether the list already has this name.
// uses-cert: stamp GOLD F399-4545-7905-8E07
bool listed(const std::vector<api::WifiNetworkView>& list,
            const std::string& ssid)
{
    return std::ranges::find(list, ssid, &api::WifiNetworkView::ssid) !=
           list.end();
}

/// Whether a node adds a network a person can pick.
// uses-cert: stamp GOLD 6A94-2F69-87F5-F0D5
bool offers(const std::vector<api::WifiNetworkView>& list,
            const api::WifiNetworkView& node)
{
    return !node.ssid.empty() && !listed(list, node.ssid);
}

}  // namespace

// uses-cert: stamp GOLD 35CB-5770-8EB7-2B4E
std::vector<api::WifiNetworkView> rankNetworks(
    std::vector<api::WifiNetworkView> heard)
{
    std::ranges::stable_sort(heard, std::ranges::greater{},
                             &api::WifiNetworkView::rssi);
    std::vector<api::WifiNetworkView> ranked;
    for (api::WifiNetworkView& node : heard) {
        if (ranked.size() < kMaxListedNetworks && offers(ranked, node)) {
            ranked.push_back(std::move(node));
        }
    }
    return ranked;
}

}  // namespace setup_ap
