// uses-cert: stamp-file GOLD F90C-E224-14CA-F2ED
/// @file
/// Members of the "store" object, in the order the card shows them.

#include "radio_health/store_member.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <utility>

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"
#include "radio_health/store_member_constants.hpp"

namespace radio_health {

namespace {

/// The CRC as the card shows it.
// uses-cert: stamp GOLD CBD1-C6D0-A612-FD0F
std::string crcText(std::uint32_t crc)
{
    std::array<char, kCrcTextSize> text{};
    std::snprintf(text.data(), text.size(), kCrcFormat,
                  static_cast<unsigned long>(crc));
    return text.data();
}

/// The identity of one image, marked when its CRC differs.
// uses-cert: stamp GOLD 442E-B642-6D33-6776
std::string renderImage(const radio::ImageReport& image)
{
    boot::JsonObjectBuilder json;
    json.addNumber(kImageSizeField,
                   static_cast<std::uint64_t>(image.size.value()));
    json.addText(kImageCrcField, crcText(image.crc32.value()));
    if (image.verdict != radio::ImageVerdict::Good) {
        json.addLiteral(kImageOkField, boot::kJsonFalse);
    }
    return json.str();
}

/// Writes the copy in use and, for the internal one, why.
// uses-cert: stamp GOLD 7603-75B0-77D9-57AB
void addSource(boot::JsonObjectBuilder& json,
               const radio::SourceChoice& source)
{
    json.addText(kStoreSourceField,
                 kStoreSourceNames[std::to_underlying(source.kind())]);
    if (const auto why = source.reason()) {
        json.addText(kStoreReasonField,
                     kFallbackReasonNames[std::to_underlying(*why)]);
    }
}

}  // namespace

// uses-cert: stamp GOLD 7CF7-1E13-3594-310F
std::string renderStoreMember(const radio::ImagesReport& images)
{
    const radio::StoreReport& store = images.store;
    boot::JsonObjectBuilder json;
    json.addText(kStoreStateField,
                 kStoreStateNames[std::to_underlying(store.state)]);
    addSource(json, images.source);
    if (store.state == radio::StoreState::Absent) {
        return json.str();
    }
    for (std::size_t i = 0; i < radio::kStoreBlobCount; ++i) {
        json.addLiteral(kStoreImageNames[i], renderImage(store.images[i]));
    }
    return json.str();
}

}  // namespace radio_health
