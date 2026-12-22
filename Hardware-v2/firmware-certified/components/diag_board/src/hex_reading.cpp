// uses-cert: stamp-file GOLD 583A-91EC-0954-AFA2
/// @file
/// Bytes of a chip in the detail of a reading.

#include "diag_board/hex_reading.hpp"

#include <algorithm>
#include <array>

#include "diag_board/diag_board_constants.hpp"

namespace diag {

namespace {

/// The text of a detail while it is written; the last byte stays NUL.
// uses-cert: stamp GOLD D765-7C98-9C8F-EFFC
struct DetailBuffer {
    /// Characters so far.
    std::array<char, kDetailSize> text{};
    /// How many of them are written.
    std::size_t used = 0;

    /// Adds what fits of the words.
    // uses-cert: stamp GOLD F2CB-0335-09C9-D2B1
    void append(std::string_view words) noexcept
    {
        const auto room = std::min(words.size(), kDetailSize - 1 - used);
        std::copy_n(words.begin(), room, text.begin() + used);
        used += room;
    }
};

/// Adds the two digits of a byte.
// uses-cert: stamp GOLD C8BC-6A57-DF1F-E1FB
void appendHex(DetailBuffer& buffer, std::uint8_t byte) noexcept
{
    const std::array<char, 2> digits{
        kUpperHexDigits[byte >> kBitsPerHexDigit],
        kUpperHexDigits[byte & kLowHexDigitMask]};
    buffer.append({digits.data(), digits.size()});
}

}  // namespace

// uses-cert: stamp GOLD D36D-EE9E-2BED-9CE9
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
