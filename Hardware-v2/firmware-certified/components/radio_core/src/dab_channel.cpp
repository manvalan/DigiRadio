// uses-cert: stamp-file GOLD 754A-1231-178A-F342
/// @file
/// The DAB channel value.

#include "radio/dab_channel.hpp"

namespace radio {

// uses-cert: stamp GOLD DC29-EFFE-D3F7-8750
DabChannel::DabChannel(std::uint8_t index) noexcept : index_(index) {}

// uses-cert: stamp GOLD 25E9-E23C-BD00-D1B0
RadioResult<DabChannel> DabChannel::fromIndex(std::size_t index) noexcept
{
    if (index >= kDabChannelCount) {
        return std::unexpected(RadioError::BadArgument);
    }
    return DabChannel(static_cast<std::uint8_t>(index));
}

// uses-cert: stamp GOLD 1031-BC83-827D-3545
DabChannelIndex DabChannel::index() const noexcept
{
    return DabChannelIndex{index_};
}

// uses-cert: stamp GOLD 4315-FDF2-B789-F4A9
std::string_view DabChannel::name() const noexcept
{
    return kDabChannelNames[index_];
}

// uses-cert: stamp GOLD 7E48-406D-5643-DC34
core::Frequency<core::kHz> DabChannel::frequency() const noexcept
{
    return core::Frequency<core::kHz>{
        static_cast<std::int32_t>(kDabChannelKhz[index_])};
}

}  // namespace radio
