// uses-cert: stamp-file GOLD 6A62-7A33-53CD-C6D3
/// @file
/// The verdict on what was read from U14.
#pragma once

#include <cstdint>
#include <span>

#include "dsp/selfboot_image.hpp"
#include "dsp/u14_types.hpp"

namespace dsp {

/// What a read of U14 gave. It refers to the bytes of the job that read it.
// uses-cert: stamp GOLD CBE7-F964-0A1E-81AC
struct U14Sample {
    /// The signature the chip answered.
    U14Signature signature;
    /// The bytes read from address 0.
    std::span<const std::uint8_t> content;
};

/// Compares the content with the image, byte for byte. A chip that is not a
/// 25AA1024, a read of another length or a content of all 0x00 (a bus
/// that answers nothing) is Unreadable; all 0xFF is Blank; neither is
/// ever Same.
[[nodiscard]] U14State classifyU14(
    const U14Sample& sample, const SelfBootImage& image);

}  // namespace dsp
