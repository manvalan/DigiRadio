// uses-cert: stamp-file GOLD E438-775B-1A1F-97CE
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

// uses-cert: stamp GOLD F013-46B2-1A22-6415
void DabChannelSet::add(DabChannel channel) noexcept
{
    bits_ |= bitOf(channel.index().value());
}

// uses-cert: stamp GOLD FD12-48A8-E6BE-E017
std::size_t DabChannelSet::count() const noexcept
{
    return static_cast<std::size_t>(std::popcount(bits_));
}

// uses-cert: stamp GOLD C07C-1941-921B-8C35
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
