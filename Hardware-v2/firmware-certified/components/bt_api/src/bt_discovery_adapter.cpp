// uses-cert: stamp-file GOLD 641F-0F6F-E339-0E26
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
// uses-cert: stamp GOLD 8B4B-0A32-56E6-DED2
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

// uses-cert: stamp GOLD 0448-38F6-8449-60D0
BtDiscoveryAdapter::BtDiscoveryAdapter(
    BtJobClient& client, api::IBluetoothSpeakerStore& store) noexcept
    : client_(client), store_(store)
{
}

std::expected<std::vector<api::BtScanHit>, api::PortFailure>
// uses-cert: stamp GOLD 8B9B-3CFB-C0EC-EA8E
BtDiscoveryAdapter::scan(api::BtScanDuration duration,
                         core::Delay<core::ms> deadline)
{
    const bt1058::BtScanOrder order{
        std::min(duration.value(), kInquiryMax)};
    return client_.run(order, std::min(deadline, kScanWaitMax))
        .transform(hitsOf);
}

// uses-cert: stamp GOLD 994A-19DC-7BA3-3CC8
std::expected<void, api::PortFailure> BtDiscoveryAdapter::connect(
    const api::BtConnectRequest& request, core::Delay<core::ms> deadline)
{
    const auto linked = link(request.mac, deadline);
    if (!linked || request.memory != api::SpeakerMemory::Keep) {
        return linked;
    }
    return store_.save(api::BtSpeaker{request.mac, request.name});
}

// uses-cert: stamp GOLD 04B4-72E0-EDCD-DF77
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

// uses-cert: stamp GOLD 3B26-7785-7FEC-5EFE
std::expected<void, api::PortFailure> BtDiscoveryAdapter::link(
    const core::MacAddress& mac, core::Delay<core::ms> deadline)
{
    const bt1058::BtConnectOrder order{mac,
                                       std::min(deadline, kConnectBudget)};
    return client_.run(order, std::min(deadline, kConnectWaitMax))
        .transform([](const bt1058::BtScanList&) {});
}

}  // namespace bt_api
