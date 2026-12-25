// uses-cert: stamp-file GOLD B66F-6799-8F11-90EF
/// @file
/// The tag of one page: the CRC-32 of its gzip bytes.
#pragma once

#include <array>
#include <cstdint>

#include "net_shell/page_file_constants.hpp"

namespace net_shell {

/// Names one version of a page, for the ETag of its answers. Two pages
/// with the same tag are taken to be the same page.
// uses-cert: stamp GOLD C552-DCA9-599C-45B7
class PageTag {
public:
    /// The tag of the page whose gzip bytes have this CRC-32.
    // uses-cert: stamp GOLD 1FBF-FB5F-9569-17B9
    explicit constexpr PageTag(std::uint32_t crc) noexcept : crc_(crc) {}

    /// The CRC-32 the tag stands for.
    // uses-cert: stamp GOLD 3658-7A8D-B8F0-C7E2
    [[nodiscard]] constexpr std::uint32_t crc() const noexcept
    {
        return crc_;
    }

    /// The CRC in lowercase hex, eight digits, highest first.
    [[nodiscard]] std::array<char, kPageTagDigits> text() const noexcept;

    /// The text in double quotes: the value of an ETag header.
    [[nodiscard]] std::array<char, kQuotedTagChars> quoted() const noexcept;

    /// Tags are equal when their CRCs are.
    [[nodiscard]] constexpr bool operator==(const PageTag&) const noexcept =
        default;

private:
    std::uint32_t crc_;
};

}  // namespace net_shell
