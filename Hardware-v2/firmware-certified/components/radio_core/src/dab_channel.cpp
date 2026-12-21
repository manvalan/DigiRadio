// uses-cert: stamp-file GOLD 230B-87F1-B525-03C2
/// @file
/// The DAB channel value.

#include "radio/dab_channel.hpp"

namespace radio {

// uses-cert: stamp GOLD 3873-5073-5AC8-B5D0
DabChannel::DabChannel(std::uint8_t index) noexcept : index_(index) {}

// uses-cert: stamp GOLD 7C32-029C-5479-CB79
RadioResult<DabChannel> DabChannel::fromIndex(std::size_t index) noexcept
{
    if (index >= kDabChannelCount) {
        return std::unexpected(RadioError::BadArgument);
    }
    return DabChannel(static_cast<std::uint8_t>(index));
}

// uses-cert: stamp GOLD 55DC-5F56-83F2-0C3B
std::uint8_t DabChannel::index() const noexcept
{
    return index_;
}

// uses-cert: stamp GOLD 8FE1-00E6-AC9B-D984
std::string_view DabChannel::name() const noexcept
{
    return kDabChannelNames[index_];
}

// uses-cert: stamp GOLD B910-44A5-0E3F-9D74
std::uint32_t DabChannel::kilohertz() const noexcept
{
    return kDabChannelKhz[index_];
}

}  // namespace radio
