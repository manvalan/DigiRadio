// uses-cert: stamp-file GOLD 7BE2-8D1E-F6D2-6A35
/// @file
/// The RDS group.

#include "radio/rds_group.hpp"

#include <algorithm>

namespace radio {

// uses-cert: stamp GOLD F36B-4F7F-374B-FBE3
RdsGroup::RdsGroup(std::span<const std::byte, kRdsGroupBytes> raw) noexcept
    : errors_(raw.front())
{
    std::ranges::copy(raw.subspan<1>(), blocks_.begin());
}

// uses-cert: stamp GOLD 2C50-26D8-C1E2-1C07
RdsGroupCode RdsGroup::code() const noexcept
{
    return {static_cast<std::uint8_t>(word(RdsBlockId::B).value >>
                                      kRdsGroupCodeShift)};
}

// uses-cert: stamp GOLD 2A31-CF19-DFF6-42FD
RdsWord RdsGroup::word(RdsBlockId block) const noexcept
{
    const std::size_t at = static_cast<std::size_t>(block) * 2;
    const unsigned low = std::to_integer<unsigned>(blocks_[at]);
    const unsigned high = std::to_integer<unsigned>(blocks_[at + 1]);
    return {static_cast<std::uint16_t>((high << kRdsByteBits) | low)};
}

// uses-cert: stamp GOLD 077F-7D4F-9278-0047
BlockQuality RdsGroup::quality(RdsBlockId block) const noexcept
{
    const unsigned shift =
        kRdsBleTopShift - static_cast<unsigned>(block) * kRdsBleBits;
    const unsigned errors =
        (std::to_integer<unsigned>(errors_) >> shift) & kRdsBleMask;
    if (errors == 0) {
        return BlockQuality::Clean;
    }
    return errors == 1 ? BlockQuality::Corrected : BlockQuality::Rejected;
}

}  // namespace radio
