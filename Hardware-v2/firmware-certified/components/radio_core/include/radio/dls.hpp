// uses-cert: stamp-file GOLD 3498-8F5F-0340-B66F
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
// uses-cert: stamp GOLD 7B7D-9964-6C97-2CC1
struct DlsBytes {
    std::array<std::byte, kDlsMaxBytes> items{};
    std::size_t size{0};

    /// The bytes that count.
    // uses-cert: stamp GOLD A6C2-1427-74BE-2252
    [[nodiscard]] std::span<const std::byte> view() const noexcept
    {
        return std::span(items).first(size);
    }

    /// Same bytes.
    [[nodiscard]] bool operator==(const DlsBytes&) const = default;
};

/// A dynamic label message.
// uses-cert: stamp GOLD F8B5-0A5B-F1B4-9491
struct DlsMessage {
    DlsToggle toggle{DlsToggle::Zero};
    DabCharset charset{DabCharset::EbuLatin};
    DlsBytes bytes{};

    /// Same message.
    [[nodiscard]] bool operator==(const DlsMessage&) const = default;
};

/// The command that clears the label.
// uses-cert: stamp GOLD B3EB-61A3-815B-027E
struct DlsRemove {};

/// One tag of DL Plus.
// uses-cert: stamp GOLD 1292-3B57-B709-3B70
struct DlPlusTag {
    DlPlusContentType type{DlPlusContentType::Dummy};
    CharPosition start{};
    CharCount extra{};
};

/// The tags of one command.
// uses-cert: stamp GOLD 5D05-2A1B-BE51-B06A
struct DlPlusTagList {
    std::array<DlPlusTag, kDlPlusMaxTags> items{};
    std::size_t size{0};

    /// The tags that count.
    // uses-cert: stamp GOLD 8E4F-A298-A288-05AD
    [[nodiscard]] std::span<const DlPlusTag> view() const noexcept
    {
        return std::span(items).first(size);
    }
};

/// A DL Plus tags command.
// uses-cert: stamp GOLD 05D1-BC89-D939-FB4F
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
