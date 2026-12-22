// uses-cert: stamp-file GOLD 14E0-0043-02DE-B3F4
/// @file
/// Bytes of a stored volume.

#include "svc/stored_volume.hpp"

#include "core/constants.hpp"
#include "core/quantity.hpp"

namespace svc {

namespace {

/// Appends a count of tenths of a decibel.
// uses-cert: stamp GOLD 0670-B8CA-246C-F545
void appendTenths(std::vector<std::uint8_t>& out,
                  core::Level<core::ddB> tenths)
{
    const auto word = static_cast<std::uint16_t>(tenths.value());
    out.push_back(static_cast<std::uint8_t>(word));
    out.push_back(static_cast<std::uint8_t>(word >> core::kByteBits));
}

}  // namespace

// uses-cert: stamp GOLD 304B-4EC7-9B91-8784
void appendVolume(std::vector<std::uint8_t>& out, core::VolumeLevel volume)
{
    appendTenths(out, volume.value());
}

// uses-cert: stamp GOLD 01D2-DC39-A6CE-7BE9
std::optional<core::VolumeLevel> readVolume(
    std::span<const std::uint8_t> bytes, std::size_t offset)
{
    const auto word = static_cast<std::uint16_t>(
        bytes[offset] | (bytes[offset + 1] << core::kByteBits));
    const auto volume = core::VolumeLevel::make(
        core::Level<core::ddB>{static_cast<std::int16_t>(word)});
    if (!volume) {
        return std::nullopt;
    }
    return *volume;
}

// uses-cert: stamp GOLD 810B-2ECB-E907-4C1D
std::vector<std::uint8_t> withWideVolume(
    std::span<const std::uint8_t> bytes, std::size_t offset)
{
    const core::Level<core::dB> whole{
        static_cast<std::int8_t>(bytes[offset])};
    std::vector<std::uint8_t> wide(bytes.begin(), bytes.begin() + offset);
    appendTenths(wide, core::convertTo<core::ddB>(whole));
    wide.insert(wide.end(), bytes.begin() + offset + 1, bytes.end());
    return wide;
}

}  // namespace svc
