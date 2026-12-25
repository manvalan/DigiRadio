// uses-cert: stamp-file GOLD 448B-BB48-BCD9-E073
/// @file
/// Digests that stand for different images in the tests.
#pragma once

#include <array>
#include <cstdint>

#include "core/ids.hpp"

namespace test_digest {

/// A digest whose first byte tells the image.
// uses-cert: stamp GOLD EA40-0D79-ADC3-4EEE
inline core::Sha256Digest image(std::uint8_t first)
{
    std::array<std::uint8_t, core::Sha256Tag::kLength> raw{};
    raw.front() = first;
    return core::Sha256Digest{raw};
}

}  // namespace test_digest
