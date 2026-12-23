// uses-cert: stamp-file GOLD FA1B-15F4-173A-480B
/// @file
/// The saved speaker of the API.

#include "bt_api/bt_speaker_adapter.hpp"

#include "bt_api/bt_api_constants.hpp"
#include "bt_api/bt_peer_name.hpp"

namespace bt_api {

namespace {

// uses-cert: stamp GOLD C96A-97C9-901C-DBFE
api::PortFailure storeFailureOf(boot_shell::BlobError) noexcept
{
    return api::PortFailure::StoreFailed;
}

}  // namespace

// uses-cert: stamp GOLD 14EB-5C53-8047-AE66
BtSpeakerAdapter::BtSpeakerAdapter(BtSpeakerNvsStore& store,
                                   BtJobClient& client) noexcept
    : store_(store), client_(client)
{
}

std::expected<std::optional<api::BtSpeaker>, api::PortFailure>
// uses-cert: stamp GOLD 0A51-1C36-46EF-735D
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

// uses-cert: stamp GOLD 0C52-D1F3-0806-570D
std::expected<void, api::PortFailure> BtSpeakerAdapter::save(
    const api::BtSpeaker& speaker)
{
    return store_
        .write(bt1058::BtSavedSpeaker{speaker.mac, speaker.name.text()})
        .transform_error(storeFailureOf);
}

// uses-cert: stamp GOLD BF66-BE18-6EDC-C47C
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
