// uses-cert: stamp-file GOLD 1156-28D3-D472-8588
/// @file
/// The DAB channel value.

#include "radio/dab_channel.hpp"

namespace radio {

// uses-cert: stamp GOLD EDD8-B652-966D-256A
DabChannel::DabChannel(std::uint8_t index) noexcept : index_(index) {}

// uses-cert: stamp GOLD 3E2B-34B2-4DE6-EDC5
RadioResult<DabChannel> DabChannel::fromIndex(std::size_t index) noexcept
{
    if (index >= kDabChannelCount) {
        return std::unexpected(RadioError::BadArgument);
    }
    return DabChannel(static_cast<std::uint8_t>(index));
}

// uses-cert: stamp GOLD 14FC-A529-2EC7-FE4B
DabChannelIndex DabChannel::index() const noexcept
{
    return DabChannelIndex{index_};
}

// uses-cert: stamp GOLD ED70-2C81-4F35-6409
std::string_view DabChannel::name() const noexcept
{
    return kDabChannelNames[index_];
}

// uses-cert: stamp GOLD 4F26-0F30-8CF2-91E7
core::Frequency<core::kHz> DabChannel::frequency() const noexcept
{
    return core::Frequency<core::kHz>{
        static_cast<std::int32_t>(kDabChannelKhz[index_])};
}

}  // namespace radio
