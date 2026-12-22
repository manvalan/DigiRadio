// uses-cert: stamp-file GOLD F475-0F7B-7B7B-7AB8
/// @file
/// The self boot image of the DSP program, checked before anything uses it.
#pragma once

#include <cstdint>
#include <expected>
#include <span>

#include "core/quantity.hpp"
#include "dsp/u14_types.hpp"

namespace dsp {

/// An image the ADAU1452 would accept: sentinel, blocks up to the last one
/// and a footer that matches their sum (data sheet Rev. D, pp. 52-53). It
/// refers to the parsed bytes, which must outlive it.
// uses-cert: stamp GOLD 89DD-054A-6B53-A9C6
class SelfBootImage {
public:
    /// Checks the size and the format; any defect gives BadImage.
    [[nodiscard]] static std::expected<SelfBootImage, U14Error> parse(
        std::span<const std::uint8_t> bytes);

    /// Every byte of the image, as the EEPROM must hold it from address 0.
    // uses-cert: stamp GOLD 6338-D7DE-8079-7836
    [[nodiscard]] std::span<const std::uint8_t> bytes() const noexcept
    {
        return bytes_;
    }

    /// Bytes of the image.
    // uses-cert: stamp GOLD A0D7-E174-8838-593A
    [[nodiscard]] core::Size<core::bytes> size() const noexcept
    {
        return core::Size<core::bytes>{
            static_cast<std::int64_t>(bytes_.size())};
    }

private:
    // uses-cert: stamp GOLD DEDC-0915-F8E7-A2CF
    explicit SelfBootImage(std::span<const std::uint8_t> bytes) noexcept
        : bytes_(bytes) {}

    std::span<const std::uint8_t> bytes_;
};

}  // namespace dsp
