// uses-cert: stamp-file GOLD 122C-4937-E9B5-A179
/// @file
/// Check and text form of the EUI-64.
#include "storage/eui64.hpp"

#include <algorithm>

#include "storage/flash_ids.hpp"

namespace storage {
namespace {

/// Whether every byte has the value.
// uses-cert: stamp GOLD 450A-480E-49A5-3780
bool isFilledWith(std::span<const std::uint8_t> raw, std::uint8_t value)
{
    return std::ranges::all_of(
        raw, [value](std::uint8_t byte) { return byte == value; });
}

}  // namespace

// uses-cert: stamp GOLD 4C91-2ADA-D575-1B7B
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

// uses-cert: stamp GOLD 533F-D45E-7EBB-5270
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

// uses-cert: stamp GOLD BBE2-F180-D533-76D4
const std::array<std::uint8_t, kEui64Bytes>& Eui64::bytes() const noexcept
{
    return bytes_;
}

}  // namespace storage
