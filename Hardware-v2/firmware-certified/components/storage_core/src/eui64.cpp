// uses-cert: stamp-file GOLD CCC1-E326-764C-1546
/// @file
/// Check and text form of the EUI-64.
#include "storage/eui64.hpp"

#include <algorithm>

#include "storage/flash_ids.hpp"

namespace storage {
namespace {

/// Whether every byte has the value.
// uses-cert: stamp GOLD CC1E-9FD5-A04F-A72E
bool isFilledWith(std::span<const std::uint8_t> raw, std::uint8_t value)
{
    return std::ranges::all_of(
        raw, [value](std::uint8_t byte) { return byte == value; });
}

}  // namespace

// uses-cert: stamp GOLD A3E3-E595-F501-48B7
platform::PlatformResult<Eui64> Eui64::parse(
    std::span<const std::uint8_t, kEui64Bytes> raw)
{
    if (isFilledWith(raw, kBlankHigh) || isFilledWith(raw, kBlankLow)) {
        return std::unexpected{platform::PlatformError::BadArgument};
    }
    std::array<std::uint8_t, kEui64Bytes> copy{};
    std::ranges::copy(raw, copy.begin());
    return Eui64{copy};
}

// uses-cert: stamp GOLD B93D-4AFA-B9CB-9FD0
std::array<char, kEui64TextSize> Eui64::toText() const noexcept
{
    std::array<char, kEui64TextSize> text{};
    auto out = text.begin();
    for (const std::uint8_t byte : bytes_) {
        *out++ = kHexDigits[byte >> kHexDigitBits];
        *out++ = kHexDigits[byte & kHexDigitMask];
        *out++ = kEui64Separator;
    }
    text.back() = '\0';
    return text;
}

// uses-cert: stamp GOLD 1C41-8D9B-9D41-3DC5
const std::array<std::uint8_t, kEui64Bytes>& Eui64::bytes() const noexcept
{
    return bytes_;
}

}  // namespace storage
