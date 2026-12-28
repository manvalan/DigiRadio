// uses-cert: stamp-file GOLD 7CC9-B2D0-90E6-E9BE
/// @file
/// A set of channels of the Band III plan.

#include "radio/dab_channel_set.hpp"

#include <bit>

namespace radio {

namespace {

/// The bit of a channel.
// uses-cert: stamp GOLD B464-51FE-A34F-2B0F
std::uint64_t bitOf(std::size_t index) noexcept
{
    return std::uint64_t{1} << index;
}

}  // namespace

// uses-cert: stamp GOLD 9E41-7139-129C-08EE
void DabChannelSet::add(DabChannel channel) noexcept
{
    bits_ |= bitOf(channel.index().value());
}

// uses-cert: stamp GOLD A65A-6D16-E05F-3E2A
std::size_t DabChannelSet::count() const noexcept
{
    return static_cast<std::size_t>(std::popcount(bits_));
}

// uses-cert: stamp GOLD FA2C-C588-5A9F-7D3E
bool DabChannelSet::contains(DabChannel channel) const noexcept
{
    return (bits_ & bitOf(channel.index().value())) != 0;
}

// uses-cert: stamp GOLD AB1A-5533-66A7-1F3A
std::optional<DabChannel> DabChannelSet::at(std::size_t place) const noexcept
{
    std::size_t seen = 0;
    for (std::size_t index = 0; index < kDabChannelCount; ++index) {
        if ((bits_ & bitOf(index)) == 0) {
            continue;
        }
        if (seen++ == place) {
            return *DabChannel::fromIndex(index);
        }
    }
    return std::nullopt;
}

// uses-cert: stamp GOLD 5131-2392-24D3-11AC
std::optional<DabChannel> dabChannelNamed(std::string_view name) noexcept
{
    for (std::size_t index = 0; index < kDabChannelCount; ++index) {
        const DabChannel channel = *DabChannel::fromIndex(index);
        if (channel.name() == name) {
            return channel;
        }
    }
    return std::nullopt;
}

}  // namespace radio
