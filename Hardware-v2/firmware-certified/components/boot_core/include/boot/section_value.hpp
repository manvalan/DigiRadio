// uses-cert: stamp-file GOLD B1C8-6AA7-4DAF-DC83
/// @file
/// The value of a member a chapter adds to the health card.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>

#include "core/quantity.hpp"
#include "core/units.hpp"

namespace boot {

/// Why a text is not the value of a section.
enum class SectionValueError : std::uint8_t { Empty, TooLarge, NotJson };

/// A value a section can write: one JSON value (RFC 8259), at most
/// kMaxHealthSectionBytes long and kMaxSectionValueDepth containers deep.
// uses-cert: stamp GOLD 87FC-D07C-482A-F7A9
class SectionValue {
public:
    /// The value, or why the text cannot be one. Pure.
    [[nodiscard]] static std::expected<SectionValue, SectionValueError> make(
        std::string json);

    /// The JSON text, valid as long as the value.
    [[nodiscard]] std::string_view text() const noexcept;

    /// The length of the text.
    [[nodiscard]] core::Size<core::bytes> size() const noexcept;

private:
    /// Only make() builds a value.
    explicit SectionValue(std::string json) noexcept;

    std::string json_;
};

/// The value of the text, or nullopt when it cannot be one.
[[nodiscard]] std::optional<SectionValue> sectionValueOrNone(
    std::string json);

}  // namespace boot
