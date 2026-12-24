// uses-cert: stamp-file GOLD E62E-5EC0-7380-2157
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
// uses-cert: stamp GOLD 4EA9-BA5D-C03B-F7C1
class SelfBootImage {
public:
    /// Checks the size and the format; any defect gives BadImage.
    [[nodiscard]] static std::expected<SelfBootImage, U14Error> parse(
        std::span<const std::uint8_t> bytes);

    /// Every byte of the image, as the EEPROM must hold it from address 0.
    // uses-cert: stamp GOLD F2BF-E293-F85A-AB88
    [[nodiscard]] std::span<const std::uint8_t> bytes() const noexcept
    {
        return bytes_;
    }

    /// Bytes of the image.
    // uses-cert: stamp GOLD 42DC-4542-81E0-0D42
    [[nodiscard]] core::Size<core::bytes> size() const noexcept
    {
        return core::Size<core::bytes>{
            static_cast<std::int64_t>(bytes_.size())};
    }

private:
    // uses-cert: stamp GOLD F9EB-C2F8-7962-E469
    explicit SelfBootImage(std::span<const std::uint8_t> bytes) noexcept
        : bytes_(bytes) {}

    std::span<const std::uint8_t> bytes_;
};

}  // namespace dsp
