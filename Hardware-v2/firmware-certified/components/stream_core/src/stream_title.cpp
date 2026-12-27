// uses-cert: stamp-file GOLD 2B17-E5DD-012C-152C
/// @file
/// A title taken from the bytes of a station one character at a time.

#include "stream/stream_title.hpp"

#include <algorithm>

#include "svc/utf8_text.hpp"

namespace stream {

namespace {

/// The next bytes of a title: what they show and how many they are.
// uses-cert: stamp GOLD 02C7-2B81-68C9-E7A4
struct Piece {
    std::string_view shown;
    std::size_t consumed;
};

/// Length of the printable character the text starts with, 0 when none.
// uses-cert: stamp GOLD EB21-A299-C932-C3C6
std::size_t characterBytes(std::string_view raw) noexcept
{
    const std::size_t longest = std::min(raw.size(), kMaxUtf8Bytes);
    for (std::size_t length = 1; length <= longest; ++length) {
        if (svc::isPrintableUtf8(raw.substr(0, length))) {
            return length;
        }
    }
    return 0;
}

// uses-cert: stamp GOLD 16D5-E9EA-593D-7E07
bool isControl(char character) noexcept
{
    const auto value = static_cast<unsigned char>(character);
    return value < kFirstPrintableByte || value == kDeleteByte;
}

// uses-cert: stamp GOLD DDA9-E66B-14F4-A98C
Piece firstPiece(std::string_view raw) noexcept
{
    const std::size_t length = characterBytes(raw);
    if (length > 0) {
        return {raw.substr(0, length), length};
    }
    return {isControl(raw.front()) ? std::string_view() : kBadByteText, 1};
}

}  // namespace

// uses-cert: stamp GOLD E3E0-7E4C-165D-7BE7
StreamTitle StreamTitle::fromBytes(std::string_view raw) noexcept
{
    StreamTitle title;
    while (!raw.empty()) {
        const Piece piece = firstPiece(raw);
        if (title.size_ + piece.shown.size() > kMaxTitleBytes) {
            break;
        }
        std::ranges::copy(piece.shown, title.chars_.begin() + title.size_);
        title.size_ += piece.shown.size();
        raw.remove_prefix(piece.consumed);
    }
    return title;
}

// uses-cert: stamp GOLD 8514-89EF-720D-C4F9
std::string_view StreamTitle::text() const noexcept
{
    return std::string_view(chars_.data(), size_);
}

// uses-cert: stamp GOLD 2A68-5DA9-4E55-758A
bool StreamTitle::empty() const noexcept { return size_ == 0; }

// uses-cert: stamp GOLD 66B4-9DE1-69F9-84B4
bool StreamTitle::operator==(const StreamTitle& other) const noexcept
{
    return text() == other.text();
}

}  // namespace stream
