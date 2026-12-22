// uses-cert: stamp-file GOLD 067F-4E6C-2E9C-E3C7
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

namespace radio_test {

/// Which of the two texts of a station: the A/B flag of block B.
enum class RtFlag : std::uint16_t { First = 0, Second = kRtFlagBit };

/// The 2A group of one segment; text is padded by the caller.
// uses-cert: stamp GOLD F28C-3ADF-DB65-701B
[[nodiscard]] inline radio::RdsGroup rtGroup(std::string_view text,
                                             std::size_t segment,
                                             RtFlag flag = RtFlag::First,
                                             std::uint8_t errors = 0) noexcept
{
    const auto blockB = static_cast<std::uint16_t>(
        kType2A + segment + static_cast<std::uint16_t>(flag));
    const std::size_t at = segment * kRtWidthA;
    return groupOf(
        {{kPi, blockB, pairOf(text, at), pairOf(text, at + 2)}, errors});
}

/// The 2B group of one segment: two characters in block D.
// uses-cert: stamp GOLD F2E1-3C74-6A77-86DC
[[nodiscard]] inline radio::RdsGroup rtGroupB(std::string_view text,
                                              std::size_t segment) noexcept
{
    const auto blockB = static_cast<std::uint16_t>(kType2B + segment);
    return groupOf({{kPi, blockB, kPi, pairOf(text, segment * 2)}, 0});
}

/// Gives the decoder every 2A segment of the text.
template <typename Decoder>
// uses-cert: stamp GOLD 4722-92B9-5110-D2F8
void feedRt(Decoder& decoder, std::string_view text,
            RtFlag flag = RtFlag::First, std::uint8_t errors = 0)
{
    for (std::size_t segment = 0; segment * kRtWidthA < text.size();
         ++segment) {
        decoder.apply(rtGroup(text, segment, flag, errors));
    }
}

}  // namespace radio_test
