// uses-cert: stamp-file GOLD FFB5-3B8E-5CDF-23A4
/// @file
/// Texts a station broadcasts, held in UTF-8 in fixed memory.
#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <span>
#include <string_view>

#include "radio/rds_constants.hpp"
#include "radio/rds_latin_constants.hpp"

namespace radio {

/// Writes the UTF-8 of EBU Latin characters into out, which holds at least
/// kEbuMaxGlyphBytes per character. Returns the bytes that count: trailing
/// spaces and control codes read as spaces are left out.
[[nodiscard]] std::size_t ebuLatinToUtf8(std::span<const std::byte> text,
                                         std::span<char> out) noexcept;

/// At most N broadcast characters. It can only be made from the bytes on
/// air, so it is always valid UTF-8. Named keeps the texts apart.
// uses-cert: stamp GOLD C567-7647-FB63-F32A
template <typename Named, std::size_t N>
class BroadcastText {
public:
    /// The first N characters.
    // uses-cert: stamp GOLD A3BD-072E-655C-1704
    [[nodiscard]] static Named fromEbuLatin(
        std::span<const std::byte> characters) noexcept
    {
        Named made;
        made.size_ = ebuLatinToUtf8(
            characters.first(std::min(characters.size(), N)), made.utf8_);
        return made;
    }

    /// The UTF-8 bytes.
    // uses-cert: stamp GOLD B4EE-A726-7C17-D036
    [[nodiscard]] std::string_view view() const noexcept
    {
        return std::string_view(utf8_.data(), size_);
    }

    /// Whether there is nothing to show.
    // uses-cert: stamp GOLD 6B84-E86A-E854-F28A
    [[nodiscard]] bool empty() const noexcept
    {
        return size_ == 0;
    }

    /// Same text.
    // uses-cert: stamp GOLD 00F7-D7A6-0EE2-26B1
    [[nodiscard]] bool operator==(const BroadcastText& other) const noexcept
    {
        return view() == other.view();
    }

private:
    std::array<char, N * kEbuMaxGlyphBytes> utf8_{};
    std::size_t size_ = 0;
};

/// Programme service name: the name of the station.
// uses-cert: stamp GOLD 652E-6572-C727-C7B6
class PsName final : public BroadcastText<PsName, kPsCharacters> {};

/// RadioText, or a part of it tagged by RT+.
// uses-cert: stamp GOLD D870-019B-D57A-8D5F
class RadioText final : public BroadcastText<RadioText, kRtCharacters> {};

}  // namespace radio
