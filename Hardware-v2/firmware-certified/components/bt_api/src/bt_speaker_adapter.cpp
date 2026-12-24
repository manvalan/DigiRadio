// uses-cert: stamp-file GOLD 2406-7432-21C1-CC61
/// @file
/// The saved speaker of the API.

#include "bt_api/bt_speaker_adapter.hpp"

#include "bt_api/bt_api_constants.hpp"
#include "bt_api/bt_peer_name.hpp"

namespace bt_api {

namespace {

// uses-cert: stamp GOLD D753-3CB1-AE24-D825
api::PortFailure storeFailureOf(boot_shell::BlobError) noexcept
{
    return api::PortFailure::StoreFailed;
}

}  // namespace

// uses-cert: stamp GOLD 5ED5-D751-6324-1D96
BtSpeakerAdapter::BtSpeakerAdapter(BtSpeakerNvsStore& store,
                                   BtJobClient& client) noexcept
    : store_(store), client_(client)
{
}

std::expected<std::optional<api::BtSpeaker>, api::PortFailure>
// uses-cert: stamp GOLD 0B86-21C9-10F1-7EEB
BtSpeakerAdapter::saved() const
{
    const auto kept = store_.saved();
    if (!kept) {
        return std::unexpected(api::PortFailure::StoreFailed);
    }
    return kept->transform([](const bt1058::BtSavedSpeaker& speaker) {
        return api::BtSpeaker{speaker.mac, peerNameOf(speaker.name)};
    });
}

// uses-cert: stamp GOLD 4E2B-06DB-122D-9415
std::expected<void, api::PortFailure> BtSpeakerAdapter::save(
    const api::BtSpeaker& speaker)
{
    return store_
        .write(bt1058::BtSavedSpeaker{speaker.mac, speaker.name.text()})
        .transform_error(storeFailureOf);
}

// uses-cert: stamp GOLD 4407-D71C-F5FD-9DFA
std::expected<api::BtUnpairing, api::PortFailure> BtSpeakerAdapter::clear()
{
    const auto address = store_.address();
    if (!store_.erase()) {
        return std::unexpected(api::PortFailure::StoreFailed);
    }
    if (!address ||
        !client_.run(bt1058::BtForgetOrder{*address}, kForgetWait)) {
        return api::BtUnpairing::NotConfirmed;
    }
    return api::BtUnpairing::Confirmed;
}

}  // namespace bt_api
