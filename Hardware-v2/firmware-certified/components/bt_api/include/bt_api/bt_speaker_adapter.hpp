// uses-cert: stamp-file GOLD 162B-CFD0-C395-12EF
/// @file
/// The saved speaker of the API: NVS, and the pairing in the module.
#pragma once

#include <expected>
#include <optional>

#include "api/bluetooth_speaker_store.hpp"
#include "bt_api/bt_job_client.hpp"
#include "bt_api/bt_speaker_nvs_store.hpp"

namespace bt_api {

/// Forgetting erases the saved speaker first, which is what succeeds; then
/// it asks the module to unpair and waits at most kForgetWait.
// uses-cert: stamp GOLD C7DE-A38F-A784-574B
class BtSpeakerAdapter final : public api::IBluetoothSpeakerStore {
public:
    /// Uses the NVS store and the client, which outlive the adapter.
    BtSpeakerAdapter(BtSpeakerNvsStore& store, BtJobClient& client) noexcept;

    /// The saved speaker.
    [[nodiscard]] std::expected<std::optional<api::BtSpeaker>,
                                api::PortFailure>
    saved() const override;

    /// Keeps the speaker.
    [[nodiscard]] std::expected<void, api::PortFailure> save(
        const api::BtSpeaker& speaker) override;

    /// Forgets it; Confirmed only when the module no longer lists it.
    [[nodiscard]] std::expected<api::BtUnpairing, api::PortFailure> clear()
        override;

private:
    BtSpeakerNvsStore& store_;
    BtJobClient& client_;
};

}  // namespace bt_api
