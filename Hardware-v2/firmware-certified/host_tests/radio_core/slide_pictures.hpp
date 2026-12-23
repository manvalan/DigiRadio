// uses-cert: stamp-file GOLD 7CD9-816B-D310-69E0
/// @file
/// Pictures and their segments for the host tests.
#pragma once

#include <algorithm>
#include <cstddef>
#include <span>

#include "radio/slide_constants.hpp"
#include "slide_groups.hpp"

namespace radio_test {

/// A JPEG of kPicture bytes: the signature, then a count.
// uses-cert: stamp GOLD 079F-343A-8594-1376
inline Octets jpegPicture()
{
    Octets out(radio::kJpegSignature.begin(), radio::kJpegSignature.end());
    while (out.size() < kPicture) {
        putByte(out, kFiller + out.size());
    }
    return out;
}

/// The bytes of one segment of a picture cut in kSegment pieces.
// uses-cert: stamp GOLD 74A4-FB0D-8B59-B611
inline Octets pieceOf(const Octets& picture, std::size_t number)
{
    const std::size_t from = number * kSegment;
    const std::size_t count = std::min(kSegment, picture.size() - from);
    return Octets(picture.begin() + from, picture.begin() + from + count);
}

}  // namespace radio_test
