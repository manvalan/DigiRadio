// uses-cert: stamp-file GOLD 9E60-1316-33A4-910E
/// @file
/// Bytes of a chip in the detail of a reading.

#include "diag_board/hex_reading.hpp"

#include <algorithm>
#include <array>

#include "diag_board/diag_board_constants.hpp"

namespace diag {

namespace {

/// The text of a detail while it is written; the last byte stays NUL.
// uses-cert: stamp GOLD E766-4938-301B-45F4
struct DetailBuffer {
    /// Characters so far.
    std::array<char, kDetailSize> text{};
    /// How many of them are written.
    std::size_t used = 0;

    /// Adds what fits of the words.
    // uses-cert: stamp GOLD E6EE-9CFE-3C84-7700
    void append(std::string_view words) noexcept
    {
        const auto room = std::min(words.size(), kDetailSize - 1 - used);
        std::copy_n(words.begin(), room, text.begin() + used);
        used += room;
    }
};

/// Adds the two digits of a byte.
// uses-cert: stamp GOLD E9CC-7B24-762E-1AF1
void appendHex(DetailBuffer& buffer, std::uint8_t byte) noexcept
{
    const std::array<char, 2> digits{
        kUpperHexDigits[byte >> kBitsPerHexDigit],
        kUpperHexDigits[byte & kLowHexDigitMask]};
    buffer.append({digits.data(), digits.size()});
}

}  // namespace

// uses-cert: stamp GOLD 2127-69D6-39EE-E16B
Reading makeHexReading(Outcome outcome, const HexDetail& detail,
                       std::uint32_t takenAtMs) noexcept
{
    DetailBuffer buffer;
    buffer.append(detail.words);
    for (const std::uint8_t byte : detail.bytes) {
        appendHex(buffer, byte);
    }
    return makeReading(outcome, {buffer.text.data(), buffer.used},
                       takenAtMs);
}

}  // namespace diag
