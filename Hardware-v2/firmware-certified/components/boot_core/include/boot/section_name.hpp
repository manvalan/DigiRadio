// uses-cert: stamp-file GOLD F8A7-CCCE-82EB-745F
/// @file
/// The name of a member a chapter adds to the health card.
#pragma once

#include <algorithm>
#include <cstdint>
#include <expected>
#include <string_view>

#include "boot/health_section_constants.hpp"

namespace boot {

/// Why a text is not the name of a section.
enum class SectionNameError : std::uint8_t {
    Empty,
    TooLong,
    BadCharacter,
    Reserved
};

/// A name a section can take: not empty, not too long, made of the
/// characters of kSectionNameAlphabet and not one of the members the card
/// already has. It does not own the text, which must outlive the name.
// uses-cert: stamp GOLD 94C8-5183-4C4A-32D1
class SectionName {
public:
    /// The name, or why the text cannot be one. Pure.
    [[nodiscard]] static constexpr std::expected<SectionName,
                                                 SectionNameError>
    // uses-cert: stamp GOLD 700C-BD77-8C9D-45DB
    check(std::string_view text) noexcept
    {
        if (text.empty()) {
            return std::unexpected(SectionNameError::Empty);
        }
        if (text.size() > kMaxHealthSectionNameBytes) {
            return std::unexpected(SectionNameError::TooLong);
        }
        if (text.find_first_not_of(kSectionNameAlphabet) !=
            std::string_view::npos) {
            return std::unexpected(SectionNameError::BadCharacter);
        }
        if (std::ranges::find(kReservedHealthNames, text) !=
            kReservedHealthNames.end()) {
            return std::unexpected(SectionNameError::Reserved);
        }
        return SectionName{text};
    }

    /// A constant name; a text that cannot be one does not compile.
    // uses-cert: stamp GOLD 1F29-32D7-92FF-FFE6
    [[nodiscard]] static consteval SectionName fixed(std::string_view text)
    {
        return check(text).value();
    }

    /// The text of the name.
    // uses-cert: stamp GOLD DAEE-A5D3-5568-D9DC
    [[nodiscard]] constexpr std::string_view text() const noexcept
    {
        return text_;
    }

private:
    /// Only check() builds a name.
    // uses-cert: stamp GOLD F018-D6C0-323C-4F9D
    constexpr explicit SectionName(std::string_view text) noexcept
        : text_(text)
    {
    }

    std::string_view text_;
};

}  // namespace boot
