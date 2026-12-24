// uses-cert: stamp-file GOLD 78C4-1196-B57E-D9DE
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
// uses-cert: stamp GOLD E381-AAD8-85A9-8D6B
[[nodiscard]] inline std::uint16_t pairOf(std::string_view text,
                                          std::size_t at) noexcept
{
    const auto high = static_cast<std::uint8_t>(text[at]);
    const auto low = static_cast<std::uint8_t>(text[at + 1]);
    return static_cast<std::uint16_t>((high << kRdsByteWidth) | low);
}

/// The 0B group of one segment of an eight-character name.
// uses-cert: stamp GOLD 9179-F6D6-003D-75E0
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
// uses-cert: stamp GOLD D211-EE7F-10C1-D7C2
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
// uses-cert: stamp GOLD 2A48-CBD2-7153-0B2E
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
// uses-cert: stamp GOLD D60D-F72C-1380-7DAB
[[nodiscard]] inline radio::RdsGroup rtGroupB(std::string_view text,
                                              std::size_t segment) noexcept
{
    const auto blockB = static_cast<std::uint16_t>(kType2B + segment);
    return groupOf({{kPi, blockB, kPi, pairOf(text, segment * 2)}, 0});
}

/// Gives the decoder every 2A segment of the text.
template <typename Decoder>
// uses-cert: stamp GOLD 70C5-FFC1-8AC6-6A7E
void feedRt(Decoder& decoder, std::string_view text,
            RtFlag flag = RtFlag::First, std::uint8_t errors = 0)
{
    for (std::size_t segment = 0; segment * kRtWidthA < text.size();
         ++segment) {
        decoder.apply(rtGroup(text, segment, flag, errors));
    }
}

}  // namespace radio_test

namespace radio_test {

/// The 3A group that says the carrier group holds RT+.
// uses-cert: stamp GOLD 40F3-383C-EFEE-7A3E
[[nodiscard]] inline radio::RdsGroup odaGroup(std::uint16_t aid,
                                              std::uint8_t errors = 0) noexcept
{
    return groupOf({{kPi, kType3A | kCarrierCode, 0, aid}, errors});
}

/// An RT+ group: item running or not, and two tags packed as on air.
// uses-cert: stamp GOLD 828B-D1FC-EF8C-A34C
[[nodiscard]] inline radio::RdsGroup plusGroup(
    const RtPlusWords& blocks,
    std::uint8_t errors = 0) noexcept
{
    return groupOf({{kPi, blocks[0], blocks[1], blocks[2]}, errors});
}

}  // namespace radio_test
