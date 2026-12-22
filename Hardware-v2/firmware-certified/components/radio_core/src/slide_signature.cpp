// uses-cert: stamp-file GOLD E8CD-06BB-EE42-D712
/// @file
/// The first bytes of the picture formats.

#include "radio/slide_signature.hpp"

#include <algorithm>

#include "radio/slide_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD ED6C-B69A-C342-2920
bool signatureMatches(ImageType image,
                      std::span<const std::byte> picture) noexcept
{
    const std::span<const std::byte> expected =
        image == ImageType::Jpeg
            ? std::span<const std::byte>(kJpegSignature)
            : std::span<const std::byte>(kPngSignature);
    return picture.size() >= expected.size() &&
           std::ranges::equal(picture.first(expected.size()), expected);
}

}  // namespace radio
