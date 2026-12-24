// uses-cert: stamp-file GOLD 9E16-36F1-A1DF-8CED
/// @file
/// Bytes of a stored volume.

#include "svc/stored_volume.hpp"

#include "core/constants.hpp"
#include "core/quantity.hpp"

namespace svc {

namespace {

/// Appends a count of tenths of a decibel.
// uses-cert: stamp GOLD BB5F-63F0-60A0-BD0B
void appendTenths(std::vector<std::uint8_t>& out,
                  core::Level<core::ddB> tenths)
{
    const auto word = static_cast<std::uint16_t>(tenths.value());
    out.push_back(static_cast<std::uint8_t>(word));
    out.push_back(static_cast<std::uint8_t>(word >> core::kByteBits));
}

}  // namespace

// uses-cert: stamp GOLD BB6E-262C-17DE-A42C
void appendVolume(std::vector<std::uint8_t>& out, core::VolumeLevel volume)
{
    appendTenths(out, volume.value());
}

// uses-cert: stamp GOLD E006-C35C-CCEF-D75A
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

// uses-cert: stamp GOLD B776-421E-2BFA-3D4E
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
