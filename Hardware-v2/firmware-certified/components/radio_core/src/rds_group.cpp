// uses-cert: stamp-file GOLD 8479-999C-73D0-F2EA
/// @file
/// The RDS group.

#include "radio/rds_group.hpp"

#include <algorithm>

namespace radio {

// uses-cert: stamp GOLD 2324-4759-E634-2326
RdsGroup::RdsGroup(std::span<const std::byte, kRdsGroupBytes> raw) noexcept
    : errors_(raw.front())
{
    std::ranges::copy(raw.subspan<1>(), blocks_.begin());
}

// uses-cert: stamp GOLD B2FC-6AA6-736E-338C
RdsGroupCode RdsGroup::code() const noexcept
{
    return {static_cast<std::uint8_t>(word(RdsBlockId::B).value >>
                                      kRdsGroupCodeShift)};
}

// uses-cert: stamp GOLD 562B-1C7C-4BCC-A000
RdsWord RdsGroup::word(RdsBlockId block) const noexcept
{
    const std::size_t at = static_cast<std::size_t>(block) * 2;
    const unsigned low = std::to_integer<unsigned>(blocks_[at]);
    const unsigned high = std::to_integer<unsigned>(blocks_[at + 1]);
    return {static_cast<std::uint16_t>((high << kRdsByteBits) | low)};
}

// uses-cert: stamp GOLD E388-B2DD-8EDA-DB2A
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
