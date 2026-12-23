// uses-cert: stamp-file GOLD 87F8-88E3-7103-7AC6
/// @file
/// The search and the connections of the API.

#include "bt_api/bt_discovery_adapter.hpp"

#include <algorithm>
#include <cstdint>

#include "bt_api/bt_api_constants.hpp"
#include "bt_api/bt_peer_name.hpp"

namespace bt_api {

namespace {

/// The speakers as the API lists them, numbered from zero.
// uses-cert: stamp GOLD 3BD7-289F-07BF-1469
std::vector<api::BtScanHit> hitsOf(const bt1058::BtScanList& found)
{
    std::vector<api::BtScanHit> hits;
    for (const bt1058::BtScanEntry& entry : found) {
        const api::BtDeviceIndex index{
            static_cast<std::uint8_t>(hits.size())};
        hits.push_back(api::BtScanHit{
            {index, entry.mac, peerNameOf(entry.name)}, entry.rssi});
    }
    return hits;
}

}  // namespace

// uses-cert: stamp GOLD 47EE-AD61-89A5-E402
BtDiscoveryAdapter::BtDiscoveryAdapter(
    BtJobClient& client, api::IBluetoothSpeakerStore& store) noexcept
    : client_(client), store_(store)
{
}

std::expected<std::vector<api::BtScanHit>, api::PortFailure>
// uses-cert: stamp GOLD D65D-CB6F-7B4F-12CE
BtDiscoveryAdapter::scan(api::BtScanDuration duration,
                         core::Delay<core::ms> deadline)
{
    const bt1058::BtScanOrder order{
        std::min(duration.value(), kInquiryMax)};
    return client_.run(order, std::min(deadline, kScanWaitMax))
        .transform(hitsOf);
}

// uses-cert: stamp GOLD 94E5-C28F-0102-6730
std::expected<void, api::PortFailure> BtDiscoveryAdapter::connect(
    const api::BtConnectRequest& request, core::Delay<core::ms> deadline)
{
    const auto linked = link(request.mac, deadline);
    if (!linked || request.memory != api::SpeakerMemory::Keep) {
        return linked;
    }
    return store_.save(api::BtSpeaker{request.mac, request.name});
}

// uses-cert: stamp GOLD AA06-D6E5-ECBE-2122
std::expected<void, api::PortFailure> BtDiscoveryAdapter::reconnect(
    core::Delay<core::ms> deadline)
{
    const auto saved = store_.saved();
    if (!saved) {
        return std::unexpected(saved.error());
    }
    if (!*saved) {
        return std::unexpected(api::PortFailure::NotFound);
    }
    return link((*saved)->mac, deadline);
}

// uses-cert: stamp GOLD 7480-0313-CDF4-9C1F
std::expected<void, api::PortFailure> BtDiscoveryAdapter::link(
    const core::MacAddress& mac, core::Delay<core::ms> deadline)
{
    const bt1058::BtConnectOrder order{mac,
                                       std::min(deadline, kConnectBudget)};
    return client_.run(order, std::min(deadline, kConnectWaitMax))
        .transform([](const bt1058::BtScanList&) {});
}

}  // namespace bt_api
