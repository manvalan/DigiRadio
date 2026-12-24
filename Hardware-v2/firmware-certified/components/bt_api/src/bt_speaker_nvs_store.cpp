// uses-cert: stamp-file GOLD 2548-C7BA-D413-8AD4
/// @file
/// The saved speaker in NVS.

#include "bt_api/bt_speaker_nvs_store.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "bt_api/bt_api_constants.hpp"

namespace bt_api {

namespace {

/// Where the length of the name is, right after the address.
constexpr std::size_t kLengthAt = kSpeakerHeaderBytes - 1;

/// The speaker of a blob; nothing when it is not one.
// uses-cert: stamp GOLD 2CA5-548C-B934-FE13
std::optional<bt1058::BtSavedSpeaker> decode(
    std::span<const std::uint8_t> blob)
{
    if (blob.size() < kSpeakerHeaderBytes ||
        blob.front() != kSpeakerBlobVersion ||
        blob[kLengthAt] != blob.size() - kSpeakerHeaderBytes) {
        return std::nullopt;
    }
    std::array<std::uint8_t, core::MacAddressTag::kLength> mac{};
    std::ranges::copy(blob.subspan(1, mac.size()), mac.begin());
    const auto name = blob.subspan(kSpeakerHeaderBytes);
    return bt1058::BtSavedSpeaker{bt1058::BtMac(mac),
                                  std::string(name.begin(), name.end())};
}

/// The blob of a speaker.
// uses-cert: stamp GOLD BBFA-F151-4E89-3B87
std::vector<std::uint8_t> encode(const bt1058::BtSavedSpeaker& speaker)
{
    const auto length = std::min(speaker.name.size(), kSpeakerNameMax);
    std::vector<std::uint8_t> blob{kSpeakerBlobVersion};
    const auto mac = speaker.mac.bytes();
    blob.insert(blob.end(), mac.begin(), mac.end());
    blob.push_back(static_cast<std::uint8_t>(length));
    blob.insert(blob.end(), speaker.name.begin(),
                speaker.name.begin() + static_cast<std::ptrdiff_t>(length));
    return blob;
}

}  // namespace

// uses-cert: stamp GOLD C81F-E45C-EE46-EA4E
BtSpeakerNvsStore::BtSpeakerNvsStore(boot_shell::IEspNvsApi& nvs,
                                     const char* nameSpace) noexcept
    : blobs_(nvs, nameSpace)
{
}

std::expected<std::optional<bt1058::BtSavedSpeaker>, boot_shell::BlobError>
// uses-cert: stamp GOLD C82B-AA76-1BC4-453F
BtSpeakerNvsStore::saved() const
{
    std::array<std::uint8_t, kSpeakerBlobMax> buffer{};
    const auto size = blobs_.read(kSpeakerKey, buffer);
    if (!size) {
        if (size.error() == boot_shell::BlobError::TooLarge) {
            return std::nullopt;
        }
        return std::unexpected(size.error());
    }
    if (!*size) {
        return std::nullopt;
    }
    return decode(std::span(buffer).first(**size));
}

// uses-cert: stamp GOLD 5E84-FA9F-416B-D407
std::expected<void, boot_shell::BlobError> BtSpeakerNvsStore::write(
    const bt1058::BtSavedSpeaker& speaker)
{
    return blobs_.write(kSpeakerKey, encode(speaker));
}

// uses-cert: stamp GOLD 69C1-855C-9730-D825
std::expected<void, boot_shell::BlobError> BtSpeakerNvsStore::erase()
{
    return blobs_.erase(kSpeakerKey);
}

// uses-cert: stamp GOLD 3ED0-BF36-1824-91AE
std::optional<bt1058::BtMac> BtSpeakerNvsStore::address() const
{
    const auto speaker = saved();
    if (!speaker || !*speaker) {
        return std::nullopt;
    }
    return (*speaker)->mac;
}

}  // namespace bt_api
