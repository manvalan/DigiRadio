// uses-cert: stamp-file GOLD 23F8-D892-0DAB-0CB8
/// @file
/// The search and the connections of the API over the orders of the module.
#pragma once

#include <expected>
#include <vector>

#include "api/bluetooth_discovery.hpp"
#include "api/bluetooth_speaker_store.hpp"
#include "bt_api/bt_job_client.hpp"

namespace bt_api {

/// Every call blocks its caller, the long worker. A connection takes any
/// address, seen by a search or not.
// uses-cert: stamp GOLD 2497-88A6-B994-D3EE
class BtDiscoveryAdapter final : public api::IBluetoothDiscovery {
public:
    /// Uses the client and the saved speaker, which outlive the adapter.
    BtDiscoveryAdapter(BtJobClient& client,
                       api::IBluetoothSpeakerStore& store) noexcept;

    /// Listens at most kInquiryMax.
    [[nodiscard]] std::expected<std::vector<api::BtScanHit>,
                                api::PortFailure>
    scan(api::BtScanDuration duration,
         core::Delay<core::ms> deadline) override;

    /// Connects, and saves the speaker only once connected.
    [[nodiscard]] std::expected<void, api::PortFailure> connect(
        const api::BtConnectRequest& request,
        core::Delay<core::ms> deadline) override;

    /// Connects the saved speaker.
    [[nodiscard]] std::expected<void, api::PortFailure> reconnect(
        core::Delay<core::ms> deadline) override;

private:
    [[nodiscard]] std::expected<void, api::PortFailure> link(
        const core::MacAddress& mac, core::Delay<core::ms> deadline);

    BtJobClient& client_;
    api::IBluetoothSpeakerStore& store_;
};

}  // namespace bt_api
