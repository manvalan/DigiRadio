// uses-cert: stamp-file GOLD B8C3-CE3A-0DAA-DB74
/// @file
/// The groups a station sends, for the tests of the text decoders.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

#include "rds_frames.hpp"
#include "rds_test_constants.hpp"

namespace radio_test {

/// Two characters in a block, the first one high.
// uses-cert: stamp GOLD 2537-9D98-38A2-0137
[[nodiscard]] inline std::uint16_t pairOf(std::string_view text,
                                          std::size_t at) noexcept
{
    const auto high = static_cast<std::uint8_t>(text[at]);
    const auto low = static_cast<std::uint8_t>(text[at + 1]);
    return static_cast<std::uint16_t>((high << kByteBits) | low);
}

/// The 0B group of one segment of an eight-character name.
// uses-cert: stamp GOLD 7A16-759F-EF5F-5DE2
[[nodiscard]] inline radio::RdsGroup psGroup(std::string_view name,
                                             std::size_t segment,
                                             std::uint8_t errors = 0) noexcept
{
    const auto blockB = static_cast<std::uint16_t>(kType0B + segment);
    return groupOf(
        {{kPi, blockB, kPi, pairOf(name, segment * 2)}, errors});
}

/// Gives the decoder the four segments of a name.
template <typename Decoder>
// uses-cert: stamp GOLD 8EA1-5053-FF9E-32EA
void feedPs(Decoder& decoder, std::string_view name, std::uint8_t errors = 0)
{
    for (std::size_t segment = 0; segment < kPsSegmentCount; ++segment) {
        decoder.apply(psGroup(name, segment, errors));
    }
}

}  // namespace radio_test
