// uses-cert: stamp-file GOLD B2D7-F497-24D7-A961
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
// uses-cert: stamp GOLD D1BF-2E32-6995-0ACC
template <typename Named, std::size_t N>
class BroadcastText {
public:
    /// The first N characters.
    // uses-cert: stamp GOLD E3E9-BBC0-1D73-3EE5
    [[nodiscard]] static Named fromEbuLatin(
        std::span<const std::byte> characters) noexcept
    {
        Named made;
        made.size_ = ebuLatinToUtf8(
            characters.first(std::min(characters.size(), N)), made.utf8_);
        return made;
    }

    /// The UTF-8 bytes.
    // uses-cert: stamp GOLD AD4B-B1C0-9315-9F9F
    [[nodiscard]] std::string_view view() const noexcept
    {
        return std::string_view(utf8_.data(), size_);
    }

    /// Whether there is nothing to show.
    // uses-cert: stamp GOLD 49F9-7331-9E1E-13E8
    [[nodiscard]] bool empty() const noexcept
    {
        return size_ == 0;
    }

    /// Same text.
    // uses-cert: stamp GOLD 67C8-DA3C-9D88-59AB
    [[nodiscard]] bool operator==(const BroadcastText& other) const noexcept
    {
        return view() == other.view();
    }

private:
    std::array<char, N * kEbuMaxGlyphBytes> utf8_{};
    std::size_t size_ = 0;
};

/// Programme service name: the name of the station.
// uses-cert: stamp GOLD EF9F-6A99-506B-9AC8
class PsName final : public BroadcastText<PsName, kPsCharacters> {};

/// RadioText, or a part of it tagged by RT+.
// uses-cert: stamp GOLD 016C-343E-837C-5703
class RadioText final : public BroadcastText<RadioText, kRtCharacters> {};

}  // namespace radio
