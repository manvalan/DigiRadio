// uses-cert: stamp-file GOLD E83C-DDA9-3532-8ED1
/// @file
/// The blocks of a dynamic label: message, removal and DL Plus command.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <variant>

#include "radio/dab_charset.hpp"
#include "radio/dls_constants.hpp"
#include "radio/radio_error.hpp"

namespace radio {

/// Toggle bit of a message; the link bit of DL Plus repeats it.
enum class DlsToggle : std::uint8_t { Zero, One };

/// Item toggle bit of DL Plus.
enum class ItemToggle : std::uint8_t { Zero, One };

/// Item running bit of DL Plus.
enum class ItemRunning : std::uint8_t { Stopped, Running };

/// Content type of a DL Plus tag; only those the radio shows have a name.
enum class DlPlusContentType : std::uint8_t {
    Dummy = 0,
    ItemTitle = kDlPlusItemTitle,
    ItemArtist = kDlPlusItemArtist
};

/// Position of the first character of an object in its message.
enum class CharPosition : std::uint8_t {};

/// Characters of an object after the first one.
enum class CharCount : std::uint8_t {};

/// The bytes of a message.
// uses-cert: stamp GOLD C4A1-4B73-180B-5CA4
struct DlsBytes {
    std::array<std::byte, kDlsMaxBytes> items{};
    std::size_t size{0};

    /// The bytes that count.
    // uses-cert: stamp GOLD A28D-CF4D-DC21-4189
    [[nodiscard]] std::span<const std::byte> view() const noexcept
    {
        return std::span(items).first(size);
    }

    /// Same bytes.
    [[nodiscard]] bool operator==(const DlsBytes&) const = default;
};

/// A dynamic label message.
// uses-cert: stamp GOLD 7F50-CD5C-E332-5FAB
struct DlsMessage {
    DlsToggle toggle{DlsToggle::Zero};
    DabCharset charset{DabCharset::EbuLatin};
    DlsBytes bytes{};

    /// Same message.
    [[nodiscard]] bool operator==(const DlsMessage&) const = default;
};

/// The command that clears the label.
// uses-cert: stamp GOLD D815-D810-9364-4FB3
struct DlsRemove {};

/// One tag of DL Plus.
// uses-cert: stamp GOLD 6057-466B-405D-8024
struct DlPlusTag {
    DlPlusContentType type{DlPlusContentType::Dummy};
    CharPosition start{};
    CharCount extra{};
};

/// The tags of one command.
// uses-cert: stamp GOLD 4764-0934-4FB6-B0F3
struct DlPlusTagList {
    std::array<DlPlusTag, kDlPlusMaxTags> items{};
    std::size_t size{0};

    /// The tags that count.
    // uses-cert: stamp GOLD 9D3F-2992-73EE-0B43
    [[nodiscard]] std::span<const DlPlusTag> view() const noexcept
    {
        return std::span(items).first(size);
    }
};

/// A DL Plus tags command.
// uses-cert: stamp GOLD 4FEB-82AE-8FC3-E631
struct DlPlusCommand {
    /// Toggle of the message the tags refer to.
    DlsToggle link{DlsToggle::Zero};
    ItemToggle item{ItemToggle::Zero};
    ItemRunning running{ItemRunning::Stopped};
    DlPlusTagList tags{};
};

/// One block of a dynamic label.
using DlsBlock = std::variant<DlsMessage, DlsRemove, DlPlusCommand>;

/// The block of a DLS payload of the chip. BadReply when it is cut, too
/// long, of a reserved character set, command or CId.
[[nodiscard]] RadioResult<DlsBlock> parseDlsBlock(
    std::span<const std::byte> payload) noexcept;

}  // namespace radio
