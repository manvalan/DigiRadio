// uses-cert: stamp-file GOLD D165-0F31-B39D-2D22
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

/// A value a section can write: not empty and at most
/// kMaxHealthSectionBytes long. Its JSON syntax is proven by the tests of
/// the section that builds it.
// uses-cert: stamp GOLD D0E8-7BF5-9B05-593E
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
