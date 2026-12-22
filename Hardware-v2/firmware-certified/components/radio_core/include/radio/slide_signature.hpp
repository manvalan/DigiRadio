// uses-cert: stamp-file GOLD 83FD-1733-1D5D-1515
/// @file
/// Whether the bytes of a picture are of the format its header says.
#pragma once

#include <cstddef>
#include <span>

#include "radio/mot_header.hpp"

namespace radio {

/// Whether the picture starts as a file of this format does.
[[nodiscard]] bool signatureMatches(
    ImageType image, std::span<const std::byte> picture) noexcept;

}  // namespace radio
