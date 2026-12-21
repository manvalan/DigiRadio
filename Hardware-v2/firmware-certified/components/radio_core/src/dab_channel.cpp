// uses-cert: stamp-file GOLD 01EB-47A9-3D99-CBD9
/// @file
/// The DAB channel value.

#include "radio/dab_channel.hpp"

namespace radio {

// uses-cert: stamp GOLD E8F9-6D71-A1B9-BAFE
DabChannel::DabChannel(std::uint8_t index) noexcept : index_(index) {}

// uses-cert: stamp GOLD 27B6-A529-A158-D20A
RadioResult<DabChannel> DabChannel::fromIndex(std::size_t index) noexcept
{
    if (index >= kDabChannelCount) {
        return std::unexpected(RadioError::BadArgument);
    }
    return DabChannel(static_cast<std::uint8_t>(index));
}

// uses-cert: stamp GOLD 0FB3-D518-1DC7-2EC9
std::uint8_t DabChannel::index() const noexcept
{
    return index_;
}

}  // namespace radio
