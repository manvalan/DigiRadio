// uses-cert: stamp-file GOLD 5F68-D72E-3865-BBDA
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
// uses-cert: stamp GOLD C219-E884-E5C1-01F1
std::string crcText(std::uint32_t crc)
{
    std::array<char, kCrcTextSize> text{};
    std::snprintf(text.data(), text.size(), kCrcFormat,
                  static_cast<unsigned long>(crc));
    return text.data();
}

/// The identity of one image, marked when its CRC differs.
// uses-cert: stamp GOLD CC0C-BB1F-3854-43F8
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

}  // namespace

// uses-cert: stamp GOLD 364A-CD54-6FAE-20CB
std::string renderStoreMember(const radio::StoreReport& store)
{
    boot::JsonObjectBuilder json;
    json.addText(kStoreStateField,
                 kStoreStateNames[std::to_underlying(store.state)]);
    if (store.state == radio::StoreState::Absent) {
        return json.str();
    }
    for (std::size_t i = 0; i < radio::kStoreBlobCount; ++i) {
        json.addLiteral(kStoreImageNames[i], renderImage(store.images[i]));
    }
    return json.str();
}

}  // namespace radio_health
