// uses-cert: stamp-file GOLD 592C-D0D1-FBAD-38FA
/// @file
/// Title and artist of DL Plus.

#include "radio/item_tags.hpp"

#include <span>

#include "radio/dab_text.hpp"

namespace radio {

namespace {

/// The text of one object.
// uses-cert: stamp GOLD 49B5-3C02-EE7B-D85B
Utf8Text<kDlsUtf8Bytes> objectOf(std::span<const char32_t> points,
                                 const DlPlusTag& tag) noexcept
{
    const auto start = static_cast<std::size_t>(tag.start);
    const std::size_t length = static_cast<std::size_t>(tag.extra) + 1;
    if (start + length > points.size()) {
        return {};
    }
    const bool deletes = length == 1 && points[start] == kDlPlusBlank;
    if (deletes) {
        return {};
    }
    return toUtf8<kDlsUtf8Bytes>(points.subspan(start, length));
}

}  // namespace

// uses-cert: stamp GOLD 50E1-8669-FBD1-9826
ItemTags itemTagsOf(const DlsMessage& message,
                    const DlPlusCommand& command) noexcept
{
    const CodePoints points =
        decodeCodePoints(message.bytes.view(), message.charset);
    ItemTags item;
    for (const DlPlusTag& tag : command.tags.view()) {
        if (tag.type == DlPlusContentType::ItemTitle) {
            item.title = objectOf(points.view(), tag);
        }
        if (tag.type == DlPlusContentType::ItemArtist) {
            item.artist = objectOf(points.view(), tag);
        }
    }
    return item;
}

}  // namespace radio
