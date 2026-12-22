// uses-cert: stamp-file GOLD 7D8D-4A16-D5FB-FBD7
/// @file
/// Title and artist of DL Plus.

#include "radio/item_tags.hpp"

#include <span>

#include "radio/dab_text.hpp"

namespace radio {

namespace {

/// The text of one object.
// uses-cert: stamp GOLD 3CA6-5F72-E5EA-724A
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

// uses-cert: stamp GOLD F3BE-EC7B-CB44-E3CB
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
