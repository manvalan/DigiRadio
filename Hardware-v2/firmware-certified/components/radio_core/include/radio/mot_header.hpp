// uses-cert: stamp-file GOLD AF8B-6488-4772-2D6E
/// @file
/// The MOT header of a picture of the slideshow (ETSI EN 301 234 and ETSI
/// TS 101 499, MOT header mode).
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <variant>

#include "core/ids.hpp"
#include "core/quantity.hpp"
#include "radio/radio_error.hpp"
#include "radio/slide_constants.hpp"

namespace radio {

/// Format of a picture.
enum class ImageType : std::uint8_t { Jpeg, Png };

/// A header of a picture, or a new header for one already sent.
enum class HeaderKind : std::uint8_t { Picture, Update };

/// The ContentName of an object: what tells one picture from another. The
/// first byte is its character set.
// uses-cert: stamp GOLD A429-BB56-5F1E-54EF
class ContentName {
public:
    /// The empty name, of no object.
    ContentName() = default;

    /// The name of these bytes, nothing when there are none.
    [[nodiscard]] static std::optional<ContentName> of(
        std::span<const std::byte> bytes) noexcept;

    /// Same name.
    [[nodiscard]] bool operator==(const ContentName&) const = default;

private:
    std::array<std::byte, kContentNameMaxBytes> head_{};
    std::size_t size_{0};
    core::Crc32 print_{0};
};

/// Show the picture as soon as it arrives ("Now").
// uses-cert: stamp GOLD 6A11-3F0A-9E70-5231
struct TriggerNow {
    /// Always the same.
    [[nodiscard]] bool operator==(const TriggerNow&) const = default;
};

/// The header says nothing about when.
// uses-cert: stamp GOLD F366-AF9C-F6F1-D211
struct TriggerAbsent {
    /// Always the same.
    [[nodiscard]] bool operator==(const TriggerAbsent&) const = default;
};

/// When to show a picture: now, at a UTC time in seconds from 1970, or
/// unsaid.
using TriggerTime =
    std::variant<TriggerNow, core::Delay<core::s>, TriggerAbsent>;

/// What the header of a picture says.
// uses-cert: stamp GOLD 4AB6-B95C-F977-581A
struct MotHeader {
    /// What it describes.
    HeaderKind kind{HeaderKind::Picture};
    /// Bytes of the picture, none for an update.
    core::Size<core::bytes> body{0};
    /// Its format.
    ImageType image{ImageType::Jpeg};
    /// Its name.
    ContentName name{};
    /// When to show it.
    TriggerTime trigger{TriggerAbsent{}};
};

/// The header of these bytes, which are one whole header. BadReply when
/// HeaderSize does not match, the body of a picture is empty or larger
/// than a slot, it is neither a JPEG or PNG picture nor an update, there
/// is no ContentName or a parameter is broken.
[[nodiscard]] RadioResult<MotHeader> parseMotHeader(
    std::span<const std::byte> bytes) noexcept;

}  // namespace radio
